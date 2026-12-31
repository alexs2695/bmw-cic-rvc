/* The USB menu owns one maintenance lock and permits one action per insertion. */
#include "menu.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#if defined(E91_REHEARSAL) && !defined(E91_HMI_FIXTURE)
#define CONTROLLER "dev/ipc/ioc/ch4"
#else
#define CONTROLLER "/dev/ipc/ioc/ch4"
#endif

static const char *const command[] = {"backup", "install", "activate", "logs", "remove"};
static volatile sig_atomic_t stopping;

static void stop(int sig)
{
    (void)sig;
    stopping = 1;
}

int permitted(const struct menu *menu, enum action action)
{
    switch (action) {
    case EXIT:
    case LOGS: return 1;
    case BACKUP: return menu->status != UNSUPPORTED;
    case INSTALL: return menu->status == STOCK;
    case ACTIVATE: return menu->status == READY_TO_CODE;
    case REMOVE: return menu->status == INSTALLED || menu->status == READY_TO_CODE ||
                         menu->status == ACTIVE || menu->status == RECOVERY;
    default: return 0;
    }
}

enum key { NONE, LEFT, RIGHT, PRESS, BACK };
struct controller {
    uint16_t position;
    int have_position;
    int pressed;
};

/* E5:01, seven-byte iDrive messages. Ignore unrelated MOST traffic and
 * the optional sequence prefix. A click needs a fresh down/up pair. */
static enum key decode(struct controller *knob, const unsigned char *f)
{
    const unsigned char *p = f + 12;
    if (f[0] != 18 || f[3] != 0xe5 || f[4] != 1 || f[5] != 0x0c ||
        f[7] != 0x0c || f[9] != 7 || f[19] != 0xfa || f[20] != 0xde ||
        p[0] != 1 || p[1] != 0x1d) return NONE;
    if (f[6] == 0x10 && p[5] == 0x1e && !p[6]) {
        uint16_t next = (p[3] << 8) | p[4];
        int16_t delta = (int16_t)(next - knob->position);
        knob->position = next;
        knob->pressed = 0;
        /* The absolute position survives a USB reinsertion. Establish a
         * baseline before treating a change as a deliberate turn. */
        if (!knob->have_position) {
            knob->have_position = 1;
            return NONE;
        }
        if (delta > 0 && delta <= 8) return RIGHT;
        if (delta < 0 && delta >= -8) return LEFT;
    }
    if (f[6] != 0x20 || p[4] != 0) return NONE;
    if (!p[5] && p[6] == 2 && p[3] == 1) {
        knob->pressed = 0;
        return BACK;
    }
    if (p[5] != 0x1e || p[6] != 1) return NONE;
    if (p[3] == 1) knob->pressed = 1;
    if (!p[3] && knob->pressed) {
        knob->pressed = 0;
        return PRESS;
    }
    return NONE;
}

/* Return 1 to close, 2 to execute, 0 to keep navigating. */
static int navigate(struct menu *menu, enum key key)
{
    if (menu->page == CONFIRM) {
        if (key == RIGHT) menu->confirm = 1;
        if (key == LEFT) menu->confirm = 0;
        if (key == PRESS && menu->confirm) return 2;
        if (key == PRESS || key == BACK) menu->page = SELECT;
        return 0;
    }
    if (key == BACK || (key == PRESS && menu->selected == EXIT)) return 1;
    if (key == LEFT && menu->selected > BACKUP) menu->selected--;
    if (key == RIGHT && menu->selected < EXIT) menu->selected++;
    if (key == PRESS && permitted(menu, menu->selected)) {
        menu->page = CONFIRM;
        menu->confirm = 0;
    }
    return 0;
}

void menu_progress(struct menu *menu, unsigned percent)
{
    if (!menu || menu->selected != INSTALL || percent <= menu->percent) return;
    menu->percent = percent;
    /* A display fault must never interrupt a backup or leave the flash writable. */
    if (!screen_show(menu)) puts("WARN progress display unavailable");
}

static int execute(struct menu *menu, menu_action run)
{
    const char *action = command[menu->selected];
    menu->page = WORKING;
    if (!screen_show(menu)) return 0;
    printf("START %s\n", action);
    if (fflush(stdout) || stopping) return 0;
    int ok = run(action, menu);
    printf("%s %s\n", ok ? "DONE" : "ERROR", action);
    if (fflush(stdout)) ok = 0;
    sync();
    menu->page = ok ? SUCCESS : FAILED;
    if (ok && menu->selected == INSTALL) menu->percent = 100;
    return ok;
}

static int interact(int input, const char *marker, struct menu *menu, menu_action run)
{
    unsigned char data[4096];
    struct controller knob = {0, 0, 0};
    int ok = 1;
    time_t last = time(NULL);
    if (!screen_show(menu)) return 0;
    puts("1019C USB MENU ready");
    fflush(stdout);
    while (!stopping && time(NULL) - last < 90 && !access(marker, R_OK)) {
        ssize_t size = read(input, data, sizeof data);
        if (size < 0 && (errno == EAGAIN || errno == EINTR)) {
            usleep(30000);
            continue;
        }
        if (size <= 0) return 0;
        for (int i = 0; i + 21 <= size; i++) {
            enum key key = decode(&knob, data + i);
            if (key == NONE) continue;
            i += 20;
            last = time(NULL);
            if (menu->page == SUCCESS || menu->page == FAILED) {
                if (key == PRESS || key == BACK) return ok;
                continue;
            }
            int next = navigate(menu, key);
            if (next == 1) return ok;
            if (next == 2) {
                if (access(marker, R_OK) || stopping) return 0;
                ok = execute(menu, run);
                if (menu->page == WORKING || !screen_show(menu)) return 0;
                last = time(NULL);
                continue;
            }
            if (!screen_show(menu)) return 0;
        }
    }
    return ok;
}

int menu_run(const char *usb, enum status status, menu_action run)
{
    char marker[80];
    snprintf(marker, sizeof marker, "%s/E91/START.TXT", usb);
    if (access(marker, R_OK)) {
        puts("STOP USB marker missing");
        return 0;
    }
    struct menu menu = {status, SELECT, BACKUP, 0, 0};
    int input = open(CONTROLLER, O_RDONLY | O_NONBLOCK);
    if (input < 0) {
        puts("STOP iDrive not available");
        return 0;
    }
    signal(SIGINT, stop);
    signal(SIGTERM, stop);
    signal(SIGHUP, stop);
    signal(SIGPIPE, SIG_IGN);
    int ok = screen_open() && interact(input, marker, &menu, run);
    screen_close();
    close(input);
    puts(ok ? "MENU closed" : "MENU error");
    return ok;
}
