/* USB maintenance utility for one 1019C image. The raw flash is opened read-only.
 * The only changes on EFS are new PRK files and removal of this exact set.
 * Do not substitute any of the paths with user-supplied pathnames. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <zlib.h>
#include "menu.h"
#ifndef E91_REHEARSAL
#include <process.h>
#include <devctl.h>
#define ROOT "/"
#define fault(x) 0
#else
#define ROOT ""
static int fault(const char *s)
{
    const char *f = getenv("E91_FAULT");
    return f && !strcmp(s, f);
}
#endif

#define EFS ROOT "mnt/EFS_RO"
#define PARENT EFS "/Hmi/data/ro/Plugins"
#define TARGET PARENT "/PRK"
#define WORKFILE TARGET "/E91.NEW"
#define DEVICE ROOT "dev/fs0"
#define DIAG ROOT "dev/shmem/e91prk.log"
#define STRIKES ROOT "mnt/hbdebug/e91prk-06.strikes"
#define CODING ROOT "dev/eeprom/Coding/Cod_Master/"
#define LOCK ROOT "dev/shmem/e91prk.lock"
#define BLOCK 32768
#define PATHBUF 256

struct asset {
    const char *name;
    const unsigned char *data;
    unsigned length;
    uint32_t crc;
};
#include "payload.h"
#if defined(E91_REHEARSAL) && defined(E91_HMI_FIXTURE)
/* In QEMU only the immutable HmiMain file is the stand-in for the device. */
#undef HMI_START
#undef IMAGE_SIZE
#define HMI_START 0u
#define IMAGE_SIZE HMI_SIZE
#endif
#define COUNT ((int)(sizeof files / sizeof files[0]))

static unsigned char chunk[BLOCK], check[BLOCK];
static const char *usb;

static int report(const char *msg)
{
    printf("STOP %s\n", msg);
    fflush(stdout);
    return 0;
}

static int directory(const char *path)
{
    struct stat s;
    return !lstat(path, &s) && S_ISDIR(s.st_mode);
}

static int newfolder(char *out, const char *base, const char *prefix)
{
    for (unsigned n = 1; n <= 9999; n++) {
        if (snprintf(out, PATHBUF, "%s/%s%04u", base, prefix, n) >= PATHBUF) return 0;
        if (mkdir(out, 0700) == 0) return 1;
        if (errno != EEXIST) return 0;
    }
    return 0;
}

static int space(const char *path, uint64_t need)
{
    struct statvfs f;
    if (statvfs(path, &f)) return 0;
    return (uint64_t)f.f_bavail * (f.f_frsize ? f.f_frsize : f.f_bsize) >= need;
}

static int transfer(int fd, void *p, unsigned n, int writing)
{
    unsigned char *ptr = p;
    while (n) {
        ssize_t r = writing ? write(fd, ptr, n) : read(fd, ptr, n);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) return 0;
        ptr += r;
        n -= r;
    }
    return 1;
}

static int same(const char *path, const unsigned char *data, unsigned size)
{
    struct stat st;
    if (lstat(path, &st) || !S_ISREG(st.st_mode) || st.st_size != (off_t)size) return 0;
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0;
    int ok = 1;
    for (unsigned pos = 0; pos < size && ok;) {
        unsigned n = size-pos < BLOCK ? size-pos : BLOCK;
        ok = transfer(fd, check, n, 0) && !memcmp(data+pos, check, n);
        pos += n;
    }
    close(fd);
    return ok;
}

static int create_checked(const char *path, const void *data, unsigned size, mode_t mode)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, mode);
    if (fd < 0) return 0;
    int ok = transfer(fd, (void *)data, size, 1) && fsync(fd) == 0;
    if (close(fd)) ok = 0;
    return ok && same(path, data, size);
}

