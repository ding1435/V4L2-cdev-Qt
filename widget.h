#ifndef WIDGET_H
#define WIDGET_H

#include <QImage>
#include <QCloseEvent>
#include <QPixmap>
#include <QTimer>
#include <QResizeEvent>
#include <QString>
#include <QWidget>
#include "camera.h"
#include "btn2ctrl.h"
QT_BEGIN_NAMESPACE
namespace Ui {
class Widget;
}
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();

    camera *cam;

protected:
    void closeEvent(QCloseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void on_picture_pushButton_clicked();
    void on_camera_pushButton_clicked();
    void updateCameraPreview();

private:
    QPixmap lastCapturedPixmap;
    QTimer *previewTimer = nullptr;
    camera::capture_config liveCaptureConfig {};
    camera::buffer *liveBuffers = nullptr;
    uint32_t liveBufferCount = 0;
    int liveCameraFd = -1;
    bool isStreaming = false;

    void showStatusMessage(const QString &message);
    void updatePreviewLabel();
    QImage nv12ToImage(const QByteArray &frameData, int width, int height) const;
    bool startCameraStream();
    void stopCameraStream();

    Ui::Widget *ui;
};
#endif // WIDGET_H
