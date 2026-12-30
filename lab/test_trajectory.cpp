// Offline geometry checks. No access to QEMU or the physical camera.
#include "../src/trajectory.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main()
{
    using namespace trajectory;
    int count = 0;
    for (int angle = -LIMIT; angle <= LIMIT; ++angle) {
        int previousLeft = 480, previousRight = 480;
        for (int i = 0; i <= STEPS; ++i) {
            Pixel left = corner(angle, -1, i), right = corner(angle, 1, i);
            Pixel reflected = corner(-angle, 1, i);
            assert(left.x >= 0 && right.x < 720 && left.x < right.x);
            assert(left.y >= 0 && left.y < 480 && right.y >= 0 && right.y < 480);
            assert(abs(left.x + reflected.x - 720) <= 1 && abs(left.y - reflected.y) <= 1);
            assert(left.y <= previousLeft && right.y <= previousRight);
            if (angle == 0) assert(left.x + right.x == 720);
            previousLeft = left.y;
            previousRight = right.y;
            count += 2;
        }
    }
    printf("%d points, %d steering angles OK\n", count, 2 * LIMIT + 1);
    return 0;
}
