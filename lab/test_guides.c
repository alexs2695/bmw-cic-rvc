/* C99 tests of the exact rasterizer and validity checks used by QNX. */
#include <assert.h>
#include <stdio.h>
#include "guides.h"

#define PITCH (WIDTH+16)
static uint32_t pixels[HEIGHT][PITCH];
int main(void)
{
    struct track track = {0};
    track.sequence = track.end = 7;
    track.valid = 1;
    track.time_ms = 80;
    for (int i = 0; i < SAMPLES; ++i) {
        track.xy[i][0] = 100 + 5 * i;
        track.xy[i][1] = 420 - 8 * i;
        track.xy[i][2] = 620 - 5 * i;
        track.xy[i][3] = 420 - 8 * i;
    }
    assert(drawable(&track, 81));
    assert(!drawable(&track, 80 + ANGLE_TTL));
    track.time_ms = UINT32_MAX - 100;
    assert(drawable(&track, 35));
    track.end++;
    assert(!drawable(&track, 35));
    track.end--;
    track.valid = 0;
    assert(!drawable(&track, 35));
    track.valid = 1;
    track.xy[2][1] = HEIGHT;
    assert(!drawable(&track, 35));
    track.xy[2][1] = 404;
    track.angle = -541;
    assert(!drawable(&track, 35));
    track.angle = 0;
    for (int j=0; j<HEIGHT; ++j) pixels[j][WIDTH] = 0xDEADBEEF;
    struct canvas out = {&pixels[0][0], PITCH};
    paint(out, &track);
    assert(pixels[420][100] == RED && pixels[420][620] == RED);
    assert(pixels[380][125] == AMBER && pixels[340][570] == GREEN);
    assert(pixels[420][180] == RED && pixels[420][360] == 0);
    assert(pixels[0][0] == 0 && pixels[479][719] == 0);
    track.xy[0][0]=0; track.xy[0][1]=HEIGHT-1;
    track.xy[0][2]=WIDTH-1; track.xy[0][3]=HEIGHT-1;
    paint(out, &track);
    assert(pixels[HEIGHT-1][0] == RED && pixels[HEIGHT-1][WIDTH-1] == RED);
    for (int j=0; j<HEIGHT; ++j) assert(pixels[j][WIDTH] == 0xDEADBEEF);
    puts("OK: validity, timeout, wraparound, colours, transparency, clipping and stride");
}
