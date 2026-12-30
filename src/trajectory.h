// E91 laboratory model. Coordinates are metres behind the camera and to the right.
// The steering ratio, optical model and rear offset are deliberately test values.
#ifndef E91_TRAJECTORY_H
#define E91_TRAJECTORY_H
#include <math.h>

namespace trajectory {
const int STEPS = 24;
const int LIMIT = 540;
const double WIDTH = 1.817;
const double WHEELBASE = 2.760;
const double RATIO = 16.0;
const double REAR = 0.94;
const double RAD = 0.017453292519943295;

struct Pixel { int x, y; };

// Follow the two outer rear corners of a bicycle model at a fixed steering angle.
inline Pixel corner(int steering, int side, int step)
{
    const double k = tan(steering * RAD / RATIO) / WHEELBASE;
    const double s = 0.48 + 0.12 * step;
    const double sn = sin(s * k), cs = cos(s * k);
    const double x = (steering ? (1.0 - cs) / k : 0.0) + REAR * sn + side * WIDTH * 0.5 * cs;
    const double z = (steering ? sn / k : s) + REAR * (cs - 1.0) - side * WIDTH * 0.5 * sn;
    // Mirrored rear view, matching the test bay in lab/picture.py.
    const double down = sin(23 * RAD), forward = cos(23 * RAD);
    const double depth = z * forward + 0.83 * down;
    Pixel p = {int(360.5 + 220.0 * x / depth),
               int(240.5 + 220.0 * (0.83 * forward - z * down) / depth)};
    return p;
}
}
#endif
