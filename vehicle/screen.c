/* A temporary displayable, independent of the installed parking plugin.
 * Draw only into the back buffer returned for this displayable by QNX. */
#include "menu.h"
#include "../lab/gf.h"
#include <stdio.h>
#include <string.h>

extern int lmgrComponentConnect(void);
extern int lmgrComponentDisconnect(void);
extern int lmgrRegisterDisplayable(int, int, int, int);
extern int lmgrUnregisterDisplayable(int);
extern int lmgrGetVfb(int, int *);
extern int lmgrUpdateVfb(int);
extern int lmgrShowDisplayables(int *, int, int);
extern int gf_surface_attach_by_sid(void **, void *, unsigned);
extern void gf_surface_free(void *);
extern void gf_display_detach(void *);
extern void gf_dev_detach(void *);
extern int gf_context_create(void **);
extern void gf_context_free(void *);
extern int gf_context_set_surface(void *, void *);
extern unsigned gf_context_set_fgcolor(void *, unsigned);
extern int gf_draw_begin(void *);
extern void gf_draw_end(void *);
extern int gf_draw_rect(void *, int, int, int, int);
extern int gf_draw_flush(void *);
extern int gf_draw_finish(void *);

enum { WIDTH = 1280, HEIGHT = 480, MENU_ID = 311, HMI_ID = 256 };
static void *device, *display, *context;
static int connected, registered, visible, draw_error;

/* Original 5x7 type for the CIC. A row is a five-bit mask, left bit first. */
static const unsigned char font[256][7] = {
    ['A']={14,17,17,31,17,17,17}, ['B']={30,17,17,30,17,17,30},
    ['C']={14,17,16,16,16,17,14}, ['D']={30,17,17,17,17,17,30},
    ['E']={31,16,16,30,16,16,31}, ['F']={31,16,16,30,16,16,16},
    ['G']={14,17,16,23,17,17,14}, ['H']={17,17,17,31,17,17,17},
    ['I']={14,4,4,4,4,4,14},       ['J']={7,2,2,2,2,18,12},
    ['K']={17,18,20,24,20,18,17}, ['L']={16,16,16,16,16,16,31},
    ['M']={17,27,21,21,17,17,17}, ['N']={17,25,25,21,19,19,17},
    ['O']={14,17,17,17,17,17,14}, ['P']={30,17,17,30,16,16,16},
    ['Q']={14,17,17,17,21,18,13}, ['R']={30,17,17,30,20,18,17},
    ['S']={15,16,16,14,1,1,30},   ['T']={31,4,4,4,4,4,4},
    ['U']={17,17,17,17,17,17,14}, ['V']={17,17,17,17,17,10,4},
    ['W']={17,17,17,21,21,27,17}, ['X']={17,17,10,4,10,17,17},
    ['Y']={17,17,10,4,4,4,4},     ['Z']={31,1,2,4,8,16,31},
    ['a']={0,0,14,1,15,17,15},    ['b']={16,16,30,17,17,17,30},
    ['c']={0,0,14,16,16,16,14},   ['d']={1,1,15,17,17,17,15},
    ['e']={0,0,14,17,31,16,14},   ['f']={6,9,8,28,8,8,8},
    ['g']={0,0,15,17,17,15,1},    ['h']={16,16,30,17,17,17,17},
    ['i']={4,0,12,4,4,4,14},      ['j']={2,0,6,2,2,2,18},
    ['k']={16,16,18,20,24,20,18}, ['l']={12,4,4,4,4,4,14},
    ['m']={0,0,26,21,21,21,21},   ['n']={0,0,30,17,17,17,17},
    ['o']={0,0,14,17,17,17,14},   ['p']={0,0,30,17,17,30,16},
    ['q']={0,0,15,17,17,15,1},    ['r']={0,0,22,25,16,16,16},
    ['s']={0,0,15,16,14,1,30},    ['t']={0,8,28,8,8,9,6},
    ['u']={0,0,17,17,17,17,15},   ['v']={0,0,17,17,17,10,4},
    ['w']={0,0,17,17,21,21,10},   ['x']={0,0,17,10,4,10,17},
    ['y']={0,0,17,17,17,15,1},    ['z']={0,0,31,2,4,8,31},
    ['0']={14,17,19,21,25,17,14}, ['1']={4,12,4,4,4,4,14},
    ['2']={14,17,1,6,8,16,31},    ['3']={30,1,1,14,1,1,30},
    ['4']={2,6,10,18,31,2,2},     ['5']={31,16,30,1,1,17,14},
    ['6']={14,16,16,30,17,17,14}, ['7']={31,1,2,4,8,8,8},
    ['8']={14,17,17,14,17,17,14}, ['9']={14,17,17,15,1,1,14},
    ['.']={0,0,0,0,0,6,6},        [',']={0,0,0,0,0,6,4},
    ['?']={14,17,1,2,4,0,4},      ['-']={0,0,0,31,0,0,0},
    ['/']={1,1,2,4,8,16,16},      ['+']={0,4,4,31,4,4,0},
    ['%']={25,26,2,4,8,11,19},    ['>']={0,16,8,4,8,16,0},      ['!']={4,4,4,4,4,0,4},
    [0x96]={10,0,14,17,17,17,14}, [0xa4]={10,0,14,1,15,17,15},  [0xb6]={10,0,14,17,17,17,14},
    [0xbc]={10,0,17,17,17,17,15}, [0x9f]={12,18,18,20,18,18,20}
};

