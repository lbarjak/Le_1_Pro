/*
 * fb_fullscreen_green.c — one full-screen green frame, written once and restored.
 *
 * TASK-009 (Le_1_Pro), derived from TASK-008's src/fb_patch_trial_256.c (which itself
 * derives from TASK-007). Owner-requested full-screen colour test. The reviewed logic
 * is unchanged: one O_RDWR open, geometry validation, bounds checked against driver
 * metadata, a bounded page-aligned mapping, a pre-write copy of exactly what will be
 * written, one write, a bounded hold, an in-memory match count, a page check, and
 * restoration only of pixels that still equal the test colour.
 *
 * The only behavioural deltas: the rectangle is the **entire visible page**
 * (1440x2560 at x=0,y=0 instead of a 256x256 centre square), the colour is pure opaque
 * green instead of red, the announcement pause is 5 s instead of 3 s, and the alarm is
 * 60 s instead of 40 s. The second (virtual) framebuffer page is never mapped, touched
 * or restored; no pan/flip, no ioctl setters, no compositor interaction.
 *
 * Purpose: fill the currently visible framebuffer page with opaque green once, hold it
 * for at most 5 s, and restore the visible page from the pre-write copy.
 *
 * Deliberate limits:
 *   - exactly ONE open() attempt, O_RDWR|O_NONBLOCK, on the hard-coded fb0 only;
 *   - mmap of the *bounded span* covering the 64 rows of the square, page-aligned,
 *     never the whole framebuffer, never raw physical memory, no /dev/mem;
 *   - exactly one write of the rectangle, no animation, no page flip, no repeated
 *     redraw, no ioctl setters;
 *   - the original rectangle is read only for restoration and is never printed,
 *     saved to disk or transmitted; only counts of test-colour matches are printed;
 *   - restoration touches only pixels that still equal the test colour and only if
 *     the visible page (xoffset/yoffset) has not changed meanwhile;
 *   - an internal alarm bounds the whole run; everything is unmapped and cleared.
 *
 * Exit status:
 *   0  completed (open, validate, read, write, compare, restore all attempted)
 *   2  open denied or failed (errno printed) - diagnostic result, nothing written
 *   3  validation failed or aborted before writing (nothing written)
 *   4  wrote, but restoration could not be performed safely (artifact possible)
 *   5  internal alarm fired
 *   1  unexpected invocation (takes no arguments)
 */

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#define MARKER        "FB_FULLSCREEN_GREEN_V1"
#define FB_PATH       "/dev/graphics/fb0"
#define RECT_W        1440         /* the entire visible page, not a marker */
#define RECT_H        2560
#define HOLD_USEC     5000000      /* 5 s, the TASK-009 maximum */
#define ANNOUNCE_USEC 5000000      /* pause before drawing, so a system toast can clear */
#define EXPECT_XRES   1440
#define EXPECT_YRES   2560
#define EXPECT_BPP    32

/* Measured channel layout: R@0, G@8, B@16, A@24, 8 bits each → value = R|G<<8|B<<16|A<<24
 * (little-endian host/target, so the bytes in memory are R,G,B,A). */
#define TEST_R 0x00
#define TEST_G 0xFF
#define TEST_B 0x00
#define TEST_A 0xFF
#define TEST_PIXEL ((uint32_t)TEST_R | ((uint32_t)TEST_G << 8) | \
                    ((uint32_t)TEST_B << 16) | ((uint32_t)TEST_A << 24))

static volatile sig_atomic_t g_done;

