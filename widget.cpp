#include "widget.h"
#include "ui_widget.h"

#include <QByteArray>
#include <QCloseEvent>
#include <QtGlobal>

namespace {
int clampToByte(int value)
{
    return qBound(0, value, 255);
}
}

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);

    cam = new camera(this);
    previewTimer = new QTimer(this);
    previewTimer->setInterval(33);
    connect(previewTimer, &QTimer::timeout, this, &Widget::updateCameraPreview);
    ui->previewLabel->setText("Click the button below to capture and preview.");
    showStatusMessage("Ready");
    //启动线程
    btn2ctrl *btnthread = new btn2ctrl;//创建线程
    connect(btnthread,&btn2ctrl::KeyPressed,this,&Widget::on_picture_pushButton_clicked);
    btnthread->start(); //开始线程

}

Widget::~Widget()
{
    stopCameraStream();
    delete ui;
}

void Widget::closeEvent(QCloseEvent *event)
{
    stopCameraStream();
    QWidget::closeEvent(event);
}

void Widget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updatePreviewLabel();
}

void Widget::on_picture_pushButton_clicked()
{
    showStatusMessage("Capturing...");

    camera::capture_config cfg = {
        .dev_name = "/dev/video0",
        .out_file = "frame.raw",
        .width = 640,
        .height = 480,
        .pixfmt = V4L2_PIX_FMT_NV12,
        .req_buffers = 4,
        .skip_frames = 2,
        .timeout_sec = 2,
    };

    int fd = open(cfg.dev_name, O_RDWR | O_NONBLOCK, 0);
    if (fd < 0) {
        showStatusMessage("Failed to open camera device");
        return;
    }

    cam->check_capabilities(fd);
    cam->set_format(fd, &cfg);

    uint32_t buffer_count = 0;
    struct camera::buffer *buffers = cam->init_mmap(fd, cfg.req_buffers, &buffer_count);
    cam->queue_all_buffers(fd, buffer_count);
    cam->stream_on(fd);
    const QByteArray frameData = cam->capture_one_frame_data(fd,
                                                             buffers,
                                                             cfg.skip_frames,
                                                             cfg.timeout_sec,
                                                             cfg.out_file);
    cam->stream_off(fd);
    cam->cleanup(buffers, buffer_count);
    ::close(fd);

    const QImage image = nv12ToImage(frameData, static_cast<int>(cfg.width), static_cast<int>(cfg.height));
    if (image.isNull()) {
        showStatusMessage("Capture finished, but image conversion failed");
        return;
    }

    lastCapturedPixmap = QPixmap::fromImage(image);
    updatePreviewLabel();
    showStatusMessage(QString("Capture complete: %1x%2 preview updated").arg(cfg.width).arg(cfg.height));
}

void Widget::on_camera_pushButton_clicked()
{
    if (isStreaming) {
        stopCameraStream();
        showStatusMessage("Camera preview stopped");
        return;
    }

    if (!startCameraStream()) {
        return;
    }

    updateCameraPreview();
    previewTimer->start();
    showStatusMessage(QString("Camera preview running: %1x%2")
                          .arg(liveCaptureConfig.width)
                          .arg(liveCaptureConfig.height));
}

void Widget::updateCameraPreview()
{
    if (!isStreaming || liveCameraFd < 0 || !liveBuffers) {
        return;
    }

    const QByteArray frameData = cam->capture_next_frame_data(liveCameraFd,
                                                              liveBuffers,
                                                              liveCaptureConfig.timeout_sec);
    const QImage image = nv12ToImage(frameData,
                                     static_cast<int>(liveCaptureConfig.width),
                                     static_cast<int>(liveCaptureConfig.height));
    if (image.isNull()) {
        showStatusMessage("Camera frame conversion failed");
        return;
    }

    lastCapturedPixmap = QPixmap::fromImage(image);
    updatePreviewLabel();
}