enum {
    BASE = 0x101b26, PANEL = 0x1c2b38, TEXT = 0xf1f6fa, DIM = 0xa5bacb,
    MUTE = 0x71879a, HIGHLIGHT = 0x69e5ce, ALERT = 0xffb05e
};

static void rect(int x, int y, int w, int h, unsigned color)
{
    gf_context_set_fgcolor(context, color);
    if (gf_draw_rect(context, x, y, x + w - 1, y + h - 1)) draw_error = 1;
}

static void text(int x, int y, int scale, unsigned color, const char *s)
{
    gf_context_set_fgcolor(context, color);
    for (; *s; ++s) {
        unsigned char code = (unsigned char)*s;
        if (code == 0xc3 && s[1]) code = (unsigned char)*++s;
        if (x + 5 * scale > WIDTH) {
            draw_error = 1;
            return;
        }
        for (int row = 0; row < 7; ++row) {
            unsigned mask = font[code][row];
            for (int col = 0; col < 5; ++col) {
                if (!(mask & (16 >> col))) continue;
                int start = col;
                while (col < 4 && (mask & (8 >> col))) ++col;
                if (gf_draw_rect(context, x + start * scale, y + row * scale,
                                 x + (col + 1) * scale - 1, y + (row + 1) * scale - 1))
                    draw_error = 1;
            }
        }
        x += 6 * scale;
    }
}

