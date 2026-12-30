/* Transparent ARGB8888 layer in the QNX lab image. No video pixels are read. */
#ifndef E91_GUIDES_H
#define E91_GUIDES_H
#include <stdlib.h>
#include <string.h>
#include "../src/lab_frame.h"

enum { WIDTH = 720, HEIGHT = 480 };
#define GREEN 0xff55fb7eU
#define AMBER 0xffffce32U
#define RED   0xffff493dU
struct canvas { uint32_t *pixels; unsigned pitch; }; /* pitch in words */

static int drawable(const struct track *t, uint32_t now)
{
    if (t->valid != 1 || t->sequence == 0 || t->sequence > 32767 ||
        t->sequence != t->end || now - t->time_ms >= ANGLE_TTL ||
        t->angle < -MAX_ANGLE || t->angle > MAX_ANGLE) return 0;
    for (int i = 0; i < SAMPLES; ++i) {
        const int16_t *p = t->xy[i];
        if (p[0] < 0 || p[0] >= p[2] || p[2] >= WIDTH ||
            p[1] < 0 || p[1] >= HEIGHT || p[3] < 0 || p[3] >= HEIGHT) return 0;
    }
    return 1;
}

/* Subpixel brush centres along the dominant axis. A single shared outline pass
 * avoids seams at changes of colour. Keep all accesses inside the viewport. */
static void stroke(struct canvas c, int x, int y, int dx, int dy,
                   uint32_t color, int radius)
{
    int n = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    if (!n) n = 1;
    for (int i = 0; i <= n; ++i) {
        int u = x*8 + dx*8*i/n, v = y*8 + dy*8*i/n;
        int pad = (radius + 7)/8;
        for (int j = v/8-pad; j <= v/8+pad; ++j) {
            if ((unsigned)j >= HEIGHT) continue;
            for (int k = u/8-pad; k <= u/8+pad; ++k) {
                if ((unsigned)k >= WIDTH) continue;
                int a = k*8-u, b = j*8-v;
                int d = a*a + b*b;
                if (d <= radius*radius)
                    c.pixels[j*c.pitch+k] = color;
            }
        }
    }
}

static void rails(struct canvas c, const struct track *t, int outline)
{
    const int split[] = {0, 3, 8, SAMPLES-1};
    const uint32_t colors[] = {RED, AMBER, GREEN};
    const int pad = outline ? 9 : 0;
    for (int side = 0; side <= 2; side += 2) {
        for (int band = 2; band >= 0; --band) {
            int start = split[band];
            uint32_t color = outline ? 0xad0a1018U : colors[band];
            for (int i = start; i < split[band+1]; ++i) {
                const int16_t *p = t->xy[i] + side, *q = t->xy[i+1] + side;
                stroke(c, p[0], p[1], q[0]-p[0], q[1]-p[1], color, 19 + pad);
            }
            const int16_t *p = t->xy[start]+side, *q = t->xy[start]+(2-side);
            stroke(c, p[0], p[1], (q[0]-p[0])/5, (q[1]-p[1])/5, color, 16 + pad);
        }
    }
}

/* Small degree readout in the test window. The source frame never encodes yaw. */
static void degrees(struct canvas c, int angle)
{
    static const char *digits[] = {
        "75557","26227","71747","71717","55711",
        "74717","74757","71111","75757","75717"
    };
    int x = 420, value = abs(angle);
    for (int y = 20; y < 54; ++y)
        for (int u = 333; u < 462; ++u) c.pixels[y*c.pitch+u] = 0xda090f17U;
    do {
        const char *bits = digits[value % 10];
        for (int j = 0; j < 20; ++j)
            for (int i = 0; i < 12; ++i)
                if ((bits[j/4]-'0') & (4 >> (i/4)))
                    c.pixels[(27+j)*c.pitch+x+i] = 0xffffffffU;
        value /= 10;
        x -= 16;
    } while (value);
    for (int i = -4; i <= 4; ++i)
        for (int j = -4; j <= 4; ++j)
            if (i*i+j*j <= 20 && i*i+j*j >= 6)
                c.pixels[(31+j)*c.pitch+442+i] = 0xffffffffU;
    int side = (angle > 0) - (angle < 0);
    int dx = 10*side, dy = side ? 0 : -10;
    stroke(c, 355-dx, 37-dy, dx*2, dy*2, AMBER, 11);
    for (int i = -1; i <= 1; i += 2)
        stroke(c, 355+dx, 37+dy, (-dx+i*dy)*7/10, (-dy-i*dx)*7/10, AMBER, 11);
}

static void paint(struct canvas c, const struct track *t)
{
    for (int y = 0; y < HEIGHT; ++y)
        memset(c.pixels + y*c.pitch, 0, WIDTH * sizeof(uint32_t));
    rails(c, t, 1);
    rails(c, t, 0);
    degrees(c, t->angle);
}
#endif
