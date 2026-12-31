/* One installation record per CIC. Only a verified original block can be
 * restored. Full flash images and their receipts stay on the USB drive. */
#define RECORD ROOT "mnt/hbdebug/e91prk-06.orig"
#define READY ROOT "dev/shmem/e91prk.ready"
#define EXBOX CODING "ExBox"
#define HMI_BLOCK CODING "HMI"
#define READY_TEXT "1019C-car 0.6 stock\n"

struct original {
    uint32_t version, owner, flash_crc;
    char folder[8];
    unsigned char hmi[120], exbox[120];
    uint32_t checksum;
};

static uint32_t seal(const struct original *r)
{
    return crc32(0, (const Bytef *)r, offsetof(struct original, checksum));
}

static int read_record(struct original *r)
{
    struct stat s;
    if (lstat(RECORD, &s) || !S_ISREG(s.st_mode) || s.st_size != sizeof *r) return 0;
    int fd = open(RECORD, O_RDONLY);
    if (fd < 0) return 0;
    int ok = transfer(fd, r, sizeof *r, 0);
    close(fd);
    return ok && r->version == 6 && r->owner == files[0].crc &&
           r->checksum == seal(r) && r->folder[0] == 'B' &&
           strspn(r->folder+1, "0123456789") == 4 && r->folder[5] == '\0';
}

static int missing(const char *path)
{
    struct stat s;
    return lstat(path, &s) && errno == ENOENT;
}

static int supported(const unsigned char *b)
{
    /* Stock PDC, four sensors per end, no Top View or pre-existing camera. */
    return (b[0] & 0x2c) == 0x04 && b[6] == 255 &&
           !(b[22] & 0x10) && (b[24] & 0x78) == 0x28;
}

static void camera_values(const unsigned char *stock, unsigned char *active)
{
    memcpy(active, stock, 120);
    active[6] = 11;        /* FBAS 1 */
    active[22] |= 0x10;    /* rear-view camera */
    active[24] &= 0x7f;    /* upright PDC */
    active[0] |= 0x20;     /* L6 parking menu */
}

/* Compare every byte, including unrelated equipment options. The only partial
 * states we can repair consist entirely of known old and new values. */
static int compatible(const unsigned char *now, const unsigned char *old,
                      const unsigned char *active)
{
    for (unsigned i = 0; i < 120; ++i)
        if (now[i] != old[i] && now[i] != active[i]) return 0;
    return 1;
}

static int verify_backup(const struct original *r)
{
    char path[PATHBUF], msg[240];
    int len = receipt_text(msg, sizeof msg, r->flash_crc, crc32(0, r->hmi, 120),
                           crc32(0, r->exbox, 120));
    if (len <= 0 || len >= (int)sizeof msg) return 0;
    snprintf(path, sizeof path, "%s/SAVE/%s/OK.TXT", usb, r->folder);
    if (!same(path, (const unsigned char *)msg, len)) return 0;
    snprintf(path, sizeof path, "%s/SAVE/%s/HMI.BIN", usb, r->folder);
    if (!same(path, r->hmi, 120)) return 0;
    snprintf(path, sizeof path, "%s/SAVE/%s/EXBOX.BIN", usb, r->folder);
    if (!same(path, r->exbox, 120)) return 0;
    snprintf(path, sizeof path, "%s/SAVE/%s/FS0.IMG", usb, r->folder);
    struct stat st;
    if (lstat(path, &st) || !S_ISREG(st.st_mode) || st.st_size != IMAGE_SIZE) return 0;
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0;
    uint32_t crc = 0;
    int ok = 1;
    for (unsigned pos = 0; ok && pos < IMAGE_SIZE;) {
        unsigned n = IMAGE_SIZE-pos < BLOCK ? IMAGE_SIZE-pos : BLOCK;
        ok = transfer(fd, chunk, n, 0);
        if (ok) crc = crc32(crc, chunk, n);
        pos += n;
    }
    close(fd);
    return ok && crc == r->flash_crc;
}

/* The coding service does not advance its position on writes. Each write
 * is one byte and is followed by invalidation and a full block comparison. */
static int read_live(int fd, unsigned char *data)
{
#ifndef E91_REHEARSAL
    unsigned char request[5] = {0};
    if (devctl(fd, (int)0xc0050504u, request, sizeof request, NULL) != EOK) return 0;
#endif
    return lseek(fd, 0, SEEK_SET) == 0 && read(fd, data, 120) == 120;
}