#ifdef E91_MENU_EN
static const char *const labels[] = {
    "Create backup", "Install plugin", "Code camera",
    "Save diagnostics", "Roll back", "Close"
};
static const char *const status_text[] = {
    "CIC version not recognised", "Check requirements", "Ready to install",
    "Plugin installed", "Plugin running", "Camera coded", "Rollback required"
};
static const char *const help[][3] = {
    {"Save and verify the original data", "on the USB drive.", "CIC settings stay unchanged."},
    {"The installer creates a backup", "before installation. Restart CIC", "and check the parking sensors."},
    {"Check PDC first. Keep the backup", "on this USB drive.", "Restart the CIC after coding."},
    {"Save the current parking log", "to the USB drive.", "CIC settings stay unchanged."},
    {"Restore the original coding", "and remove the parking plugin.", "Then restart the CIC."},
    {"Return to the BMW menu.", "", ""}
};
static const char *const success[] = {
    "Backup verified", "Plugin installed", "Camera coded",
    "Diagnostics saved", "Rollback complete"
};
static const char *const phases[] = {
    "Checking requirements", "Creating backup", "Verifying backup",
    "Preparing installation", "Installing and checking the plugin"
};
static const char title_text[] = "Rear-view camera";
static const char locked_text[] = "This action is locked.";
static const char restart_text[] = "Restart CIC and check PDC.";
static const char reinsert_text[] = "Then reinsert the USB drive.";
static const char turn_text[] = "Turn to navigate";
static const char select_text[] = "Press to select";
static const char back_text[] = "Back";
static const char confirm_text[] = "Confirm";
static const char question_text[] = "Proceed?";
static const char keep_usb_text[] = "Keep the USB drive connected.";
static const char turn_press_text[] = "Turn and press the controller.";
static const char wait_text[] = "Please wait. Keep the USB drive connected.";
static const char keep_power_text[] = "Keep the CIC powered on.";
static const char aborted_text[] = "Operation stopped";
static const char check_log_text[] = "Check RESULT.TXT on the USB drive.";
static const char fix_error_text[] = "Resolve the error before continuing.";
static const char save_folder_text[] = "See the SAVE folder on the USB drive.";
static const char log_folder_text[] = "See the LOG folder on the USB drive.";
static const char unplug_text[] = "Remove the USB drive and restart the CIC.";
static const char check_camera_text[] = "Check the camera while stationary.";
static const char check_pdc_text[] = "Check parking sensors and warning tones.";
static const char close_text[] = "Press to close";
#else
static const char *const labels[] = {
    "Sicherung erstellen", "Plugin installieren", "Kamera codieren",
    "Diagnose speichern", "Rückbau", "Schließen"
};
static const char *const status_text[] = {
    "CIC-Version nicht erkannt", "Voraussetzungen prüfen", "Bereit zur Installation",
    "Plugin installiert", "Plugin gestartet", "Kamera codiert", "Rückbau erforderlich"
};
static const char *const help[][3] = {
    {"Originaldaten auf dem USB-Stick", "speichern und prüfen.", "Das CIC bleibt unverändert."},
    {"Das CIC sichert zuerst die Daten.", "Nach der Installation neu starten", "und die Einparkhilfe prüfen."},
    {"Nur nach dem PDC-Test fortfahren.", "Die Sicherung muss auf dem Stick", "liegen. Danach neu starten."},
    {"Das aktuelle Parkprotokoll", "auf dem USB-Stick speichern.", "Das CIC bleibt unverändert."},
    {"Originalcodierung wiederherstellen", "und das Parkmenü entfernen.", "Danach das CIC neu starten."},
    {"Zum BMW-Menü zurückkehren.", "", ""}
};
static const char *const success[] = {
    "Sicherung geprüft", "Plugin installiert", "Kamera codiert",
    "Diagnose gespeichert", "Rückbau abgeschlossen"
};
static const char *const phases[] = {
    "Voraussetzungen prüfen", "Sicherung wird erstellt", "Sicherung wird geprüft",
    "Installation wird vorbereitet", "Plugin wird installiert und geprüft"
};
static const char title_text[] = "Rückfahrkamera";
static const char locked_text[] = "Diese Aktion ist gesperrt.";
static const char restart_text[] = "CIC neu starten und PDC prüfen.";
static const char reinsert_text[] = "Dann den Stick erneut einstecken.";
static const char turn_text[] = "Drehen zum Navigieren";
static const char select_text[] = "Drücken zum Auswählen";
static const char back_text[] = "Zurück";
static const char confirm_text[] = "Bestätigen";
static const char question_text[] = "Aktion ausführen?";
static const char keep_usb_text[] = "Stick eingesteckt lassen.";
static const char turn_press_text[] = "Drehen und drücken.";
static const char wait_text[] = "Bitte warten. Stick eingesteckt lassen.";
static const char keep_power_text[] = "CIC eingeschaltet lassen.";
static const char aborted_text[] = "Vorgang abgebrochen";
static const char check_log_text[] = "RESULT.TXT auf dem Stick prüfen.";
static const char fix_error_text[] = "Vor dem nächsten Schritt den Fehler klären.";
static const char save_folder_text[] = "Siehe Ordner SAVE";
static const char log_folder_text[] = "Siehe Ordner LOG auf dem Stick";
static const char unplug_text[] = "Stick abziehen und CIC neu starten.";
static const char check_camera_text[] = "Kamerabild im Stand prüfen.";
static const char check_pdc_text[] = "Einparkhilfe und Warntöne prüfen.";
static const char close_text[] = "Drücken zum Schließen";
#endif

static void choice(int y, int selected, int enabled, const char *label)
{
    rect(44, y, 560, 48, selected ? HIGHLIGHT : PANEL);
    unsigned ink = selected ? BASE : enabled ? TEXT : MUTE;
    if (selected) text(62, y + 10, 4, ink, ">");
    text(100, y + 10, 4, ink, label);
}

static void progress(const struct menu *menu)
{
    unsigned value = menu->percent;
    unsigned color = menu->page == FAILED ? ALERT : HIGHLIGHT;
    char label[8];
    snprintf(label, sizeof label, "%u%%", value);
    rect(44, 219, 1000, 34, PANEL);
    if (value) rect(44, 219, 10 * value, 34, color);
    text(1090, 218, 5, color, label);
}

static const char *install_phase(unsigned percent)
{
    if (percent < 5) return phases[0];
    if (percent < 45) return phases[1];
    if (percent < 85) return phases[2];
    if (percent < 95) return phases[3];
    return phases[4];
}

