/* Host tests exercise the real input decoder and transactions without QNX. */
#include "../menu.h"

int screen_open(void) { return 1; }
void screen_close(void) {}
int screen_show(const struct menu *menu) { return menu != 0; }
