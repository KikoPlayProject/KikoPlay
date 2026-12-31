#ifndef CAPTURE_H
#define CAPTURE_H

#include "framelessdialog.h"
struct PlayListItem;
class QLabel;
class Capture : public CFramelessDialog
{
    Q_OBJECT
public:
    Capture(QImage &captureImage, QWidget *parent = nullptr, const PlayListItem *item=nullptr);

private:
    QWidget *buttonContainer{nullptr};
    void fitPreview();
    void layoutPreview();
    QLabel *imgLabel;
    double aspectRatio;
    int hExtend;
    // QWidget interface
protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void showEvent(QShowEvent *event) override;
};

#endif // CAPTURE_H