static void draw(const struct menu *menu)
{
    enum action a = menu->selected;
    int enabled = permitted(menu, a);
    rect(0, 0, WIDTH, HEIGHT, BASE);
    rect(44, 26, 6, 40, HIGHLIGHT);
    text(70, 28, 5, TEXT, title_text);
    text(660, 36, 3, DIM, "CIC 1019C / Build 91");
    rect(44, 86, 1192, 2, PANEL);
    if (menu->page == SELECT) {
        for (int i = 0; i < ACTION_COUNT; ++i)
            choice(106 + i * 54, (int)a == i, permitted(menu, i), labels[i]);
        text(660, 123, 3, HIGHLIGHT, status_text[menu->status]);
        if (enabled) {
            for (int i = 0; i < 3; i++)
                text(660, 194 + i * 39, 3, TEXT, help[a][i]);
        } else {
            text(660, 194, 3, ALERT, locked_text);
            if (a == ACTIVATE && menu->status == INSTALLED) {
                text(660, 233, 3, TEXT, restart_text);
                text(660, 272, 3, TEXT, reinsert_text);
            }
        }
        text(660, 387, 3, DIM, turn_text);
        text(660, 426, 3, DIM, select_text);
    } else if (menu->page == CONFIRM) {
        text(44, 130, 4, TEXT, labels[a]);
        choice(212, !menu->confirm, 1, back_text);
        choice(266, menu->confirm, 1, confirm_text);
        text(660, 131, 4, ALERT, question_text);
        for (int i = 0; i < 3; i++)
            text(660, 194 + i * 39, 3, TEXT, help[a][i]);
        text(660, 387, 3, DIM, keep_usb_text);
        text(660, 426, 3, DIM, turn_press_text);
    } else if (a == INSTALL) {
        int ok = menu->page == SUCCESS;
        int failed = menu->page == FAILED;
        const char *headline = labels[a];
        if (ok) headline = success[a];
        if (failed) headline = aborted_text;
        text(44, 134, 5, failed ? ALERT : TEXT, headline);
        progress(menu);
        if (menu->page == WORKING) {
            text(44, 285, 4, HIGHLIGHT, install_phase(menu->percent));
            text(44, 346, 3, DIM, wait_text);
            text(44, 387, 3, DIM, keep_power_text);
        } else {
            text(44, 285, 4, TEXT, ok ? unplug_text : check_log_text);
            text(44, 346, 3, DIM, ok ? check_pdc_text : fix_error_text);
            text(44, 413, 3, DIM, close_text);
        }
    } else if (menu->page == WORKING) {
        text(44, 154, 5, TEXT, labels[a]);
        text(44, 252, 4, HIGHLIGHT, wait_text);
        text(44, 321, 3, DIM, keep_power_text);
    } else {
        int ok = menu->page == SUCCESS;
        text(44, 154, 5, ok ? HIGHLIGHT : ALERT, ok ? success[a] : aborted_text);
        if (!ok) {
            text(44, 244, 4, TEXT, check_log_text);
            text(44, 300, 3, DIM, fix_error_text);
        } else if (a == BACKUP || a == LOGS) {
            text(44, 244, 4, TEXT, a == BACKUP ? save_folder_text : log_folder_text);
        } else {
            text(44, 244, 4, TEXT, unplug_text);
            text(44, 300, 3, DIM, a == ACTIVATE ? check_camera_text : check_pdc_text);
        }
        text(44, 413, 3, DIM, close_text);
    }
}

int screen_open(void)
{
    unsigned dev_info[32] = {0}, info[32] = {0};
    if (gf_dev_attach(&device, NULL, dev_info) ||
        gf_display_attach(&display, device, 0, info) ||
        (info[2] & 0xffff) != WIDTH || (info[2] >> 16) != HEIGHT) return 0;
    if (lmgrComponentConnect()) return 0;
    connected = 1;
    if (lmgrRegisterDisplayable(MENU_ID, WIDTH, HEIGHT, 0)) return 0;
    registered = 1;
    return 1;
}

int screen_show(const struct menu *menu)
{
    int vfb[3], id = MENU_ID;
    void *surface = NULL;
    Surface info;
    memset(&info, 0, sizeof info);
    if (lmgrGetVfb(id, vfb) || vfb[0] <= 0 ||
        gf_surface_attach_by_sid(&surface, device, vfb[0])) return 0;
    gf_surface_get_info(surface, &info);
    int ok = info.width == WIDTH && info.height == HEIGHT && info.format == 0x1420 &&
             !gf_context_create(&context) && !gf_context_set_surface(context, surface) && !gf_draw_begin(context);
    if (ok) {
        draw_error = 0;
        draw(menu);
        ok = !draw_error && !gf_draw_flush(context) && !gf_draw_finish(context);
        gf_draw_end(context);
    }
    if (context) gf_context_free(context);
    context = NULL;
    gf_surface_free(surface);
    if (!ok || lmgrUpdateVfb(id)) return 0;
    if (!visible) {
        if (lmgrShowDisplayables(&id, 1, 0)) return 0;
        visible = 1;
    }
#ifdef E91_REHEARSAL
    if (menu->selected == INSTALL && menu->page >= WORKING) {
        printf("%s %u\n", menu->page == FAILED ? "FAILED" : "PROGRESS", menu->percent);
        fflush(stdout);
    }
#endif
    return 1;
}

void screen_close(void)
{
    int hmi = HMI_ID;
    if (visible && lmgrShowDisplayables(&hmi, 1, 0)) puts("ERROR HMI display");
    if (registered) lmgrUnregisterDisplayable(MENU_ID);
    if (connected) lmgrComponentDisconnect();
    if (display) gf_display_detach(display);
    if (device) gf_dev_detach(device);
}
