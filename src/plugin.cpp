// Shows the car's own PDC in the parking menu of later cars, which HmiMain has but an E60 never opens.
//
// The menu lives on CPxyCANDevicesParkingFunctions, which later cars' gateways fill from the bus and an
// E60's does not. The plugin listens to the PDC in CPxyVehicle and fills those functions the way their
// own message handlers do: the value, the valid flag, the listeners. HmiMain does the rest.
#include "framework.h"
#if defined(E91_QEMU_1019C) && defined(E91_CAR_1019C)
#error Select one E91 target
#endif
#if defined(E91_QEMU_1019C) || defined(E91_CAR_1019C)
#include "hmimain_1019c.h"
#else
#include "hmimain.h"
#endif
#ifdef E91_QEMU_1019C
#include "trajectory.h"
#include "lab_frame.h"
#endif
#include "log.h"

#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#ifdef E91_QEMU_1019C
#define PLUGIN_VERSION "0.4-e91-1019c-gf"
#elif defined(E91_CAR_1019C)
#define PLUGIN_VERSION "1019C-car 0.6"
#else
#define PLUGIN_VERSION "0.3"
#endif

using parkmenu::log_line;
using parkmenu::log_thread;
using parkmenu::now_ms;

namespace {

const unsigned THREAD_STACK = 65536;
const long LOOK_MS = 1000;

// One letter for each time HmiMain ended soon after something risky; two switch the plugin off.
#ifdef E91_CAR_1019C
const char STRIKES_FILE[] = "/mnt/hbdebug/e91prk-06.strikes";
#else
const char STRIKES_FILE[] = "/mnt/hbdebug/parkmenu/strikes";
#endif
const int STRIKES_MAX = 2;
const long START_RISK_MS = 20000;
const long MENU_RISK_MS = 10000;

const int PDC_ON = 1;
const int ALL_BUTTONS = 0x1F;
const int NORMAL_OPERATION = 0xA0;
const int PDC_ONLY = 3;
const int PDC_AND_CAMERA = 5;
const int IN_REVERSE = 2;
const int NO_VALUE = -1;
const int MODE_BITS = 0x07;
const int LEAVE = 0;
const unsigned char MIDDLE = 0x80;
const unsigned char NO_SENSOR = 0xFF;
const unsigned SENSORS = 4;

typedef void *(*Getter)();
typedef char *(*Service)(unsigned instance);
typedef int (*Feature)(void *server, int feature);
typedef void (*NewTarget)(void *self);
typedef void (*Callback)(void *self, void *property);
typedef int (*AddListener)(void *property, void *target, Callback callback, int zero);
typedef int (*Valid)(void *property);
typedef void (*SetValid)(void *property, int valid);
typedef void (*Notify)(void *listeners, void *property);
typedef void (*Job)(void *object, int, void *runnable);
typedef int (*ExecutorAdd)(void *executor, void *object, Job job, int zero, void *runnable);
typedef void (*RunnableMethod)(void *self);

struct CameraStatus {
    int display;
    int boot_open;
    int overlay;
    unsigned char brightness;
    unsigned char contrast;
    int program;
    int video_output;
};

const CameraStatus CAMERA_ON = {1, 0, 0, MIDDLE, MIDDLE, 0, 1};
const CameraStatus CAMERA_OFF = {2, 0, 0, MIDDLE, MIDDLE, 0, 2};

bmw::PluginApp *app;
void *executor;
RunnableMethod job_methods[12];
unsigned long job_runnable[16];
unsigned long request_runnable[16];

pthread_t worker;
bool worker_started;
volatile bool ending;
volatile bool job_queued;
volatile bool looked;
volatile long risk_until;

// On HmiMain's thread only.
unsigned long status_target[hmimain::DELEGATE_TARGET_WORDS];
unsigned long distance_target[hmimain::DELEGATE_TARGET_WORDS];
unsigned long gear_target[hmimain::DELEGATE_TARGET_WORDS];
unsigned long gearbox_target[hmimain::DELEGATE_TARGET_WORDS];
unsigned long stand_in[hmimain::SERVICE_WORDS];
unsigned long stand_in_methods[hmimain::SERVICE_METHODS];
char *vehicle;
char *functions;
char *camera;
bool shown;
bool camera_shown;
bool reverse;
bool left;
int logged_gear;
int logged_gearbox;
bool request_queued;
int request;
bool shown_before;

int strikes()
{
    struct stat found;
    return stat(STRIKES_FILE, &found) == 0 ? (int)found.st_size : 0;
}

void risk_begins(long ms)
{
    if (!risk_until) {
        int fd = open(STRIKES_FILE, O_WRONLY | O_CREAT | O_APPEND, 0644);

        if (fd >= 0) {
            write(fd, "x", 1);
            fsync(fd);
            close(fd);
        }
    }

    risk_until = now_ms() + ms;
}

// Emptied, not deleted: the next letter then needs no new directory entry before a crash.
void risk_over()
{
    int fd = open(STRIKES_FILE, O_WRONLY | O_TRUNC);

    if (fd >= 0) {
        close(fd);
    }

    risk_until = 0;
}

bool is_member(char *service, const hmimain::Member &member)
{
    return *(unsigned long *)(service + member.offset) == member.vtable;
}

bool has_value(char *property)
{
    return ((Valid)hmimain::PROPERTY_VALID)(property) != 0;
}

void fill(char *service, const hmimain::Member &member, const void *value, unsigned size)
{
    char *property = service + member.offset;
    ((SetValid)hmimain::SET_VALID)(property, 0);
    memcpy(property + hmimain::VALUE, value, size);
    ((SetValid)hmimain::SET_VALID)(property, 1);
    ((Notify)hmimain::NOTIFY)(property + hmimain::LISTENERS, property);
    ((Notify)hmimain::NOTIFY)(property + hmimain::MORE_LISTENERS, property);
}

void fill_distances()
{
    char *property = vehicle + hmimain::PDC_DISTANCE.offset;

    if (!has_value(property)) {
        return;
    }

    // The car sends the four rear sensors first. The menu has six fields a side: the outer two stay empty.
    unsigned char rear[SENSORS + 2];
    unsigned char front[SENSORS + 2];
    memset(rear, NO_SENSOR, sizeof rear);
    memset(front, NO_SENSOR, sizeof front);
    memcpy(rear + 1, property + hmimain::DISTANCES, SENSORS);
    memcpy(front + 1, property + hmimain::DISTANCES + SENSORS, SENSORS);
    fill(functions, hmimain::DISTANCE_REAR, rear, sizeof rear);
    fill(functions, hmimain::DISTANCE_FRONT, front, sizeof front);
}

int vehicle_value(const hmimain::Member &member)
{
    char *property = vehicle + member.offset;
    return has_value(property) ? *(int *)(property + hmimain::VALUE) : NO_VALUE;
}

bool in_reverse()
{
    int gear = vehicle_value(hmimain::REVERSE_GEAR);
    int gearbox = vehicle_value(hmimain::GEARBOX);

    if (gear != logged_gear || gearbox != logged_gearbox) {
        char text[60];
        snprintf(text, sizeof text, "gear: 3B0 %d, 304 %d", gear, gearbox);
        log_line(text);
        logged_gear = gear;
        logged_gearbox = gearbox;
    }

    return gear == IN_REVERSE || gearbox == IN_REVERSE;
}

#ifdef E91_QEMU_1019C
unsigned long steering_target[hmimain::DELEGATE_TARGET_WORDS];
bool lines_lab;
uint32_t camera_since;
typedef char MatchingSamples[SAMPLES == trajectory::STEPS + 1 ? 1 : -1];

void publish_lab(const char *file, const void *data, unsigned length)
{
    int fd = open(file, O_WRONLY | O_CREAT, 0600);
    if (fd < 0 || write(fd, data, length) != (int)length)
        log_line("lab output failed");
    if (fd >= 0) close(fd);
}

void on_steering(void *, void *)
{
    // Only the lab sender sets this tag. Real-car units and sign are unverified.
    char *p = vehicle + hmimain::STEERING.offset;
    if (!has_value(p) || *(unsigned short *)(p + 124) != 0x9191) return;
    const int angle = *(short *)(p + 126);
    const int sequence = *(short *)(p + 132);
    const bool valid = *(int *)(p + 128) == 1 && angle >= -trajectory::LIMIT && angle <= trajectory::LIMIT;
    track out;
    memset(&out, 0, sizeof out);
    out.sequence = out.end = sequence;
    out.time_ms = now_ms();
    out.angle = angle;
    out.valid = valid;
    for (int i = 0; valid && i < SAMPLES; ++i) {
        trajectory::Pixel l = trajectory::corner(angle, -1, i);
        trajectory::Pixel r = trajectory::corner(angle, 1, i);
        out.xy[i][0] = l.x;
        out.xy[i][1] = l.y;
        out.xy[i][2] = r.x;
        out.xy[i][3] = r.y;
    }
    publish_lab(TRACK_FILE, &out, sizeof out);
}
#endif

void show_camera(bool on)
{
    if (on == camera_shown) {
        return;
    }

    if (on) {
        risk_begins(MENU_RISK_MS);
    }

    camera_shown = on;
#ifdef E91_QEMU_1019C
    if (lines_lab) {
        if (on) camera_since = now_ms();
        publish_lab(VIDEO_FILE, on ? "1" : "0", 1);
    }
#endif
    fill(camera, hmimain::CAMERA_STATUS, on ? &CAMERA_ON : &CAMERA_OFF, sizeof(CameraStatus));
    log_line(on ? "the camera comes on" : "the camera goes off");
}

void open_menu(bool with_camera)
{
    left = false;
    const int mode[] = {with_camera ? PDC_AND_CAMERA : PDC_ONLY, 1};
    fill(functions, hmimain::ACTIVATION_MODE, mode, sizeof mode);
    show_camera(with_camera);
}

void close_menu()
{
    const int mode[] = {PDC_ONLY, 0};
    fill(functions, hmimain::ACTIVATION_MODE, mode, sizeof mode);
    show_camera(false);
}

void show(bool on)
{
    if (on == shown) {
        return;
    }

    if (!shown_before) {
        shown_before = true;
        risk_begins(MENU_RISK_MS);
    }

    shown = on;
    log_line(on ? "PDC on: the menu opens" : "PDC off: the menu closes");

    if (!on) {
        close_menu();
        return;
    }

    fill(functions, hmimain::FUNCTIONS_AVAILABLE, &ALL_BUTTONS, sizeof ALL_BUTTONS);
    fill(functions, hmimain::FUNCTION_STATUS, &NORMAL_OPERATION, sizeof NORMAL_OPERATION);
    fill_distances();
    reverse = camera && in_reverse();
    open_menu(reverse);
}

void on_status(void *, void *)
{
    char *property = vehicle + hmimain::PDC_STATUS.offset;

    if (has_value(property)) {
        show(*(int *)(property + hmimain::VALUE) == PDC_ON);
    }
}

void on_distance(void *, void *)
{
    if (shown) {
        fill_distances();
    }
}

void on_gear(void *, void *)
{
    if (!shown || in_reverse() == reverse) {
        return;
    }

    reverse = !reverse;

    // A menu the driver has left comes back for reversing only.
    if (reverse || !left) {
        open_menu(reverse);
    }
}

void request_job(void *, int, void *)
{
    request_queued = false;

    if (!shown) {
        return;
    }

    if (request == LEAVE) {
        log_line("the driver left the menu");
        left = true;
        close_menu();
        return;
    }

    log_line("the camera button");
    open_menu(request == PDC_AND_CAMERA);
}

// Called inside the button's own handler, so the menu changes only after that.
int on_request(void *, char *message)
{
    const unsigned char *data = *(unsigned char **)(message + hmimain::MESSAGE_DATA);

    if (*(unsigned short *)(message + hmimain::MESSAGE_FUNCTION) != hmimain::PARKING_REQUEST_FUNCTION || !data ||
        *(unsigned *)(message + hmimain::MESSAGE_LENGTH) < 2) {
        return 1;
    }

    request = data[0] ? data[1] & MODE_BITS : LEAVE;

    if (!request_queued) {
        request_queued = ((ExecutorAdd)hmimain::EXECUTOR_ADD)(executor, app, &request_job, 0, request_runnable) != -1;
    }

    return 1;
}

// No module of an E60 takes the menu's requests, so HmiMain drops them. This one property gets a copy of its
// service object that is active and sends to on_request; the service itself stays as it is.
bool take_requests()
{
    if (!is_member(functions, hmimain::REQUEST)) {
        return false;
    }

    char **service = (char **)(functions + hmimain::REQUEST.offset + hmimain::PROPERTY_SERVICE);

    if (*service != functions || !((unsigned long *)functions)[hmimain::SERVICE_SINK_WORD]) {
        return false;
    }

    memcpy(stand_in, functions, sizeof stand_in);
    memcpy(stand_in_methods, *(void **)functions, sizeof stand_in_methods);
    stand_in_methods[hmimain::SEND_METHOD] = (unsigned long)&on_request;
    stand_in[0] = (unsigned long)stand_in_methods;
    stand_in[hmimain::SERVICE_STATE_WORD] = hmimain::ACTIVE;
    *service = (char *)stand_in;
    return true;
}

bool add_listener(const hmimain::Member &member, unsigned long *target, Callback callback)
{
    ((NewTarget)hmimain::DELEGATE_TARGET)(target);
    return ((AddListener)hmimain::ADD_PROPERTY_LISTENER)(vehicle + member.offset, target, callback, 0) != 0;
}

bool coded()
{
    void *server = ((Getter)hmimain::VARIANT_SERVER)();
    bool menu = server && ((Feature)hmimain::FEATURE)(server, hmimain::MACRO_L6_PARKMENU);
    bool pdc = server && ((Feature)hmimain::FEATURE)(server, hmimain::MACRO_PDC);
    char text[100];
    snprintf(text, sizeof text, "coding: MACRO_L6_PARKMENU %s, MACRO_PDC %s", menu ? "on" : "off", pdc ? "on" : "off");
    log_line(text);
    return menu && pdc;
}

bool camera_coded()
{
    void *server = ((Getter)hmimain::VARIANT_SERVER)();
    bool view = ((Feature)hmimain::CODED)(server, hmimain::MACRO_REARVIEW_AKTIV);
    bool input = !((Feature)hmimain::CODED)(server, hmimain::RVC_CIC_WERT_255);
    char text[100];
    snprintf(text, sizeof text, "coding: MACRO_REARVIEW %s, RVC_CIC %s", view ? "on" : "off", input ? "an input" : "255");
    log_line(text);
    return view && input;
}

void listen_for_camera()
{
    if (!camera_coded()) {
        log_line("no camera");
        return;
    }

    char *service = ((Service)hmimain::CAMERA_SERVICE)(hmimain::CAMERA_INSTANCE);

    if (!service || !is_member(service, hmimain::CAMERA_STATUS) || !is_member(vehicle, hmimain::REVERSE_GEAR) ||
        !is_member(vehicle, hmimain::GEARBOX)) {
        log_line("the camera's service is not as expected: no camera");
        return;
    }

    if (!add_listener(hmimain::REVERSE_GEAR, gear_target, &on_gear) ||
        !add_listener(hmimain::GEARBOX, gearbox_target, &on_gear)) {
        log_line("a gear listener was refused: no camera");
        return;
    }

    camera = service;
#ifdef E91_QEMU_1019C
    lines_lab = access("/usr/bin/e91-video", X_OK) == 0;
    if (lines_lab) {
        if (is_member(vehicle, hmimain::STEERING) &&
            add_listener(hmimain::STEERING, steering_target, &on_steering))
            log_line("E91 steering listener ready");
        else
            log_line("E91 steering unavailable");
    }
#endif
    log_line(take_requests() ? "the camera comes on in reverse and with its button"
                             : "the camera comes on in reverse, its button does nothing");
}

#ifdef E91_CAR_1019C
#include "../vehicle/observe.inc"
#endif

void listen()
{
#ifdef E91_CAR_1019C
    vehicle = ((Service)hmimain::VEHICLE_SERVICE)(0);
    if (!vehicle || !observe()) {
        log_line("1019C vehicle service incomplete, parking disabled");
        return;
    }
#endif
    if (!coded()) {
#ifdef E91_CAR_1019C
        log_line("observe only, original parking display unchanged");
        if (pdc_stock_ready()) log_line("Stock PDC observer ready for activation");
#endif
        log_line("the car's own PDC page is used: off");
        return;
    }

#ifndef E91_CAR_1019C
    vehicle = ((Service)hmimain::VEHICLE_SERVICE)(0);
#endif
    functions = ((Service)hmimain::PARKING_SERVICE)(hmimain::PARKING_INSTANCE);

    if (!vehicle || !functions || !is_member(vehicle, hmimain::PDC_STATUS) ||
        !is_member(vehicle, hmimain::PDC_DISTANCE) || !is_member(functions, hmimain::FUNCTIONS_AVAILABLE) ||
        !is_member(functions, hmimain::ACTIVATION_MODE) || !is_member(functions, hmimain::DISTANCE_FRONT) ||
        !is_member(functions, hmimain::DISTANCE_REAR) || !is_member(functions, hmimain::FUNCTION_STATUS)) {
        log_line("the services are not as expected: off");
        return;
    }

    if (!add_listener(hmimain::PDC_STATUS, status_target, &on_status) ||
        !add_listener(hmimain::PDC_DISTANCE, distance_target, &on_distance)) {
        log_line("a listener was refused");
        return;
    }

    log_line("listening to the PDC");
    listen_for_camera();
    on_status(0, 0);
}

void listen_job(void *, int, void *)
{
    if (!looked && ((Getter)hmimain::SERVICE_MANAGER)()) {
        looked = true;
        listen();
    }

#ifdef E91_QEMU_1019C
    // Run in the HMI executor, like the gear and PDC callbacks.
    const uint32_t now = now_ms();
    if (lines_lab && camera_shown && now - camera_since > 1600) {
        uint32_t stamp;
        int fd = open(HEALTH_FILE, O_RDONLY);
        const bool ok = fd >= 0 && read(fd, &stamp, sizeof stamp) == sizeof stamp;
        if (fd >= 0) close(fd);
        if (!ok || (uint32_t)now_ms() - stamp > 1600) {
            log_line("E91 video timeout, PDC fallback");
            open_menu(false);
        }
    }
#endif
    job_queued = false;
}

void runnable_method(void *)
{
}

void *work(void *)
{
    risk_begins(START_RISK_MS);

    while (!ending) {
#ifdef E91_QEMU_1019C
        const bool monitor_video = true;
#else
        const bool monitor_video = false;
#endif
        if ((monitor_video || !looked) && !job_queued) {
            job_queued = true;

            if (((ExecutorAdd)hmimain::EXECUTOR_ADD)(executor, app, &listen_job, 0, job_runnable) == -1) {
                job_queued = false;
            }
        }

        timespec look = {LOOK_MS / 1000, LOOK_MS % 1000 * 1000000};
        nanosleep(&look, 0);

        if (risk_until && now_ms() > risk_until) {
            risk_over();
        }
    }

    return 0;
}

bool same_code()
{
    for (unsigned i = 0; i < sizeof hmimain::CODE / sizeof hmimain::CODE[0]; i++) {
        const hmimain::Code &code = hmimain::CODE[i];

        if (memcmp((const void *)code.address, code.bytes, sizeof code.bytes) != 0) {
            return false;
        }
    }

    return true;
}

void start()
{
#ifdef E91_QEMU_1019C
    if (access("/etc/parkmenu-e91-lab", F_OK) || access("/usr/bin/fake-mtp", F_OK) ||
        access("/usr/sbin/unit-trip", F_OK)) {
        log_line("E91 QEMU image required: off");
        return;
    }
#endif
    if (strikes() >= STRIKES_MAX) {
        log_line("HmiMain ended twice soon after the plugin did something: off until it is installed again");
        return;
    }

    if (!same_code()) {
        log_line("HmiMain signature mismatch: off");
        return;
    }

    char *unit = (char *)((Getter)hmimain::CURRENT_PROC_UNIT)();

    if (!unit || *(unsigned long *)(unit + hmimain::EXECUTOR_OFFSET) != hmimain::EXECUTOR_VTABLE) {
        log_line("no job queue on this thread: off");
        return;
    }

    for (unsigned i = 0; i < sizeof job_methods / sizeof job_methods[0]; i++) {
        job_methods[i] = &runnable_method;
    }

    job_runnable[0] = (unsigned long)job_methods;
    request_runnable[0] = (unsigned long)job_methods;
    executor = unit + hmimain::EXECUTOR_OFFSET;
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    pthread_attr_setstacksize(&attributes, THREAD_STACK);
    worker_started = pthread_create(&worker, &attributes, &work, 0) == 0;
    pthread_attr_destroy(&attributes);

    if (!worker_started) {
        log_line("no thread: off");
    }
}

}

