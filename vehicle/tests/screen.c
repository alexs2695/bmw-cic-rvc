/* Host tests exercise the real input decoder and transactions without QNX. */
#include "../menu.h"
#include <stdio.h>

int screen_open(void) { return 1; }
void screen_close(void) {}
int screen_show(const struct menu *menu)
{
    if (menu->selected == INSTALL) {
        if (menu->page == WORKING || menu->page == SUCCESS)
            printf("PROGRESS %u\n", menu->percent);
        if (menu->page == FAILED) printf("FAILED %u\n", menu->percent);
    }
    return 1;
}
