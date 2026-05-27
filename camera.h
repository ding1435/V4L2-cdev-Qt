#ifndef CAMERA_H
#define CAMERA_H

#include <QObject>
#include <QByteArray>
#include <QDebug>
extern "C"{
#include <errno.h>
#include <fcntl.h>
#include <linux/videodev2.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
}

class camera : public QObject
{
    Q_OBJECT
public:
    explicit camera(QObject *parent = nullptr);

    #define CLEAR(x) memset(&(x), 0, sizeof(x))

    struct buffer {
        void *start;
        size_t length;
    };

    struct capture_config {
        const char *dev_name;
        const char *out_file;
        uint32_t width;
        uint32_t height;
        uint32_t pixfmt;
        uint32_t req_buffers;
        uint32_t skip_frames;
        uint32_t timeout_sec;
    };

    int xioctl(int fd, int request, void *arg);
    uint32_t parse_pixfmt(const char *name);
    void print_format(uint32_t pixfmt);
    void check_capabilities(int fd);
    void set_format(int fd, struct capture_config *cfg);
    struct buffer* init_mmap(int fd, uint32_t req_count, uint32_t *out_count);
    void queue_all_buffers(int fd, uint32_t count);
    void stream_on(int fd);
    void stream_off(int fd);
    void wait_for_frame(int fd, uint32_t timeout_sec);
    void save_frame_to_file(const char *filename, const void *data, size_t size);
    void capture_one_frame(int fd,
                           struct buffer *buffers,
                           uint32_t skip_frames,
                           uint32_t timeout_sec,
                           const char *output);
    QByteArray capture_next_frame_data(int fd,
                                       struct buffer *buffers,
                                       uint32_t timeout_sec,
                                       const char *output = nullptr);
    QByteArray capture_one_frame_data(int fd,
                                      struct buffer *buffers,
                                      uint32_t skip_frames,
                                      uint32_t timeout_sec,
                                      const char *output);
    void cleanup(struct buffer *buffers, uint32_t count);
signals:
};

#endif // CAMERA_H
