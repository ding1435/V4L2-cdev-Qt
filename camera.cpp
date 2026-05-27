#include "camera.h"

camera::camera(QObject *parent)
    : QObject{parent}
{
    qDebug("camera init");
}

int camera::xioctl(int fd, int request, void *arg)
{
    int ret;
    do {
        ret = ioctl(fd, request, arg);
    } while (ret == -1 && errno == EINTR);
    return ret;
}

uint32_t camera::parse_pixfmt(const char *name)
{
    if (strcmp(name, "UYVY") == 0) return V4L2_PIX_FMT_UYVY;
    if (strcmp(name, "NV16") == 0) return V4L2_PIX_FMT_NV16;
    if (strcmp(name, "NV61") == 0) return V4L2_PIX_FMT_NV61;
    if (strcmp(name, "NV21") == 0) return V4L2_PIX_FMT_NV21;
    if (strcmp(name, "NV12") == 0) return V4L2_PIX_FMT_NV12;

    fprintf(stderr, "Unsupported pixel format: %s\n", name);
    exit(EXIT_FAILURE);
}

void camera::print_format(uint32_t pixfmt)
{
    char fourcc[5] = {0};
    fourcc[0] = pixfmt & 0xff;
    fourcc[1] = (pixfmt >> 8) & 0xff;
    fourcc[2] = (pixfmt >> 16) & 0xff;
    fourcc[3] = (pixfmt >> 24) & 0xff;
    printf("Using pixel format: %s\n", fourcc);
}

void camera::check_capabilities(int fd)
{
    struct v4l2_capability cap;
    CLEAR(cap);

    if (xioctl(fd, VIDIOC_QUERYCAP, &cap) < 0) {
        perror("VIDIOC_QUERYCAP");
        exit(EXIT_FAILURE);
    }

    printf("Driver: %s\nCard: %s\nBus: %s\n",
           cap.driver, cap.card, cap.bus_info);

    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE_MPLANE)) {
        fprintf(stderr, "Device does not support Video Capture Multiplanar\n");
        exit(EXIT_FAILURE);
    }

    if (!(cap.capabilities & V4L2_CAP_STREAMING)) {
        fprintf(stderr, "Device does not support streaming I/O\n");
        exit(EXIT_FAILURE);
    }
}

void camera::set_format(int fd, struct capture_config *cfg)
{
    struct v4l2_format fmt;
    CLEAR(fmt);

    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    fmt.fmt.pix_mp.width = cfg->width;
    fmt.fmt.pix_mp.height = cfg->height;
    fmt.fmt.pix_mp.pixelformat = cfg->pixfmt;
    fmt.fmt.pix_mp.field = V4L2_FIELD_NONE;
    fmt.fmt.pix_mp.num_planes = 1;

    if (xioctl(fd, VIDIOC_S_FMT, &fmt) < 0) {
        perror("VIDIOC_S_FMT");
        exit(EXIT_FAILURE);
    }

    cfg->width = fmt.fmt.pix_mp.width;
    cfg->height = fmt.fmt.pix_mp.height;
    cfg->pixfmt = fmt.fmt.pix_mp.pixelformat;

    printf("Capture format set to %ux%u\n", cfg->width, cfg->height);
    print_format(cfg->pixfmt);
    printf("num_planes=%u bytesperline=%u sizeimage=%u\n",
           fmt.fmt.pix_mp.num_planes,
           fmt.fmt.pix_mp.plane_fmt[0].bytesperline,
           fmt.fmt.pix_mp.plane_fmt[0].sizeimage);
}

struct camera::buffer *camera::init_mmap(int fd, uint32_t req_count, uint32_t *out_count)
{
    struct v4l2_requestbuffers req;
    CLEAR(req);

    req.count = req_count;
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    req.memory = V4L2_MEMORY_MMAP;

    if (xioctl(fd, VIDIOC_REQBUFS, &req) < 0) {
        perror("VIDIOC_REQBUFS");
        exit(EXIT_FAILURE);
    }

    if (req.count < 2) {
        fprintf(stderr, "Insufficient buffer memory: got %u buffers\n", req.count);
        exit(EXIT_FAILURE);
    }

    struct buffer *buffers = new buffer[req.count]();
    if (!buffers) {
        perror("calloc buffers");
        exit(EXIT_FAILURE);
    }

    for (uint32_t i = 0; i < req.count; ++i) {
        struct v4l2_buffer buf;
        struct v4l2_plane planes[VIDEO_MAX_PLANES];
        CLEAR(buf);
        CLEAR(planes);

        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;
        buf.length = VIDEO_MAX_PLANES;
        buf.m.planes = planes;

        if (xioctl(fd, VIDIOC_QUERYBUF, &buf) < 0) {
            perror("VIDIOC_QUERYBUF");
            delete[] buffers;
            exit(EXIT_FAILURE);
        }

        buffers[i].length = buf.m.planes[0].length;
        buffers[i].start = mmap(NULL,
                                buf.m.planes[0].length,
                                PROT_READ | PROT_WRITE,
                                MAP_SHARED,
                                fd,
                                buf.m.planes[0].m.mem_offset);
        if (buffers[i].start == MAP_FAILED) {
            perror("mmap");
            delete[] buffers;
            exit(EXIT_FAILURE);
        }
    }

    *out_count = req.count;
    return buffers;
}