static int collect(void)
{
    char folder[PATHBUF], dest[PATHBUF];
    int fd = open(DIAG, O_RDONLY);
    if (fd < 0) return report("No current RAM log. Check plugin loading after a normal restart.");
    int ok = newfolder(folder, usb, "LOG") &&
             snprintf(dest, sizeof dest, "%s/PARK.TXT", folder) < PATHBUF;
    int out = ok ? open(dest, O_WRONLY | O_CREAT | O_EXCL, 0600) : -1;
    ok = out >= 0;
    unsigned total = 0;
    while (ok) {
        ssize_t n = read(fd, chunk, sizeof chunk);
        if (!n) break;
        if (n < 0 || total + n > 160*1024) { ok = 0; break; }
        ok = transfer(out, chunk, n, 1);
        total += n;
    }
    close(fd);
    if (out >= 0) {
        if (fsync(out)) ok = 0;
        if (close(out)) ok = 0;
    }
    if (!ok || !total) return report("Cannot export RAM log");
    printf("LOG %s\n", dest);
    return 1;
}

/* Read the complete HMI extent of the owner's uncompressed flash image.
 * CRC32 detects accidental changes. It is not package authentication. */
static int firmware(void)
{
    int fd = open(DEVICE, O_RDONLY);
    if (fd < 0) return 0;
    int ok = lseek(fd, HMI_START, SEEK_SET) == HMI_START;
    uint32_t crc = 0;
    for (unsigned pos = 0; ok && pos < HMI_SIZE;) {
        unsigned n = HMI_SIZE-pos < BLOCK ? HMI_SIZE-pos : BLOCK;
        ok = transfer(fd, chunk, n, 0);
        if (ok) crc = crc32(crc, chunk, n);
        pos += n;
    }
    close(fd);
    return ok && crc == HMI_CRC;
}

static int read_coding(const char *file, unsigned char *block)
{
    int fd = open(file, O_RDONLY);
    if (fd < 0) return 0;
    int ok = read(fd, block, 120) == 120;
    close(fd);
    return ok;
}

static int enabled(void)
{
    struct stat s;
    unsigned char hmi[120];
    if (!lstat(STRIKES, &s) || errno != ENOENT)
        return report("Existing crash record, preserving it. Inspect before install");
    if (!read_coding(CODING "HMI", hmi) || !(hmi[19] & 0x38))
        return report("REMOTE_HMI disabled or unreadable. No coding changes");
    return 1;
}

static void clear_own_record(void)
{
    const unsigned char *x = (const unsigned char *)"xx";
    for (unsigned n = 0; n <= 2; ++n)
        if (same(STRIKES, x, n)) {
            if (unlink(STRIKES)) report("Could not remove own crash record");
            return;
        }
    if (access(STRIKES, F_OK) == 0) puts("Unrecognised crash file left alone");
}

static int save_coding(const char *folder, uint32_t *sums)
{
    unsigned char block[120];
    char path[PATHBUF];
    if (snprintf(path, sizeof path, "%s/HMI.BIN", folder) >= PATHBUF ||
        !read_coding(CODING "HMI", block) || !create_checked(path, block, 120, 0600))
        return report("Cannot save HMI coding");
    sums[0] = crc32(0, block, sizeof block);
    printf("REMOTE_HMI=%u\n", (unsigned)((block[19] >> 3) & 7));
    if (snprintf(path, sizeof path, "%s/EXBOX.BIN", folder) >= PATHBUF ||
        !read_coding(CODING "ExBox", block) || !create_checked(path, block, 120, 0600))
        return report("Cannot save ExBox coding");
    sums[1] = crc32(0, block, sizeof block);
    printf("ExBox raw byte0=%02x byte6=%02x byte22=%02x byte24=%02x\n",
           block[0], block[6], block[22], block[24]);
    return 1;
}

static int receipt_text(char *msg, size_t size, uint32_t crc, uint32_t hmi, uint32_t exbox)
{
    return snprintf(msg, size, "1019C Build 91\nFS0.IMG bytes=%u crc32=%08lx\n"
                    "HMI.BIN crc32=%08lx\nEXBOX.BIN crc32=%08lx\n"
                    "Full read-back OK. Private. No raw USB restore.\n",
                    IMAGE_SIZE, (unsigned long)crc, (unsigned long)hmi, (unsigned long)exbox);
}

/* Each completed eighth of the flash accounts for five percentage points.
 * Both passes use the actual image size, including the smaller emulator fixture. */