void Widget::showStatusMessage(const QString &message)
{
    ui->statusLabel->setText(message);
}

void Widget::updatePreviewLabel()
{
    if (lastCapturedPixmap.isNull()) {
        return;
    }

    ui->previewLabel->setPixmap(lastCapturedPixmap.scaled(ui->previewLabel->size(),
                                                          Qt::KeepAspectRatio,
                                                          Qt::SmoothTransformation));
}

QImage Widget::nv12ToImage(const QByteArray &frameData, int width, int height) const
{
    const int yPlaneSize = width * height;//计算y平面大小
    const int uvPlaneSize = yPlaneSize / 2;//计算uv平面大小
    if (width <= 0 || height <= 0 || frameData.size() < yPlaneSize + uvPlaneSize) {
        return {};
    }

    const uchar *yPlane = reinterpret_cast<const uchar *>(frameData.constData());
    const uchar *uvPlane = yPlane + yPlaneSize;

    QImage image(width, height, QImage::Format_RGB888);//创建一个大小对应frameData的QImage类，每个像素3字节,每个像素的每个颜色1字节
    for (int y = 0; y < height; ++y) {
        uchar *scanLine = image.scanLine(y);
        for (int x = 0; x < width; ++x) {
            const int yValue = yPlane[y * width + x];
            const int uvIndex = (y / 2) * width + (x & ~1);//消除最后一位，将奇数都变成更小一点的偶数
            const int uValue = uvPlane[uvIndex] - 128;
            const int vValue = uvPlane[uvIndex + 1] - 128;

            const int c = yValue - 16;
            const int d = uValue;
            const int e = vValue;

            const int red = clampToByte((298 * c + 409 * e + 128) >> 8);//+128半个单位两，实现四舍五入
            const int green = clampToByte((298 * c - 100 * d - 208 * e + 128) >> 8);
            const int blue = clampToByte((298 * c + 516 * d + 128) >> 8);

            scanLine[x * 3] = static_cast<uchar>(red);
            scanLine[x * 3 + 1] = static_cast<uchar>(green);
            scanLine[x * 3 + 2] = static_cast<uchar>(blue);
        }
    }

    return image;
}

bool Widget::startCameraStream()
{
    liveCaptureConfig = {
        .dev_name = "/dev/video0",
        .out_file = nullptr,
        .width = 640,
        .height = 480,
        .pixfmt = V4L2_PIX_FMT_NV12,
        .req_buffers = 4,
        .skip_frames = 8,
        .timeout_sec = 2,
    };

    liveCameraFd = open(liveCaptureConfig.dev_name, O_RDWR | O_NONBLOCK, 0);
    if (liveCameraFd < 0) {
        showStatusMessage("Failed to open camera device");
        return false;
    }

    cam->check_capabilities(liveCameraFd);
    cam->set_format(liveCameraFd, &liveCaptureConfig);

    liveBuffers = cam->init_mmap(liveCameraFd, liveCaptureConfig.req_buffers, &liveBufferCount);
    cam->queue_all_buffers(liveCameraFd, liveBufferCount);
    cam->stream_on(liveCameraFd);

    for (uint32_t i = 0; i < liveCaptureConfig.skip_frames; ++i) {
        cam->capture_next_frame_data(liveCameraFd,
                                     liveBuffers,
                                     liveCaptureConfig.timeout_sec);
    }

    isStreaming = true;
    return true;
}

void Widget::stopCameraStream()
{
    if (previewTimer) {
        previewTimer->stop();
    }

    if (liveCameraFd >= 0) {
        cam->stream_off(liveCameraFd);
    }

    if (liveBuffers) {
        cam->cleanup(liveBuffers, liveBufferCount);
        liveBuffers = nullptr;
    }

    if (liveCameraFd >= 0) {
        ::close(liveCameraFd);
        liveCameraFd = -1;
    }

    liveBufferCount = 0;
    isStreaming = false;
}
