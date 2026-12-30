/* E91 lab only. Host I420 on QEMU plane 6, QNX ARGB guides on GF1, BMW UI
 * on top. The viewport matches the 1019C D8.C04 request. */
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include "gf.h"
#include "guides.h"

static volatile uint32_t *reg;
static void *layer, *buf[2];
static Surface surface[2];
static int front = -1;
static struct track prev;

static uint32_t ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint32_t)t.tv_sec * 1000U + t.tv_nsec / 1000000;
}

static int get(const char *file, void *data, size_t size)
{
    int fd = open(file, O_RDONLY);
    if (fd < 0) return 0;
    int ok = read(fd, data, size) == (int)size;
    close(fd);
    return ok;
}

static void heartbeat(uint32_t ts)
{
    int fd = open(HEALTH_FILE, O_CREAT | O_WRONLY, 0600);
    if (fd < 0) return;
    if (write(fd, &ts, sizeof ts) != sizeof ts) unlink(HEALTH_FILE);
    close(fd);
}

static int init_layer(void)
{
    void *dev = NULL, *display = NULL;
    uint32_t di[128] = {0}, si[128] = {0};
    if (reg[3] != 0x27543160U || reg[80] ||
        gf_dev_attach(&dev, NULL, di) || gf_display_attach(&display, dev, 0, si) ||
        gf_layer_attach(&layer, display, 1, 1) || gf_dev_select_zone(dev, 2)) return 0;
    for (int i = 0; i < 2; ++i) {
        Surface *s = &surface[i];
        if (gf_surface_create_layer(&buf[i], &layer, 1, 0, WIDTH, HEIGHT, 0x1420, NULL, 0))
            return 0;
        gf_surface_get_info(buf[i], s);
        if (!s->addr || s->format != 0x1420 || s->width != WIDTH || s->height != HEIGHT ||
            s->stride < WIDTH * 4 || s->stride % 4) return 0;
    }
    return 1;
}

static int owned(void)
{
    return front >= 0 && reg[80] && reg[82] == (surface[front].phys_lo & 0x01ffffffU);
}

static void hide(void)
{
    if (owned()) {
        gf_layer_disable(layer);
        gf_layer_update(layer, 0);
    }
}

static void present(const struct track *t)
{
    /* The display manager may clear the layer when the parking menu opens.
     * Only re-enable an idle layer or update our own buffer. */
    if (reg[3] != 0x27543160U) { hide(); return; }
    if (reg[80] && !owned()) return;
    int next = front;
    if (front < 0 || t->angle != prev.angle || memcmp(t->xy, prev.xy, sizeof t->xy)) {
        next = front == 0 ? 1 : 0;
        struct canvas c = {(uint32_t *)surface[next].addr, surface[next].stride/4};
        paint(c, t);
    } else if (owned()) return;
    if (reg[80] && !owned()) return;
    uint32_t alpha[10] = {0x10102, 0, 0, 0, 255};
    gf_layer_set_surfaces(layer, &buf[next], 1);
    gf_layer_set_src_viewport(layer, 0, 0, WIDTH-1, HEIGHT-1);
    gf_layer_set_dst_viewport(layer, 222, 0, 222+WIDTH-1, HEIGHT-1);
    gf_layer_set_blending(layer, alpha);
    gf_layer_enable(layer);
    if (!gf_layer_update(layer, 0)) {
        front = next;
        prev = *t;
    }
}

static void status(const struct track *t, int valid, int visible, int video)
{
    static uint32_t last;
    static int flags = -1;
    int mask = valid | (visible << 1) | (video << 2);
    if (last == t->sequence && flags == mask) return;
    FILE *f = fopen("/dev/shmem/e91-gfx", "w");
    if (f) {
        fprintf(f, "GF1 %lu %d %d %d %d\n", (unsigned long)t->sequence,
                (int)t->angle, valid, visible, video);
        fclose(f);
        flags = mask;
        last = t->sequence;
    }
}

int main(void)
{
    if (access("/etc/parkmenu-e91-lab", F_OK) || access("/usr/bin/fake-mtp", F_OK)) return 1;
    reg = mmap_device_memory(0, 0x1000,
        PROT_READ | PROT_WRITE | PROT_NOCACHE, 0, 0x13ef0000UL);
    if (reg == MAP_FAILED || reg[0] != 0x514c4159U) return 2;
    int ready = init_layer();
    uint32_t last = reg[0x5c / 4], last_frame = 0, last_beat = 0;
    int moving = 0;
    while (1) {
        char active;
        int requested = get(VIDEO_FILE, &active, 1) && active == '1';
        struct track t = {0};
        int complete = get(TRACK_FILE, &t, sizeof t);
        uint32_t now = ms(), seq = reg[0x5c / 4];
        if (seq != last) {
            last_frame = now;
            moving = 1;
            if (now - last_beat >= 250) {
                heartbeat(now);
                last_beat = now;
            }
        } else if (now - last_frame >= 700) moving = 0;

        int video = requested && moving;
        if (video) {
            reg[0x44 / 4] = 0;
            reg[0x48 / 4] = WIDTH | (HEIGHT << 16);
            reg[0x4c / 4] = 222;
            reg[0x50 / 4] = WIDTH | (HEIGHT << 16);
            reg[0x54 / 4] = 6;
            reg[0x40 / 4] = 3; /* enable, weave two fields */
            if (seq != last) reg[0x60 / 4] = 1;
        } else if (reg[0x40 / 4] & 1) {
            reg[0x40 / 4] = 0;
        }
        int valid = complete && drawable(&t, now);
        if (ready && video && valid) present(&t);
        else hide();
        status(&t, valid, owned(), video);
        last = seq;
        usleep(50000);
    }
}