static void backup_progress(struct menu *menu, unsigned base, unsigned bytes)
{
#ifdef E91_MENU
    if (menu) menu_progress(menu, base + 5u * ((uint64_t)bytes * 8 / IMAGE_SIZE));
#else
    (void)menu;
    (void)base;
    (void)bytes;
#endif
}

static int snapshot(uint32_t *flash_crc, char *backup_name, struct menu *menu)
{
    char base[PATHBUF], folder[PATHBUF], part[PATHBUF], image[PATHBUF], receipt[PATHBUF];
    if (fault("no-space") || !space(usb, IMAGE_SIZE + 4194304u))
        return report("USB free space too low or unknown");
    if (snprintf(base, sizeof base, "%s/SAVE", usb) >= PATHBUF ||
        (mkdir(base, 0700) && !directory(base)) || !newfolder(folder, base, "B") ||
        snprintf(part, sizeof part, "%s/FS0.PRT", folder) >= PATHBUF ||
        snprintf(image, sizeof image, "%s/FS0.IMG", folder) >= PATHBUF ||
        snprintf(receipt, sizeof receipt, "%s/OK.TXT", folder) >= PATHBUF)
        return report("Cannot create new backup directory");
    printf("BACKUP %s - wait for verification\n", folder);
    fflush(stdout);
    int src = open(DEVICE, O_RDONLY);
    int dest = open(part, O_WRONLY | O_CREAT | O_EXCL, 0600);
    int ok = src >= 0 && dest >= 0;
    uint32_t crc = 0;
    for (unsigned pos = 0; ok && pos < IMAGE_SIZE;) {
        unsigned n = IMAGE_SIZE-pos < BLOCK ? IMAGE_SIZE-pos : BLOCK;
        ok = transfer(src, chunk, n, 0) && !fault("backup-write") && transfer(dest, chunk, n, 1);
        if (ok) crc = crc32(crc, chunk, n);
        pos += n;
        if (ok) backup_progress(menu, 5, pos);
    }
    if (ok) ok = !read(src, check, 1) && fsync(dest) == 0;
    if (src >= 0) close(src);
    if (dest >= 0 && close(dest)) ok = 0;
    if (!ok) return report("Flash copy failed or size differs, no installation");

    src = open(DEVICE, O_RDONLY);
    dest = open(part, O_RDONLY);
    ok = src >= 0 && dest >= 0;
    uint32_t reread = 0;
    for (unsigned pos = 0; ok && pos < IMAGE_SIZE;) {
        unsigned n = IMAGE_SIZE-pos < BLOCK ? IMAGE_SIZE-pos : BLOCK;
        ok = transfer(src, chunk, n, 0) && transfer(dest, check, n, 0) &&
             !fault("readback") && !memcmp(chunk, check, n);
        if (ok) reread = crc32(reread, check, n);
        pos += n;
        if (ok) backup_progress(menu, 45, pos);
    }
    if (ok) ok = !read(dest, check, 1) && !read(src, check, 1) && crc == reread;
    if (src >= 0) close(src);
    if (dest >= 0) close(dest);
    if (!ok || rename(part, image)) return report("Backup failed verification or flash changed");
    uint32_t sums[2];
    if (!save_coding(folder, sums)) return 0;
    char msg[240];
    int len = receipt_text(msg, sizeof msg, crc, sums[0], sums[1]);
    if (len <= 0 || len >= (int)sizeof msg || !create_checked(receipt, msg, len, 0600))
        return report("Missing backup receipt");
#ifndef E91_REHEARSAL
    sync();
#endif
    if (flash_crc) *flash_crc = crc;
    if (backup_name) memcpy(backup_name, strrchr(folder, '/')+1, 6);
    printf("VERIFIED %s crc32=%08lx\n", image, (unsigned long)crc);
    fflush(stdout);
    return 1;
}

/* Only a byte-identical set with our release marker is ours. An interrupted
 * copy can have a subset plus one unpublished temporary file. */
enum state { ABSENT, OWN, PARTIAL, FOREIGN };

static void path_for(char *path, int index)
{
    snprintf(path, PATHBUF, "%s/%s", TARGET, files[index].name);
}

