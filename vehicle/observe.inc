// Compiled inside plugin.cpp only for 1019C-car. All reads and callbacks run
// in the HMI executor. No MOST injection, display requests or coding writes.
unsigned long watch[5][hmimain::DELEGATE_TARGET_WORDS];
unsigned long range_time, steer_time;

void report_state(void *, void *)
{
    char line[100];
    snprintf(line, sizeof line, "pdc=%d 3B0=%d 304=%d (-1=invalid)",
             vehicle_value(hmimain::PDC_STATUS), vehicle_value(hmimain::REVERSE_GEAR),
             vehicle_value(hmimain::GEARBOX));
    log_line(line);
}

bool due(unsigned long &last)
{
    unsigned long now = (unsigned long)now_ms();
    if (last && now - last < 200) return false;
    last = now;
    return true;
}

void report_range(void *, void *)
{
    char *p = vehicle + hmimain::PDC_DISTANCE.offset;
    if (!has_value(p)) { log_line("range invalid"); return; }
    if (!due(range_time)) return;
    const unsigned char *v = (unsigned char *)(p + hmimain::DISTANCES);
    char line[100];
    snprintf(line, sizeof line, "rear=%u,%u,%u,%u front=%u,%u,%u,%u raw",
             v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]);
    log_line(line);
}

void report_angle(void *, void *)
{
    // Do not infer units, sign, centre or freshness from the lab encoding.
    if (!due(steer_time)) return;
    char *p = vehicle + hmimain::STEERING.offset;
    if (!has_value(p)) { log_line("steer invalid"); return; }
    const char *v = p + hmimain::VALUE;
    unsigned short a;
    short b, d;
    int c;
    memcpy(&a, v, 2);
    memcpy(&b, v+2, 2);
    memcpy(&c, v+4, 4);
    memcpy(&d, v+8, 2);
    char line[100];
    snprintf(line, sizeof line, "steerRaw=%u,%d,%d,%d uncalibrated", (unsigned)a, b, c, d);
    log_line(line);
}

bool observe()
{
    const hmimain::Member fields[] = {hmimain::PDC_STATUS, hmimain::PDC_DISTANCE,
        hmimain::REVERSE_GEAR, hmimain::GEARBOX};
    for (unsigned i = 0; i < 4; ++i)
        if (!is_member(vehicle, fields[i])) return false;
    for (unsigned i = 0; i < 4; ++i)
        if (!add_listener(fields[i], watch[i], i == 1 ? &report_range : &report_state))
            return false;
    report_state(0, 0);
    report_range(0, 0);
    if (!is_member(vehicle, hmimain::STEERING) ||
        !add_listener(hmimain::STEERING, watch[4], &report_angle))
        log_line("steer unavailable");
    else
        log_line("steer raw listener ready, no trajectory output");
    return true;
}

// A per-boot readiness signal is consumed by the USB tool before coding.
// Only publish it after the stock PDC observer and the camera interfaces match.
bool pdc_stock_ready()
{
    void *server = ((Getter)hmimain::VARIANT_SERVER)();
    if (!server || !((Feature)hmimain::FEATURE)(server, hmimain::MACRO_PDC) ||
        ((Feature)hmimain::FEATURE)(server, hmimain::MACRO_L6_PARKMENU)) return false;
    char *park = ((Service)hmimain::PARKING_SERVICE)(hmimain::PARKING_INSTANCE);
    char *cam = ((Service)hmimain::CAMERA_SERVICE)(hmimain::CAMERA_INSTANCE);
    if (!park || !cam || !is_member(cam, hmimain::CAMERA_STATUS) ||
        !is_member(park, hmimain::REQUEST) || !is_member(park, hmimain::FUNCTIONS_AVAILABLE) ||
        !is_member(park, hmimain::ACTIVATION_MODE) || !is_member(park, hmimain::DISTANCE_FRONT) ||
        !is_member(park, hmimain::DISTANCE_REAR) || !is_member(park, hmimain::FUNCTION_STATUS))
        return false;
    const char ready[] = PLUGIN_VERSION " stock\n";
    int fd = open("/dev/shmem/e91prk.ready", O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0) return false;
    bool ok = write(fd, ready, sizeof ready-1) == (int)sizeof ready-1;
    if (close(fd)) ok = false;
    if (!ok) unlink("/dev/shmem/e91prk.ready");
    return ok;
}
