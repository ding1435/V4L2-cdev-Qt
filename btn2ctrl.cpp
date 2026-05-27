#include "btn2ctrl.h"

btn2ctrl::btn2ctrl(QThread *parent)
    : QThread{parent}
{}

void btn2ctrl::run()
{
    int fd;
    int ret = 0;
    struct pollfd fds[1];
    char buf;
    fd = open("/dev/my_cdev", O_RDWR);
    if (fd < 0) {
        printf("open error\n");
        return;
    }
    printf("open success!");
    fds[0].fd = fd;
    fds[0].events = POLLIN;
    while (1) {
        ret = poll(fds, 1, -1);
        if (ret < 0) {
            printf("poll error\n");
            return;
        }
        read(fd, &buf, 1); //清除btn_pressed 标志

        emit KeyPressed();
        printf("key success !");

        // // 翻转 LED
        // if (led_on) {
        //     ioctl(fd, CMD_LED_OFF);
        //     printf("LED OFF\n");
        //     led_on = 0;
        // } else {
        //     ioctl(fd, CMD_LED_ON);
        //     printf("LED ON\n");
        //     led_on = 1;
        // }
    }
}