static enum state inspect(void)
{
    struct stat s;
    if (lstat(TARGET, &s)) return errno == ENOENT ? ABSENT : FOREIGN;
    if (!S_ISDIR(s.st_mode)) return FOREIGN;
    DIR *d = opendir(TARGET);
    if (!d) return FOREIGN;
    int owner = 0, count = 0, extra = 0, bad = 0;
    for (;;) {
        errno = 0;
        struct dirent *ent = readdir(d);
        if (!ent) { if (errno) bad = 1; break; }
        const char *name = ent->d_name;
        if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
        if (!strcmp(name, "E91.NEW")) {
            extra = 1;
            if (lstat(WORKFILE, &s) || !S_ISREG(s.st_mode)) bad = 1;
            continue;
        }
        int i = 0;
        while (i < COUNT && strcmp(name, files[i].name)) i++;
        if (i == COUNT) { bad = 1; break; }
        char path[PATHBUF];
        path_for(path, i);
        if (!same(path, files[i].data, files[i].length)) { bad = 1; break; }
        if (!i) owner = 1;
        count++;
    }
    closedir(d);
    if (!owner || bad || (extra && count == COUNT)) return FOREIGN;
    return count == COUNT ? OWN : PARTIAL;
}

static int read_only(void)
{
#ifdef E91_REHEARSAL
    return access("RW", F_OK) == -1;
#else
    struct statvfs f;
    if (statvfs(EFS, &f)) return -1;
    return !!(f.f_flag & ST_RDONLY);
#endif
}

static int change_mount(int ro)
{
#ifdef E91_REHEARSAL
    static int tried;
    if (ro) {
        if (fault("remount-once") && !tried++) return 0;
        return !unlink("RW") || errno == ENOENT;
    }
    if (fault("mount")) return 0;
    int file = open("RW", O_CREAT | O_EXCL | O_WRONLY, 0600);
    return file >= 0 && !close(file);
#else
    sync();
    int ok = spawnl(P_WAIT, "/bin/mount", "mount", ro ? "-ur" : "-uw",
                    EFS, (char *)0) == 0;
    return ok && read_only() == ro;
#endif
}

/* The loader sees the manifest last during installation, first on removal. */
static int remove_set(void)
{
    if (unlink(WORKFILE) && errno != ENOENT) return 0;
    for (int i = COUNT - 1; i >= 0; --i) {
        char path[PATHBUF];
        path_for(path, i);
        if (unlink(path) && errno != ENOENT) return 0;
    }
    return rmdir(TARGET) == 0;
}

static int install_set(void)
{
    if (mkdir(TARGET, 0755)) return 0;
    int ok = 1;
    int made = 0;
    for (int i = 0; i < COUNT && ok; ++i) {
        char target[PATHBUF];
        path_for(target, i);
#ifdef E91_REHEARSAL
        char stage[] = "write0";
        stage[5] += i;
        if (fault(stage)) { ok = 0; break; }
#endif
        ok = create_checked(WORKFILE, files[i].data, files[i].length, i == 1 ? 0555 : 0444)
             && !rename(WORKFILE, target);
        if (ok) made++;
    }
    if (ok && !fault("verify") && inspect() == OWN) return 1;
    /* Undo only entries published by this invocation, in reverse order. */
    unlink(WORKFILE);
    while (made) {
        char path[PATHBUF];
        path_for(path, --made);
        if (!same(path, files[made].data, files[made].length) || unlink(path)) break;
    }
    if (rmdir(TARGET)) report("Rollback incomplete, inspect PRK");
    return 0;
}

static int flash_window(int add)
{
    /* Never leave a successful mount open on an ordinary exit or interruption.
     * The launcher stages the executable in RAM before invoking it. */
    signal(SIGHUP, SIG_IGN);
    signal(SIGINT, SIG_IGN);
    signal(SIGTERM, SIG_IGN);
    signal(SIGPIPE, SIG_IGN);
    umask(022);
    int ok = change_mount(0);
    if (ok) {
        enum state current = inspect();
        if (add) ok = current == ABSENT && install_set();
        else ok = (current == OWN || current == PARTIAL) && remove_set();
    }
    for (int n = 0; n < 3 && read_only() != 1; n++) change_mount(1);
    if (read_only() != 1) return report("CRITICAL EFS read-only not confirmed");
    if (!ok || inspect() != (add ? OWN : ABSENT))
        return report("EFS operation failed, check PRK before next start");
    puts(add ? "INSTALLED 1019C-car. Coding untouched." : "REMOVED PRK. Original coding verified.");
    return 1;
}