void camera::queue_all_buffers(int fd, uint32_t count)
{
    for (uint32_t i = 0; i < count; ++i) {
        struct v4l2_buffer buf;
        struct v4l2_plane planes[VIDEO_MAX_PLANES];
        CLEAR(buf);
        CLEAR(planes);

        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.index = i;
        buf.length = VIDEO_MAX_PLANES;
        buf.m.planes = planes;

        if (xioctl(fd, VIDIOC_QBUF, &buf) < 0) {
            perror("VIDIOC_QBUF");
            exit(EXIT_FAILURE);
        }
    }
}

void camera::stream_on(int fd)
{
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    if (xioctl(fd, VIDIOC_STREAMON, &type) < 0) {
        perror("VIDIOC_STREAMON");
        exit(EXIT_FAILURE);
    }
}

void camera::stream_off(int fd)
{
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
    if (xioctl(fd, VIDIOC_STREAMOFF, &type) < 0) {
        perror("VIDIOC_STREAMOFF");
    }
}

void camera::wait_for_frame(int fd, uint32_t timeout_sec)
{
    fd_set fds;
    struct timeval tv;
    int ret;

    FD_ZERO(&fds);
    FD_SET(fd, &fds);

    tv.tv_sec = timeout_sec;
    tv.tv_usec = 0;

    ret = select(fd + 1, &fds, NULL, NULL, &tv);
    if (ret < 0) {
        perror("select");
        exit(EXIT_FAILURE);
    }
    if (ret == 0) {
        fprintf(stderr, "select timeout after %u seconds\n", timeout_sec);
        exit(EXIT_FAILURE);
    }
}

void camera::save_frame_to_file(const char *filename, const void *data, size_t size)
{
    FILE *fp = fopen(filename, "wb");
    if (!fp) {
        perror("fopen output");
        exit(EXIT_FAILURE);
    }

    if (fwrite(data, 1, size, fp) != size) {
        perror("fwrite");
        fclose(fp);
        exit(EXIT_FAILURE);
    }

    fclose(fp);
    printf("Saved %zu bytes to %s\n", size, filename);
}

void camera::capture_one_frame(int fd,
                               struct buffer *buffers,
                               uint32_t skip_frames,
                               uint32_t timeout_sec,
                               const char *output)
{
    capture_one_frame_data(fd, buffers, skip_frames, timeout_sec, output);
}

QByteArray camera::capture_next_frame_data(int fd,
                                           struct buffer *buffers,
                                           uint32_t timeout_sec,
                                           const char *output)
{
    struct v4l2_buffer buf;
    struct v4l2_plane planes[VIDEO_MAX_PLANES];
    CLEAR(buf);
    CLEAR(planes);

    for (;;) {
        wait_for_frame(fd, timeout_sec);

        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.length = VIDEO_MAX_PLANES;
        buf.m.planes = planes;

        if (xioctl(fd, VIDIOC_DQBUF, &buf) < 0) {
            if (errno == EAGAIN) {
                continue;
            }
            perror("VIDIOC_DQBUF");
            exit(EXIT_FAILURE);
        }

        const QByteArray frameData(static_cast<const char *>(buffers[buf.index].start),
                                   static_cast<qsizetype>(buf.m.planes[0].bytesused));
        if (output && output[0] != '\0') {
            save_frame_to_file(output, frameData.constData(), static_cast<size_t>(frameData.size()));
        }

        if (xioctl(fd, VIDIOC_QBUF, &buf) < 0) {
            perror("VIDIOC_QBUF recycle");
            exit(EXIT_FAILURE);
        }

        return frameData;
    }

    return {};
}

QByteArray camera::capture_one_frame_data(int fd,
                                          struct buffer *buffers,
                                          uint32_t skip_frames,
                                          uint32_t timeout_sec,
                                          const char *output)
{
    for (uint32_t frame = 0; ; ++frame) {
        struct v4l2_buffer buf;
        struct v4l2_plane planes[VIDEO_MAX_PLANES];
        CLEAR(buf);
        CLEAR(planes);

        wait_for_frame(fd, timeout_sec);

        buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE;
        buf.memory = V4L2_MEMORY_MMAP;
        buf.length = VIDEO_MAX_PLANES;
        buf.m.planes = planes;

        if (xioctl(fd, VIDIOC_DQBUF, &buf) < 0) {
            if (errno == EAGAIN) {
                continue;
            }
            perror("VIDIOC_DQBUF");
            exit(EXIT_FAILURE);
        }

        if (frame < skip_frames) {
            printf("Skip frame %u, bytesused=%u\n", frame + 1, buf.m.planes[0].bytesused);
        } else {
            printf("Capture frame %u, bytesused=%u\n", frame + 1, buf.m.planes[0].bytesused);
            const QByteArray frameData(static_cast<const char *>(buffers[buf.index].start),
                                       static_cast<qsizetype>(buf.m.planes[0].bytesused));
            if (output && output[0] != '\0') {
                save_frame_to_file(output, frameData.constData(), static_cast<size_t>(frameData.size()));
            }

            if (xioctl(fd, VIDIOC_QBUF, &buf) < 0) {
                perror("VIDIOC_QBUF after save");
            }
            return frameData;
        }

        if (xioctl(fd, VIDIOC_QBUF, &buf) < 0) {
            perror("VIDIOC_QBUF recycle");
            exit(EXIT_FAILURE);
        }
    }

    return {};
}

void camera::cleanup(struct buffer *buffers, uint32_t count)
{
    if (!buffers) return;
    for (uint32_t i = 0; i < count; ++i) {
        if (buffers[i].start && buffers[i].start != MAP_FAILED) {
            munmap(buffers[i].start, buffers[i].length);
        }
    }
    delete[] buffers;
}