extern "C" void *parkmenu_create(bmw::IDispatcher &dispatcher, const char *name, const bmw::Bundle &dependencies,
                                 const bmw::Bundle &parameters)
{
#ifdef E91_CAR_1019C
    unlink("/dev/shmem/e91prk.ready");
    log_thread("create " PLUGIN_VERSION);
#else
    log_thread("create " PLUGIN_VERSION " built " __DATE__ " " __TIME__);
#endif
    app = new bmw::PluginApp(dispatcher, bmw::BasicString<char>(name), dependencies, parameters);

    if (!app) {
        log_line("no memory for PluginApp");
        return 0;
    }

    start();
    return app;
}

// HmiMain only destroys a plugin when it ends itself, so the listeners stay registered.
extern "C" void parkmenu_destroy(void *plugin)
{
    log_thread("destroy");
#ifdef E91_CAR_1019C
    unlink("/dev/shmem/e91prk.ready");
#endif
    ending = true;

    if (worker_started) {
        pthread_join(worker, 0);
    }

    delete static_cast<bmw::PluginApp *>(plugin);
    app = 0;
}

// HmiMain looks this object up by name after loading the library. The first
// three words are left zero, as working third-party plugins leave them.
extern "C" {

struct PluginAppInfo {
    unsigned reserved[3];
    void *(*create)(bmw::IDispatcher &, const char *, const bmw::Bundle &, const bmw::Bundle &);
    void (*destroy)(void *);
};

typedef char plugin_app_info_is_20_bytes[sizeof(PluginAppInfo) == 20 ? 1 : -1];

PluginAppInfo pluginAppInfo = {{0, 0, 0}, &parkmenu_create, &parkmenu_destroy};
}
