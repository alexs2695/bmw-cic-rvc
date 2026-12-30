// What the plugin calls inside HmiMain B1009-500-1019C Build 91 (QEMU only), which exports none of it. It first compares the
// code at each address with the bytes here and does nothing at all if one differs.
//
// HmiMain keeps its services per thread, so everything here is called on its own thread, the one that
// runs create and the queued jobs.
#ifndef PARKMENU_1019C_H
#define PARKMENU_1019C_H

namespace hmimain {

// void *(): the ProcUnit of the calling thread, its job queue at the offset.
const unsigned long CURRENT_PROC_UNIT = 0x08C5C818;
const unsigned EXECUTOR_OFFSET = 0x000003B8;
const unsigned long EXECUTOR_VTABLE = 0x08F634C0;

// int (void *executor, void *object, void (*job)(void *object, int, void *runnable), 0, void *runnable):
// -1 when refused. None of the pointers may be 0.
const unsigned long EXECUTOR_ADD = 0x08C5F918;

// void *(): the calling thread's service manager, 0 before it has one.
const unsigned long SERVICE_MANAGER = 0x08C2D560;

// CPxyVehicle *(0) and CPxyCANDevicesParkingFunctions *(3).
const unsigned long VEHICLE_SERVICE = 0x08BD3CAC;
const unsigned long PARKING_SERVICE = 0x08AA719C;
const unsigned PARKING_INSTANCE = 3;

// CPxyCameraRearView *(2).
const unsigned long CAMERA_SERVICE = 0x08AA4688;
const unsigned CAMERA_INSTANCE = 2;

// void *() and int (void *server, int feature): what the unit's coding switches on.
const unsigned long VARIANT_SERVER = 0x088534B0;
const unsigned long FEATURE = 0x0885A95C;
const int MACRO_PDC = 0x0000286A;
const int MACRO_L6_PARKMENU = 0x0000286D;

// int (void *server, int option): whether one option has one value.
const unsigned long CODED = 0x0885A8E4;
const int MACRO_REARVIEW_AKTIV = 0x000003FB;
const int RVC_CIC_WERT_255 = 0x0000039A;

// CDelegateTarget(void *self), and int (void *property, void *target, callback, 0): non-zero when registered.
const unsigned long DELEGATE_TARGET = 0x081C0AC8;
const unsigned DELEGATE_TARGET_WORDS = 5;
const unsigned long ADD_PROPERTY_LISTENER = 0x085FE138;

// int (void *property), void (void *property, int valid), void (void *listeners, void *property).
const unsigned long PROPERTY_VALID = 0x08C1CD54;
const unsigned long SET_VALID = 0x08C1CBFC;
const unsigned long NOTIFY = 0x08A6C5E4;

// A property: its place in the service object and its method table.
struct Member {
    unsigned offset;
    unsigned long vtable;
};

// CPxyVehicle, filled from the car's own PDC: CAN 0x24A and 0x1C2.
const Member PDC_STATUS = {0x12A4, 0x08F5D02C};
const Member PDC_DISTANCE = {0x1324, 0x08F5CFE8};

// CAN 0x3B0, and 0x304 of automatic gearboxes. A car may send only one of them; reverse is 2 in both.
const Member REVERSE_GEAR = {0x1074, 0x08F5D13C};
const Member GEARBOX = {0xE74, 0x08F5D24C};
// CPxyVehicle::CSteeringWheelAngle, 05.00.505 on this build.
const Member STEERING = {0x1A54, 0x08F5CC30};

// CPxyCANDevicesParkingFunctions, which nothing fills on an E60.
const Member REQUEST = {0x6C8, 0x08F43048};
const Member FUNCTIONS_AVAILABLE = {0x738, 0x08F43004};
const Member ACTIVATION_MODE = {0x7B8, 0x08F42FC0};
const Member DISTANCE_FRONT = {0x83C, 0x08F42F7C};
const Member DISTANCE_REAR = {0x8C0, 0x08F42F38};
const Member FUNCTION_STATUS = {0x944, 0x08F42EF4};

// CPxyCameraRearView, filled by the camera of later cars.
const Member CAMERA_STATUS = {0x738, 0x08F42960};

// In every property: the value and its two lists of listeners. PDC_DISTANCE has the eight distances at DISTANCES.
const unsigned VALUE = 124;
const unsigned DISTANCES = 126;
const unsigned LISTENERS = 80;
const unsigned MORE_LISTENERS = 112;

// How a property sends: it asks the service object it points to for its state, and calls its send method,
// int (void *service, char *message), only when the state is ACTIVE. Else the message is dropped.
const unsigned PROPERTY_SERVICE = 20;
const unsigned SERVICE_WORDS = 25;
const unsigned SERVICE_METHODS = 14;
const unsigned SERVICE_SINK_WORD = 13;
const unsigned SERVICE_STATE_WORD = 22;
const unsigned long ACTIVE = 2;
const unsigned SEND_METHOD = 6;

// In a message: the function's number, and the payload with its length.
const unsigned MESSAGE_FUNCTION = 6;
const unsigned MESSAGE_DATA = 16;
const unsigned MESSAGE_LENGTH = 24;

// int (void *property, int activate, int mode), what the camera button calls, and int (void *property, void *message).
const unsigned long PARKING_REQUEST = 0x08AA72F4;
const unsigned long PROPERTY_SEND = 0x08C1D340;
const unsigned PARKING_REQUEST_FUNCTION = 0xC05;

struct Code {
    unsigned long address;
    unsigned char bytes[16];
};

const Code CODE[] = {
    {CURRENT_PROC_UNIT,
     {0x86, 0x2F, 0xC6, 0x2F, 0xE6, 0x2F, 0x22, 0x4F, 0x12, 0xC7, 0x12, 0xDC, 0x0C, 0x3C, 0x12, 0xD1}},
    {EXECUTOR_ADD, {0x86, 0x2F, 0x96, 0x2F, 0xA6, 0x2F, 0xB6, 0x2F, 0xC6, 0x2F, 0xD6, 0x2F, 0xE6, 0x2F, 0x22, 0x4F}},
    {SERVICE_MANAGER,
     {0xC6, 0x2F, 0xE6, 0x2F, 0x22, 0x4F, 0x07, 0xC7, 0x06, 0xDC, 0x0C, 0x3C, 0x06, 0xD1, 0xC3, 0x64}},
    {VEHICLE_SERVICE,
     {0xC6, 0x2F, 0xE6, 0x2F, 0x22, 0x4F, 0x0D, 0xC7, 0x0C, 0xDC, 0x0C, 0x3C, 0xF3, 0x6E, 0x43, 0x65}},
    {PARKING_SERVICE,
     {0xC6, 0x2F, 0xE6, 0x2F, 0x22, 0x4F, 0x0D, 0xC7, 0x0C, 0xDC, 0x0C, 0x3C, 0x43, 0x65, 0x14, 0x94}},
    {CAMERA_SERVICE,
     {0xC6, 0x2F, 0xE6, 0x2F, 0x22, 0x4F, 0x0D, 0xC7, 0x0C, 0xDC, 0x0C, 0x3C, 0x43, 0x65, 0x14, 0x94}},
    {PARKING_REQUEST,
     {0x86, 0x2F, 0x96, 0x2F, 0xA6, 0x2F, 0xC6, 0x2F, 0xE6, 0x2F, 0xCB, 0xFF, 0x22, 0x4F, 0x22, 0xC7}},
    {PROPERTY_SEND,
     {0x86, 0x2F, 0x96, 0x2F, 0xC6, 0x2F, 0xE6, 0x2F, 0xCB, 0xFF, 0x22, 0x4F, 0x26, 0xC7, 0x26, 0xDC}},
    {CODED,
     {0xC6, 0x2F, 0xE6, 0x2F, 0x22, 0x4F, 0x06, 0xC7, 0x05, 0xDC, 0x0C, 0x3C, 0xF3, 0x6E, 0x05, 0xD1}},
    {VARIANT_SERVER,
     {0xC6, 0x2F, 0xE6, 0x2F, 0x22, 0x4F, 0x0D, 0xC7, 0x0C, 0xDC, 0x0C, 0x3C, 0x0C, 0xD1, 0x03, 0x01}},
    {FEATURE,
     {0x86, 0x2F, 0x96, 0x2F, 0xA6, 0x2F, 0xC6, 0x2F, 0xE6, 0x2F, 0x22, 0x4F, 0x19, 0xC7, 0x19, 0xDC}},
    {DELEGATE_TARGET,
     {0xE6, 0x2F, 0x22, 0x4F, 0xF3, 0x6E, 0x04, 0xD1, 0x12, 0x24, 0x04, 0xD1, 0x0B, 0x41, 0x04, 0x74}},
    {ADD_PROPERTY_LISTENER,
     {0xC6, 0x2F, 0xE6, 0x2F, 0x22, 0x4F, 0x08, 0xC7, 0x07, 0xDC, 0x0C, 0x3C, 0xF3, 0x6E, 0x53, 0x61}},
    {PROPERTY_VALID,
     {0xE6, 0x2F, 0x22, 0x4F, 0xF3, 0x6E, 0x40, 0x74, 0x49, 0x50, 0xE3, 0x6F, 0x26, 0x4F, 0x0B, 0x00}},
    {SET_VALID, {0x86, 0x2F, 0x96, 0x2F, 0xA6, 0x2F, 0xC6, 0x2F, 0xE6, 0x2F, 0x22, 0x4F, 0x45, 0xC7, 0x45, 0xDC}},
    {NOTIFY, {0x86, 0x2F, 0x96, 0x2F, 0xC6, 0x2F, 0xE6, 0x2F, 0x22, 0x4F, 0x1A, 0xC7, 0x19, 0xDC, 0x0C, 0x3C}},
};

}

#endif
