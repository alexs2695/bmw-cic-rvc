#ifndef E91_MENU_H
#define E91_MENU_H

enum action { BACKUP, INSTALL, ACTIVATE, LOGS, REMOVE, EXIT, ACTION_COUNT };
enum status { UNSUPPORTED, BLOCKED, STOCK, INSTALLED, READY_TO_CODE, ACTIVE, RECOVERY };
enum page { SELECT, CONFIRM, WORKING, SUCCESS, FAILED };

struct menu {
    enum status status;
    enum page page;
    enum action selected;
    int confirm;
    unsigned percent;
};

typedef int (*menu_action)(const char *action, struct menu *menu);

int permitted(const struct menu *menu, enum action action);
int menu_run(const char *usb, enum status status, menu_action run);
void menu_progress(struct menu *menu, unsigned percent);
int screen_open(void);
int screen_show(const struct menu *menu);
void screen_close(void);

#endif
