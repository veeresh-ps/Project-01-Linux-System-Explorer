#ifndef EFA_RUNTIME_INFO_H
#define EFA_RUNTIME_INFO_H

#include <stdint.h>
#include <stdio.h>

/* /proc/uptime: both values in hundredths of a second (centiseconds). */
struct uptime_reading {
    uint64_t uptime_cs; /* time since boot, including time spent in suspend */
    uint64_t idle_cs;   /* idle time summed over all CPUs */
};

/* /proc/loadavg: load averages in hundredths, so 1.25 is stored as 125. */
struct loadavg_reading {
    uint64_t load_hundredths[3]; /* 1, 5 and 15 minutes */
    uint64_t runnable;           /* scheduling entities runnable now */
    uint64_t total;              /* scheduling entities that exist now */
};

/*
 * Parse the text of /proc/uptime: "SECONDS.CC SECONDS.CC", with an optional
 * final newline. Returns 0 on success, or -1 if the text is malformed or a
 * value does not fit; *out is then unchanged.
 */
int parse_uptime(const char *text, struct uptime_reading *out);

/*
 * Parse the text of /proc/loadavg: "L.LL L.LL L.LL RUNNABLE/TOTAL LASTPID",
 * with an optional final newline. Returns 0 or -1, as parse_uptime() does.
 */
int parse_loadavg(const char *text, struct loadavg_reading *out);

/*
 * Read and parse /proc/uptime. Returns 0 on success. On failure returns -1
 * and sets *error to the errno value, or to 0 if the text was malformed.
 */
int read_uptime(struct uptime_reading *out, int *error);

/* Print uptime, idle time and load averages. Returns 0, or -1 if a source failed. */
int report_runtime(FILE *out);

#endif
