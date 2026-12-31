// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QtCore>
#include <mpv/client.h>
namespace tracks
{
inline QString text(mpv_handle *h, const char *k)
{
    char *p = mpv_get_property_string(h, k);
    auto s = QString::fromUtf8(p ? p : "");
    if (p)
        mpv_free(p);
    return s;
}
inline QString prefs() { return QCoreApplication::applicationDirPath() + "/data/hold-speed.ini"; }
inline QString clean(QString s) { return QDir::cleanPath(QDir::fromNativeSeparators(s)).toCaseFolded(); }
inline QString fingerprint(const QString &file)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(clean(file).toUtf8(), QCryptographicHash::Sha256).toHex());
}
// A missing host subIndex does not prove that track zero was never chosen.
struct Choice {
    QString file, signature;
    int index = -1;
};
inline void manual(const Choice &c)
{
    const auto &token = c.file;
    if (token.isEmpty())
        return;
    QSettings ini(prefs(), QSettings::IniFormat);
    auto list = ini.value("manualFiles").toStringList();
    list.removeAll(token);
    list.prepend(token);
    while (list.size() > 512)
        ini.remove("choices/" + list.takeLast());
    ini.setValue("manualFiles", list);
    if (c.index >= 0 && !c.signature.isEmpty())
        ini.setValue("choices/" + token, c.signature + ":" + QString::number(c.index));
    else
        ini.remove("choices/" + token);
}
inline bool hasHistory(const QString &file)
{
    QFile f(QCoreApplication::applicationDirPath() + "/data/playlist.xml");
    if (!f.exists())
        return false;
    if (f.size() > 4 * 1024 * 1024 || !f.open(QIODevice::ReadOnly))
        return true;
    QXmlStreamReader xml(&f);
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isDTD())
            return true;
        if (!xml.isStartElement() || xml.name() != u"item")
            continue;
        auto a = xml.attributes();
        if ((a.hasAttribute("subIndex") || a.hasAttribute("sub")) &&
            clean(xml.readElementText()) == clean(file))
            return true;
    }
    return xml.hasError();
}
inline bool simplified(QString lang, QString title)
{
    lang = lang.toLower().replace('_', '-');
    title = title.toLower();
    static const QRegularExpression no(
        "traditional|繁|簡繁|简繁|commentary|注释|解说|双语|雙語|bilingual|signs only|forced");
    static const QRegularExpression yes("简体|简中|簡體|簡中|\\bsimplified\\b|\\bchs\\b");
    if (no.match(title).hasMatch() || title.contains("hant") || title.contains("cht"))
        return false;
    if (lang == "zh-hans" || lang == "zh-cn" || lang == "zh-hans-cn" || lang == "zh-sg")
        return true;
    return (lang.isEmpty() || lang == "und" || lang == "zh" || lang == "zho" || lang == "chi") &&
           yes.match(title).hasMatch();
}
inline Choice preload(mpv_handle *h)
{
    const auto path = text(h, "path");
    if (!QDir::isAbsolutePath(path) || path.startsWith("//") || path.startsWith("\\\\"))
        return {};
    Choice token{fingerprint(path), {}};
    if (text(h, "options/sid") != "auto" || text(h, "sub-visibility") != "yes" ||
        !text(h, "options/slang").isEmpty())
        return token;
    QList<int> ids, matches;
    QByteArray layout;
    QDataStream stream(&layout, QIODevice::WriteOnly);
    int count = text(h, "track-list/count").toInt();
    if (count <= 0 || count > 128)
        return token;

    for (int i = 0; i < count; i++) {
        auto get = [&](const char *field) {
            return text(h, ("track-list/" + QByteArray::number(i) + "/" + field).constData());
        };
        if (get("type") != "sub")
            continue;
        if (get("external") == "yes" || get("forced") == "yes")
            return token;
        auto lang = get("lang"), title = get("title");
        int id = get("id").toInt();
        if (id <= 0)
            return token;
        ids << id;
        stream << id << lang << title << get("codec");
        if (simplified(lang, title))
            matches << id;
    }
    if (ids.isEmpty())
        return token;
    token.signature =
        QString::fromLatin1(QCryptographicHash::hash(layout, QCryptographicHash::Sha256).toHex());
    if (hasHistory(path))
        return token;
    QSettings ini(prefs(), QSettings::IniFormat);
    int choice = matches.size() == 1 ? matches.first() : 0;
    if (ini.value("manualFiles").toStringList().contains(token.file)) {
        auto saved = ini.value("choices/" + token.file).toString();
        bool ok = false;
        int index = saved.section(':', 1, 1).toInt(&ok);
        if (!ok || saved.section(':', 0, 0) != token.signature || index < 0 || index >= ids.size())
            return token;
        choice = ids[index];
    }
    if (ini.status() == QSettings::NoError && choice > 0 && text(h, "options/sid") == "auto" &&
        text(h, "sub-visibility") == "yes")
        mpv_set_property_string(h, "file-local-options/sid", QByteArray::number(choice).constData());
    return token;
}
} // namespace tracks