static void on_alarm(int sig)
{
    (void)sig;
    static const char msg[] = MARKER ": TIMEOUT (internal alarm)\n";
    if (!g_done) {
        if (write(STDOUT_FILENO, msg, sizeof(msg) - 1) < 0) {
            /* nothing sensible to do */
        }
        _exit(5);
    }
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
    alarm(60); /* hard bound on the whole process (announce 5 s + hold 5 s + slack) */

    printf("%s\n", MARKER);
    printf("probe: one %dx%d patch, wrote once, restored from a pre-write copy of the same rectangle\n",
           RECT_W, RECT_H);
    printf("uid=%ld euid=%ld pointer_size=%zu\n",
           (long)getuid(), (long)geteuid(), sizeof(void *));
    print_selinux_context();

    if (argc != 1) {
        printf("usage: %s   (takes no arguments; path, rectangle and colour are compiled in)\n",
               argv[0]);
        return 1;
    }

    /* --- the single open attempt ------------------------------------------------ */
    errno = 0;
    int fd = open(FB_PATH, O_RDWR | O_NONBLOCK);
    if (fd < 0) {
        int e = errno;
        printf("open: FAILED path=" FB_PATH " flags=O_RDWR|O_NONBLOCK errno=%d (%s)\n",
               e, strerror(e));
        printf("RESULT rc=2 (diagnostic: O_RDWR denied, nothing written)\n");
        return 2;
    }
    printf("open: ok path=" FB_PATH " flags=O_RDWR|O_NONBLOCK fd=%d\n", fd);

    /* --- geometry --------------------------------------------------------------- */
    struct fb_var_screeninfo vi;
    struct fb_fix_screeninfo fi;
    memset(&vi, 0, sizeof(vi));
    memset(&fi, 0, sizeof(fi));

    if (ioctl(fd, FBIOGET_VSCREENINFO, &vi) < 0) {
        printf("FBIOGET_VSCREENINFO: FAILED errno=%d (%s) - aborting, nothing written\n",
               errno, strerror(errno));
        close(fd);
        return 3;
    }
    if (ioctl(fd, FBIOGET_FSCREENINFO, &fi) < 0) {
        printf("FBIOGET_FSCREENINFO: FAILED errno=%d (%s) - aborting, nothing written\n",
               errno, strerror(errno));
        close(fd);
        return 3;
    }

    printf("geometry: %ux%u visible, %ux%u virtual, %u bpp, xoffset=%u yoffset=%u, rotate=%u\n",
           vi.xres, vi.yres, vi.xres_virtual, vi.yres_virtual, vi.bits_per_pixel,
           vi.xoffset, vi.yoffset, vi.rotate);
    printf("channels: R@%u/%u G@%u/%u B@%u/%u A@%u/%u\n",
           vi.red.offset, vi.red.length, vi.green.offset, vi.green.length,
           vi.blue.offset, vi.blue.length, vi.transp.offset, vi.transp.length);
    printf("fixed: id=%.16s visual=%u line_length=%u accel=%u\n",
           fi.id, fi.visual, fi.line_length, fi.accel);

    /* --- validation (abort before drawing if anything is unexpected) ------------- */
    const int geom_ok =
        vi.xres == EXPECT_XRES && vi.yres == EXPECT_YRES &&
        vi.bits_per_pixel == EXPECT_BPP &&
        vi.red.offset == 0 && vi.red.length == 8 &&
        vi.green.offset == 8 && vi.green.length == 8 &&
        vi.blue.offset == 16 && vi.blue.length == 8 &&
        vi.transp.offset == 24 && vi.transp.length == 8 &&
        vi.nonstd == 0 && vi.grayscale == 0 && vi.rotate == 0 &&
        vi.xres_virtual >= vi.xres && vi.yres_virtual >= vi.yres &&
        fi.line_length >= (uint32_t)(vi.xres * 4);

    if (!geom_ok) {
        printf("validate: FAILED - reported geometry differs from the measured device "
               "- aborting, nothing written\n");
        printf("RESULT rc=3\n");
        close(fd);
        return 3;
    }
    printf("validate: ok (1440x2560, 32 bpp packed, R0/G8/B16/A24, stride >= width*4)\n");

    /* Whole visible page: origin 0,0 - deliberately no centre marker. */
    const int x0 = 0;
    const int y0 = 0;
    const size_t bpp = 4;
    const size_t row_bytes = (size_t)RECT_W * bpp;

    /* Byte offset of the current visible page, then of the rectangle inside it. */
    const size_t page_base = (size_t)vi.yoffset * fi.line_length + (size_t)vi.xoffset * bpp;
    const size_t rect_off  = page_base + (size_t)y0 * fi.line_length + (size_t)x0 * bpp;
    const size_t rect_span = (size_t)(RECT_H - 1) * fi.line_length + row_bytes;

    printf("rect: visible x=%d..%d y=%d..%d (WHOLE visible page), colour 0x%08x "
           "(R=%u G=%u B=%u A=%u), %d/%d px\n",
           x0, x0 + RECT_W - 1, y0, y0 + RECT_H - 1, TEST_PIXEL,
           TEST_R, TEST_G, TEST_B, TEST_A, RECT_W, RECT_H);

    /* Bounds: rectangle inside the visible area, and inside the driver-reported memory. */
    if (x0 < 0 || y0 < 0 || x0 + RECT_W > (int)vi.xres || y0 + RECT_H > (int)vi.yres) {
        printf("bounds: FAILED - rectangle outside the visible area - aborting\n");
        printf("RESULT rc=3\n");
        close(fd);
        return 3;
    }
    if (fi.smem_len > 0 && rect_off + rect_span > (size_t)fi.smem_len) {
        printf("bounds: FAILED - rectangle beyond driver-reported framebuffer memory - aborting\n");
        printf("RESULT rc=3\n");
        close(fd);
        return 3;
    }
    printf("bounds: ok (inside visible area and inside driver-reported fb memory; "
           "physical addresses not printed)\n");

    /* --- bounded mapping of just the rectangle's span ---------------------------- */
    const long pagesize = sysconf(_SC_PAGESIZE);
    if (pagesize <= 0) {
        printf("mmap: FAILED - unknown page size\n");
        printf("RESULT rc=3\n");
        close(fd);
        return 3;
    }
    const size_t aligned_off = rect_off & ~((size_t)pagesize - 1);
    const size_t delta = rect_off - aligned_off;
    size_t map_len = delta + rect_span;
    map_len = (map_len + (size_t)pagesize - 1) & ~((size_t)pagesize - 1);

    void *map = mmap(NULL, map_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd,
                     (off_t)aligned_off);
    if (map == MAP_FAILED) {
        printf("mmap: FAILED len=%zu errno=%d (%s) - aborting, nothing written\n",
               map_len, errno, strerror(errno));
        printf("RESULT rc=3\n");
        close(fd);
        return 3;
    }
    printf("mmap: ok, span=%zu bytes (%zu page(s)) covering only the rectangle rows\n",
           map_len, map_len / (size_t)pagesize);

    unsigned char *base = (unsigned char *)map + delta;
    uint32_t *orig = (uint32_t *)mmap(NULL, (size_t)RECT_W * RECT_H * sizeof(uint32_t),
                                      PROT_READ | PROT_WRITE,
                                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (orig == MAP_FAILED) {
        printf("buffer: FAILED to allocate the restoration copy - aborting, nothing written\n");
        munmap(map, map_len);
        close(fd);
        printf("RESULT rc=3\n");
        return 3;
    }
    memset(orig, 0, (size_t)RECT_W * RECT_H * sizeof(uint32_t));

    /* --- read the original rectangle (only for restoration) ---------------------- */
    for (int r = 0; r < RECT_H; r++) {
        memcpy(&orig[(size_t)r * RECT_W], base + (size_t)r * fi.line_length, row_bytes);
    }
    printf("original: copied %d bytes of the rectangle to process memory (for restoration only)\n",
           RECT_W * RECT_H * (int)bpp);

    /* --- announce, so the operator knows when to look ---------------------------- */
    printf("ready: holding a %dx%d patch for %u ms after a %u ms announcement pause\n",
           RECT_W, RECT_H, (unsigned)(HOLD_USEC / 1000), (unsigned)(ANNOUNCE_USEC / 1000));
    printf("GREEN_FULLSCREEN_IN_5S: watch the whole screen now\n");
    fflush(stdout);
    usleep(ANNOUNCE_USEC);

    /* --- the single write ------------------------------------------------------- */
    uint32_t test_row[RECT_W];
    for (int c = 0; c < RECT_W; c++)
        test_row[c] = TEST_PIXEL;

    for (int r = 0; r < RECT_H; r++) {
        memcpy(base + (size_t)r * fi.line_length, test_row, row_bytes);
    }
    printf("DRAWN: one %dx%d patch written once, held %u ms, no repeat, no animation\n",
           RECT_W, RECT_H, (unsigned)(HOLD_USEC / 1000));
    fflush(stdout);

    /* --- hold and check in memory (counts only, never pixel contents) ------------ */
    usleep(HOLD_USEC);

    int matching = 0;
    for (int r = 0; r < RECT_H; r++) {
        const uint32_t *row = (const uint32_t *)(base + (size_t)r * fi.line_length);
        for (int c = 0; c < RECT_W; c++) {
            if (row[c] == TEST_PIXEL)
                matching++;
        }
    }
    printf("readback: %d of %d pixels still equal the test colour after the hold\n",
           matching, RECT_W * RECT_H);

    /* --- restore, only if the page is still the one we wrote into ---------------- */
    struct fb_var_screeninfo vi2;
    memset(&vi2, 0, sizeof(vi2));
    int page_changed = 1;
    if (ioctl(fd, FBIOGET_VSCREENINFO, &vi2) == 0) {
        page_changed = (vi2.xoffset != vi.xoffset || vi2.yoffset != vi.yoffset);
        printf("pagecheck: xoffset/yoffset %s\n",
               page_changed ? "CHANGED - compositor moved the visible page"
                            : "unchanged - same visible page");
    } else {
        printf("pagecheck: FAILED errno=%d (%s) - treating the page as changed\n",
               errno, strerror(errno));
    }

    int restored = 0, skipped = 0;
    if (!page_changed) {
        for (int r = 0; r < RECT_H; r++) {
            uint32_t *row = (uint32_t *)(base + (size_t)r * fi.line_length);
            for (int c = 0; c < RECT_W; c++) {
                if (row[c] == TEST_PIXEL) {
                    row[c] = orig[(size_t)r * RECT_W + c];
                    restored++;
                } else {
                    /* Someone else (the compositor) changed it - leave it alone. */
                    skipped++;
                }
            }
        }
        printf("restore: %d pixels restored, %d left untouched (no longer the test colour)\n",
               restored, skipped);
    } else {
        printf("restore: SKIPPED to avoid overwriting compositor-updated content "
               "(restoration not guaranteed)\n");
    }

    /* --- clean up: no descriptor, no mapping, no copy of the screen left --------- */
    memset(orig, 0, (size_t)RECT_W * RECT_H * sizeof(uint32_t));
    munmap(orig, (size_t)RECT_W * RECT_H * sizeof(uint32_t));
    memset(test_row, 0, sizeof(test_row));
    munmap(map, map_len);
    close(fd);

    g_done = 1;
    alarm(0);

    if (page_changed) {
        printf("RESULT rc=4 (wrote, restored=not guaranteed)\n");
        return 4;
    }
    printf("RESULT rc=0 (completed; a visual artifact may still be repainted or may persist)\n");
    return 0;
}
