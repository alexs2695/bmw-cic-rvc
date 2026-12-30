/* Private SH-4 guest protocol. Never sent to a vehicle or a video source. */
#ifndef E91_LAB_FRAME_H
#define E91_LAB_FRAME_H
#include <stdint.h>
enum { SAMPLES = 25, MAX_ANGLE = 540, ANGLE_TTL = 1800 };
#define TRACK_FILE "/dev/shmem/e91-curve"
#define VIDEO_FILE "/dev/shmem/e91-video"
#define HEALTH_FILE "/dev/shmem/e91-health"
struct track {
    uint32_t sequence, time_ms;
    int16_t angle, valid;
    int16_t xy[SAMPLES][4]; /* each row: left x,y then right x,y */
    uint32_t end;
};
#endif
