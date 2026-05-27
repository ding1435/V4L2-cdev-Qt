#ifndef BTN2CTRL_H
#define BTN2CTRL_H

#include <QObject>
#include <QThread>

extern "C"{
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/poll.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
}
#define CMD_LED_OFF _IO('L', 0)
#define CMD_LED_ON _IO('L', 1)
#define CMD_LED_TWINKLE _IO('L', 3)

class btn2ctrl : public QThread
{
    Q_OBJECT
public:
    explicit btn2ctrl(QThread *parent = nullptr);
    void run();

signals:
    void KeyPressed();
};

#endif // BTN2CTRL_H
