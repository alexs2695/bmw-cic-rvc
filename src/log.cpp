#include "log.h"

#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

namespace {

#ifdef E91_CAR_1019C
// A session log in RAM keeps high-rate telemetry off the disk and flash.
const char LOG_FILE[] = "/dev/shmem/e91prk.log";
#else
const char LOG_FILE[] = "/mnt/hbdebug/parkmenu/plugin.log";
#endif
const unsigned HELD_LOG_SIZE = 2048;

pthread_mutex_t log_lock = PTHREAD_MUTEX_INITIALIZER;
char held_log[HELD_LOG_SIZE];
unsigned held_length;

}

namespace parkmenu {

long now_ms()
{
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000L + now.tv_nsec / 1000000;
}

// While the hard disk cannot be written, lines are held in memory and written
// before the next line that can be; what does not fit is lost.
void log_line(const char *text)
{
    char line[200];
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    int length = snprintf(line, sizeof line, "%lu.%03lu %s\n", (unsigned long)now.tv_sec,
                          (unsigned long)(now.tv_nsec / 1000000), text);

    if (length >= (int)sizeof line) {
        length = sizeof line - 1;
    }

    pthread_mutex_lock(&log_lock);
#ifdef E91_CAR_1019C
    struct stat size;
    if (stat(LOG_FILE, &size) == 0 && size.st_size >= 128 * 1024) {
        // Keep a single bounded session. No vehicle identifiers or audio.
        int fresh = open(LOG_FILE, O_WRONLY | O_TRUNC);
        if (fresh >= 0) close(fresh);
        else { pthread_mutex_unlock(&log_lock); return; }
    }
    int fd = open(LOG_FILE, O_WRONLY | O_APPEND | O_CREAT, 0600);
#else
    mkdir(LOG_DIR, 0755);
    int fd = open(LOG_FILE, O_WRONLY | O_APPEND | O_CREAT, 0644);
#endif
    bool written = false;

    if (fd >= 0) {
        if (held_length && write(fd, held_log, held_length) == (int)held_length) {
            held_length = 0;
        }

        written = held_length == 0 && write(fd, line, length) == length;
        close(fd);
    }

    if (!written && held_length + length <= HELD_LOG_SIZE) {
        memcpy(held_log + held_length, line, length);
        held_length += length;
    }

    pthread_mutex_unlock(&log_lock);
}

void log_thread(const char *what)
{
    char text[80];
    snprintf(text, sizeof text, "%s, thread %d", what, (int)pthread_self());
    log_line(text);
}

}
