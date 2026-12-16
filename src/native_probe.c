/*
 * native_probe.c — minimal native-execution and input-metadata probe.
 *
 * Purpose (TASK-003, Le_1_Pro): establish two independent facts on the device:
 *   1. can a statically linked, project-built binary *execute* as the `shell`
 *      user under SELinux Enforcing, and with what effective identity/context?
 *   2. can that process *open* the touch node, and what metadata does the kernel
 *      report about it?
 *
 * It performs no read() on the input node, no grab, no injection and no event
 * stream: only metadata ioctls (EVIOCGNAME, EVIOCGID, EVIOCGBIT, EVIOCGABS).
 * It opens nothing else: no framebuffer, no network, no sensors, no files it
 * writes.
 *
 * Exit status (deliberately distinct, so a harness can tell the two questions
 * apart):
 *   0  execution ok, node opened, metadata read
 *   1  usage error (no node path given)
 *   2  execution ok, but opening the node failed (errno printed)
 *   3  node opened, but a metadata ioctl failed (errno printed)
 *   4  execution ok but the device is not an ABS/touch device (no EV_ABS bit)
 */

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/utsname.h>
#include <unistd.h>

#define MARKER "NATIVE_PROBE_V1"

/* ABS axes worth reporting for a direct-input touchscreen. */
static const struct {
    int code;
    const char *name;
} ABS_WANTED[] = {
    { ABS_X, "ABS_X" },
    { ABS_Y, "ABS_Y" },
    { ABS_MT_SLOT, "ABS_MT_SLOT" },
    { ABS_MT_POSITION_X, "ABS_MT_POSITION_X" },
    { ABS_MT_POSITION_Y, "ABS_MT_POSITION_Y" },
    { ABS_MT_TRACKING_ID, "ABS_MT_TRACKING_ID" },
    { ABS_MT_TOUCH_MAJOR, "ABS_MT_TOUCH_MAJOR" },
    { ABS_MT_TOUCH_MINOR, "ABS_MT_TOUCH_MINOR" },
    { ABS_PRESSURE, "ABS_PRESSURE" },
};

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

static void print_identity(void)
{
    printf("uid=%ld euid=%ld gid=%ld egid=%ld\n",
           (long)getuid(), (long)geteuid(), (long)getgid(), (long)getegid());

    gid_t groups[32];
    int n = getgroups((int)(sizeof(groups) / sizeof(groups[0])), groups);
    if (n < 0) {
        printf("groups: unreadable (errno=%d %s)\n", errno, strerror(errno));
        return;
    }
    printf("groups=");
    for (int i = 0; i < n; i++)
        printf("%s%ld", i ? "," : "", (long)groups[i]);
    printf("\n");
}

static void print_uname(void)
{
    struct utsname u;
    if (uname(&u) < 0) {
        printf("uname: failed (errno=%d %s)\n", errno, strerror(errno));
        return;
    }
    printf("sysname=%s\n", u.sysname);
    printf("kernel_release=%s\n", u.release);
    printf("machine=%s\n", u.machine);
    printf("hostname_len=%zu\n", strlen(u.nodename));
}

static int probe_node(const char *path)
{
    int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        printf("open: FAILED path=%s errno=%d (%s)\n", path, errno, strerror(errno));
        return 2;
    }
    printf("open: ok path=%s flags=O_RDONLY|O_NONBLOCK\n", path);

    int failures = 0;
    char name[256];
    memset(name, 0, sizeof(name));
    if (ioctl(fd, EVIOCGNAME(sizeof(name) - 1), name) < 0) {
        printf("EVIOCGNAME: FAILED errno=%d (%s)\n", errno, strerror(errno));
        failures++;
    } else {
        printf("EVIOCGNAME: %s\n", name);
    }

    struct input_id id;
    memset(&id, 0, sizeof(id));
    if (ioctl(fd, EVIOCGID, &id) < 0) {
        printf("EVIOCGID: FAILED errno=%d (%s)\n", errno, strerror(errno));
        failures++;
    } else {
        printf("EVIOCGID: bustype=0x%04x vendor=0x%04x product=0x%04x version=0x%04x\n",
               id.bustype, id.vendor, id.product, id.version);
    }

    unsigned long evbits[(EV_MAX / (8 * sizeof(unsigned long))) + 1];
    memset(evbits, 0, sizeof(evbits));
    if (ioctl(fd, EVIOCGBIT(0, sizeof(evbits)), evbits) < 0) {
        printf("EVIOCGBIT(EV): FAILED errno=%d (%s)\n", errno, strerror(errno));
        failures++;
        close(fd);
        return 3;
    }
    printf("EV bits: SYN=%d KEY=%d ABS=%d REL=%d MSC=%d FF=%d SW=%d\n",
           !!(evbits[0] & (1UL << EV_SYN)), !!(evbits[0] & (1UL << EV_KEY)),
           !!(evbits[0] & (1UL << EV_ABS)), !!(evbits[0] & (1UL << EV_REL)),
           !!(evbits[0] & (1UL << EV_MSC)), !!(evbits[0] & (1UL << EV_FF)),
           !!(evbits[0] & (1UL << EV_SW)));

    if (!(evbits[0] & (1UL << EV_ABS))) {
        printf("verdict: not an ABS (touch-like) device\n");
        close(fd);
        return 4;
    }

    for (size_t i = 0; i < sizeof(ABS_WANTED) / sizeof(ABS_WANTED[0]); i++) {
        struct input_absinfo ai;
        memset(&ai, 0, sizeof(ai));
        if (ioctl(fd, EVIOCGABS(ABS_WANTED[i].code), &ai) < 0) {
            printf("%s: absent (errno=%d %s)\n", ABS_WANTED[i].name, errno, strerror(errno));
            continue;
        }
        printf("%s: value=%d min=%d max=%d fuzz=%d flat=%d resolution=%d\n",
               ABS_WANTED[i].name, ai.value, ai.minimum, ai.maximum,
               ai.fuzz, ai.flat, ai.resolution);
    }

    close(fd);
    printf("close: ok\n");
    return failures ? 3 : 0;
}

int main(int argc, char **argv)
{
    signal(SIGALRM, on_alarm);
    alarm(5); /* bound the whole run */

    printf("%s\n", MARKER);
    printf("build: static 32-bit ARM probe, project-built (see reports/TASK-003)\n");
    print_identity();
    printf("pointer_size=%zu bits=%u\n", sizeof(void *), (unsigned)(8 * sizeof(void *)));
    print_uname();
    print_selinux_context();

    if (argc != 2) {
        printf("usage: %s /dev/input/eventN\n", argv[0]);
        return 1;
    }

    int rc = probe_node(argv[1]);
    alarm(0);
    printf("RESULT rc=%d\n", rc);
    return rc;
}
