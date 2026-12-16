/*
 * fb_probe.c — read-only framebuffer reachability probe (TASK-004, Le_1_Pro).
 *
 * One question, answered with a real syscall instead of a permission check:
 * can an unprivileged, project-built native process open /dev/graphics/fb0, and
 * if so, does the kernel hand out its geometry metadata?
 *
 * Deliberately minimal and deliberately harmless:
 *   - exactly ONE open() attempt, O_RDONLY | O_NONBLOCK, no retry, no O_RDWR;
 *   - no mmap(), no read(), no write(), no drawing, no ioctl that changes state;
 *   - only FBIOGET_VSCREENINFO and FBIOGET_FSCREENINFO;
 *   - physical addresses (smem_start) and frame memory length are NOT printed;
 *   - no other node, no touch events, no network, no persistent state.
 *
 * Exit status separates "execution worked" from "the diagnostic outcome":
 *   0  probe ran, fb0 opened, both metadata ioctls succeeded
 *   2  probe ran, fb0 open was DENIED (errno printed) - a valid diagnostic result
 *   3  probe ran, fb0 opened, but a metadata ioctl failed
 *   1  unexpected invocation (arguments supplied; the probe takes none)
 *   5  internal alarm fired
 */

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define MARKER "FB_PROBE_V1"
#define FB_PATH "/dev/graphics/fb0"

static void on_alarm(int sig)
{
    (void)sig;
    static const char msg[] = MARKER ": TIMEOUT (internal alarm), aborting\n";
    if (write(STDOUT_FILENO, msg, sizeof(msg) - 1) < 0) {
        /* nothing sensible to do */
    }
    _exit(5);
}

static void print_selinux_context(void)
{
    char buf[256];
    int fd = open("/proc/self/attr/current", O_RDONLY);
    if (fd < 0) {
        printf("selinux_context: unreadable (errno=%d %s)\n", errno, strerror(errno));
        return;
    }
    ssize_t n = read(fd, buf, sizeof(buf) - 1);
    close(fd);
    if (n <= 0) {
        printf("selinux_context: unreadable (errno=%d %s)\n", errno, strerror(errno));
        return;
    }
    buf[n] = '\0';
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\0'))
        buf[--n] = '\0';
    printf("selinux_context: %s\n", buf);
}

int main(int argc, char **argv)
{
    (void)argv;
    signal(SIGALRM, on_alarm);
    alarm(5);

    printf("%s\n", MARKER);
    printf("probe: read-only reachability of " FB_PATH " (no mmap, no read, no write)\n");
    printf("uid=%ld euid=%ld pointer_size=%zu\n",
           (long)getuid(), (long)geteuid(), sizeof(void *));
    print_selinux_context();

    if (argc != 1) {
        printf("usage: %s  (takes no arguments, path is compiled in)\n", argv[0]);
        return 1;
    }

    /* The single, only open attempt of this program. */
    errno = 0;
    int fd = open(FB_PATH, O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        int e = errno;
        printf("open: DENIED path=" FB_PATH " flags=O_RDONLY|O_NONBLOCK errno=%d (%s)\n",
               e, strerror(e));
        printf("RESULT rc=2 (diagnostic: open denied)\n");
        alarm(0);
        return 2;
    }
    printf("open: ok path=" FB_PATH " flags=O_RDONLY|O_NONBLOCK fd=%d\n", fd);

    int failures = 0;

    struct fb_var_screeninfo vi;
    memset(&vi, 0, sizeof(vi));
    errno = 0;
    if (ioctl(fd, FBIOGET_VSCREENINFO, &vi) < 0) {
        printf("FBIOGET_VSCREENINFO: FAILED errno=%d (%s)\n", errno, strerror(errno));
        failures++;
    } else {
        printf("FBIOGET_VSCREENINFO: xres=%u yres=%u xres_virtual=%u yres_virtual=%u\n",
               vi.xres, vi.yres, vi.xres_virtual, vi.yres_virtual);
        printf("  offsets: xoffset=%u yoffset=%u\n", vi.xoffset, vi.yoffset);
        printf("  bits_per_pixel=%u grayscale=%u nonstd=%u activate=%u height=%u width=%u\n",
               vi.bits_per_pixel, vi.grayscale, vi.nonstd, vi.activate, vi.height, vi.width);
        printf("  rotate=%u\n", vi.rotate);
        printf("  red:   offset=%u length=%u msb_right=%u\n",
               vi.red.offset, vi.red.length, vi.red.msb_right);
        printf("  green: offset=%u length=%u msb_right=%u\n",
               vi.green.offset, vi.green.length, vi.green.msb_right);
        printf("  blue:  offset=%u length=%u msb_right=%u\n",
               vi.blue.offset, vi.blue.length, vi.blue.msb_right);
        printf("  transp:offset=%u length=%u msb_right=%u\n",
               vi.transp.offset, vi.transp.length, vi.transp.msb_right);
    }

    struct fb_fix_screeninfo fi;
    memset(&fi, 0, sizeof(fi));
    errno = 0;
    if (ioctl(fd, FBIOGET_FSCREENINFO, &fi) < 0) {
        printf("FBIOGET_FSCREENINFO: FAILED errno=%d (%s)\n", errno, strerror(errno));
        failures++;
    } else {
        /* smem_start (physical address) and smem_len are intentionally not printed. */
        printf("FBIOGET_FSCREENINFO: id=%.16s type=%u visual=%u line_length=%u accel=%u\n",
               fi.id, fi.type, fi.visual, fi.line_length, fi.accel);
        printf("  (smem_start and smem_len omitted on purpose)\n");
    }

    errno = 0;
    if (close(fd) < 0) {
        printf("close: FAILED errno=%d (%s)\n", errno, strerror(errno));
        failures++;
    } else {
        printf("close: ok\n");
    }

    alarm(0);
    printf("RESULT rc=%d\n", failures ? 3 : 0);
    return failures ? 3 : 0;
}