static int change_values(int fd, unsigned char *current, const unsigned char *target,
                         int restore)
{
    const unsigned positions[] = {6, 22, 24, 0};
    unsigned char readback[120];
    for (unsigned i = 0; i < 4; ++i) {
        unsigned off = positions[restore ? 3 - i : i];
        if (current[off] == target[off]) continue;
        if (!read_live(fd, readback) || memcmp(current, readback, 120)) return 0;
#ifdef E91_REHEARSAL
        char point[] = "coding0";
        char undo[] = "restore0";
        point[6] += i;
        undo[7] += i;
        if (fault(restore ? undo : point)) return 0;
#endif
        if (lseek(fd, off, SEEK_SET) != (off_t)off || write(fd, target+off, 1) != 1)
            return 0;
        current[off] = target[off];
        if (!read_live(fd, readback) || memcmp(current, readback, 120)) return 0;
    }
    return !memcmp(current, target, 120) && (restore || !fault("coding-readback"));
}

static int change_coding(const struct original *r, int restore)
{
    unsigned char active[120], current[120], hmi[120];
    camera_values(r->exbox, active);
    if (!supported(r->exbox) || !read_coding(HMI_BLOCK, hmi) || memcmp(hmi, r->hmi, 120))
        return report("HMI coding changed or unknown. Check original settings.");
    int fd = open(EXBOX, O_RDWR);
    if (fd < 0) return report("Cannot open ExBox");
    int ok = read_live(fd, current) && compatible(current, r->exbox, active);
    if (!ok) {
        close(fd);
        return report("Unknown ExBox changes. Preserving plugin and coding.");
    }
    const unsigned char *target = restore ? r->exbox : active;
    if (!memcmp(current, target, 120)) {
        close(fd);
        puts(restore ? "ORIGINAL CODING OK" : "ALREADY ACTIVE");
        return 1;
    }
    if (!restore && (memcmp(current, r->exbox, 120) ||
        !same(READY, (const unsigned char *)READY_TEXT, sizeof READY_TEXT-1) ||
        !verify_backup(r))) {
        close(fd);
        return report("Activation needs stock coding, a running plugin and its verified backup.");
    }
    if (restore) {
        if (!missing(READY)) unlink(READY);
    } else if (unlink(READY)) {
        close(fd);
        return report("Cannot consume the current plugin status");
    }
    ok = change_values(fd, current, target, restore);
    if (!ok && !restore) {
        int reverted = read_live(fd, current) && compatible(current, r->exbox, active) &&
                       change_values(fd, current, r->exbox, 1);
        puts(reverted ? "ACTIVATION ABORTED. Original coding restored." :
                        "CRITICAL: Check coding. Plugin kept for recovery.");
    }
    close(fd);
    if (!ok) return report("Coding verification failed. Use matching rollback.");
    puts(restore ? "ORIGINAL CODING RESTORED" : "CAMERA ACTIVE. Restart required.");
    return 1;
}

static int install_new(struct menu *menu)
{
    struct original r;
    memset(&r, 0, sizeof r);
    if (!missing(RECORD)) return report("Existing installation record. Use matching removal first.");
    if (!enabled()) return 0;
    if (!read_coding(EXBOX, r.exbox) || !supported(r.exbox))
        return report("Expected stock 4+4 PDC, no Top View or existing camera.");
    if (!read_coding(HMI_BLOCK, r.hmi)) return report("Cannot read HMI coding");
#ifdef E91_MENU
    menu_progress(menu, 5);
#endif
    if (!snapshot(&r.flash_crc, r.folder, menu)) return 0;
#ifdef E91_MENU
    menu_progress(menu, 90);
#endif
    r.version = 6;
    r.owner = files[0].crc;
    r.checksum = seal(&r);
    unsigned char check_hmi[120], check_exbox[120];
    if (read_only() != 1 || inspect() != ABSENT || !firmware() ||
        !read_coding(EXBOX, check_exbox) || memcmp(r.exbox, check_exbox, 120) ||
        !read_coding(HMI_BLOCK, check_hmi) || memcmp(r.hmi, check_hmi, 120))
        return report("Precondition changed during backup");
    if (!create_checked(RECORD, &r, sizeof r, 0600))
        return report("Cannot store original coding for recovery.");
#ifdef E91_MENU
    menu_progress(menu, 95);
#endif
    if (!flash_window(1)) {
        if (inspect() == ABSENT && read_only() == 1) unlink(RECORD);
        return 0;
    }
    return 1;
}

static int remove_current(enum state status)
{
    struct original r;
    if (status == ABSENT && missing(RECORD)) {
        puts("ALREADY ABSENT");
        return 1;
    }
    if (!read_record(&r)) return report("Missing or damaged original coding record. Retaining plugin.");
    if (!change_coding(&r, 1)) return 0;
    if (status != ABSENT && !flash_window(0)) return 0;
    if (unlink(RECORD)) return report("Plugin absent. Original record could not be removed.");
    clear_own_record();
    if (!missing(READY)) unlink(READY);
    puts("ROLLBACK OK. Restart required.");
    return 1;
}
