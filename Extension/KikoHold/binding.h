// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QtCore>
namespace binding
{
// Mirrors the 200100 stream in Common/keyactionmodel.cpp. Reject unknown formats.
inline bool forward(QByteArray bytes)
{
    QDataStream s(bytes);
    int version = 0, count = 0;
    s >> version >> count;
    if (version != 200100 || count < 1 || count > 256)
        return false;
    bool matched = false;
    for (int i = 0; i < count; ++i) {
        QString key;
        int trigger = 0, action = -1;
        s >> key >> trigger >> action;
        if (s.status() != QDataStream::Ok || action < 0 || action > 16)
            return false;
        if (key == "Right") {
            if (matched || trigger != 1 || action != 2)
                return false;
            matched = true;
        }
        if (action == 2 || action == 3) {
            int step;
            bool precise;
            s >> step >> precise;
        }
        if (action == 16) {
            QString command, desc;
            bool tips;
            s >> command >> desc >> tips;
        }
    }
    return matched && s.atEnd() && s.status() == QDataStream::Ok;
}
inline bool nativeRight()
{
    QSettings host(QCoreApplication::applicationDirPath() + "/data/settings.ini", QSettings::IniFormat);
    // A fresh portable profile might not have initialized the lazy key model yet.
    if (!host.value("Key/KeyInited", false).toBool())
        return !host.contains("Key/KeyActions") && host.status() == QSettings::NoError;
    const QVariant value = host.value("Key/KeyActions");
    if (QByteArray(value.typeName()) != "QList<QSharedPointer<KeyActionItem>>")
        return false;
    QByteArray bytes;
    QDataStream stream(&bytes, QIODevice::WriteOnly);
    return value.metaType().save(stream, value.constData()) && stream.status() == QDataStream::Ok &&
           forward(bytes);
}
} // namespace binding