#include "transaction.inc"

#ifdef E91_MENU

static enum status menu_status(void)
{
    if (!firmware()) return UNSUPPORTED;
    if (!directory(PARENT) || read_only() != 1) return BLOCKED;
    enum state status = inspect();
    unsigned char current[120], active[120], hmi[120];
    if (status == FOREIGN || !read_coding(EXBOX, current)) return BLOCKED;
    if (status == ABSENT && missing(RECORD))
        return enabled() && supported(current) ? STOCK : BLOCKED;
    struct original r;
    if (!read_record(&r) || !read_coding(HMI_BLOCK, hmi) || memcmp(hmi, r.hmi, 120))
        return BLOCKED;
    camera_values(r.exbox, active);
    if (!compatible(current, r.exbox, active)) return BLOCKED;
    if (status != OWN) return RECOVERY;
    if (!memcmp(current, active, 120)) return ACTIVE;
    if (memcmp(current, r.exbox, 120)) return RECOVERY;
    return same(READY, (const unsigned char *)READY_TEXT, sizeof READY_TEXT-1)
        ? READY_TO_CODE : INSTALLED;
}
#endif

static int run(const char *action, struct menu *menu)
{
    if (!strcmp(action, "logs")) return collect();
    int install = !strcmp(action, "install");
    int remove = !strcmp(action, "remove");
    int activate = !strcmp(action, "activate");
    if (!install && !remove && !activate && strcmp(action, "backup"))
        return report("Invalid operation");
    for (int i = 0; i < COUNT; i++)
        if (crc32(0, files[i].data, files[i].length) != files[i].crc)
            return report("Corrupt payload");
    if (!firmware()) return report("Unexpected or inaccessible 1019C HMI");
    if (!install && !remove && !activate) return snapshot(NULL, NULL, NULL);
    if (!directory(PARENT) || read_only() != 1) return report("Expected read-only plugin volume");
    enum state status = inspect();
    if (status == FOREIGN) return report("Unknown or modified PRK, preserving all files");
    if (remove) return remove_current(status);
    if (activate) {
        struct original r;
        if (status != OWN || !read_record(&r)) return report("Matching installation required.");
        return change_coding(&r, 0);
    }
    if (status == OWN) { puts("ALREADY INSTALLED"); return 1; }
    if (status != ABSENT) return report("Incomplete PRK. Use matching removal first.");
    uint64_t need = 262144;
    for (int i = 0; i < COUNT; i++) need += files[i].length;
    if (fault("no-flash-space") || !space(EFS, need))
        return report("Insufficient or unknown EFS free space");
    return install_new(menu);
}

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    usb = argv[1];
#ifdef E91_REHEARSAL
    if (strcmp(usb, "usb")) return 2;
#else
    if (strncmp(usb, "/fs/usb", 7) || strlen(usb) > 40 || usb[7] < '0' || usb[7] > '9' ||
        strspn(usb+7, "0123456789.") != strlen(usb+7)) return 2;
#endif
    if (!directory(usb)) return 2;
    int lock = open(LOCK, O_CREAT | O_EXCL | O_WRONLY, 0600);
    if (lock < 0) { report("Busy or stale lock. Do not retry until next normal start."); return 3; }
    close(lock);
#ifdef E91_MENU
    int ok;
    if (!strcmp(argv[2], "menu")) ok = menu_run(usb, menu_status(), run);
    else {
#ifdef E91_REHEARSAL
        ok = run(argv[2], NULL);
#else
        ok = report("Use the USB menu");
#endif
    }
#else
    int ok = run(argv[2], NULL);
#endif
    unlink(LOCK);
    return ok ? 0 : 1;
}
