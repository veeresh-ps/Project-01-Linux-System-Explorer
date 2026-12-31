/*
 * Project 01 - Linux System Explorer
 * Module 03: system runtime from /proc/uptime and /proc/loadavg.
 *
 * The kernel prints these values as whole numbers with exactly two decimal
 * places ("%lu.%02lu" in fs/proc/uptime.c and fs/proc/loadavg.c). Parsing
 * them as integer hundredths keeps every digit exact and avoids depending on
 * floating point or on the locale's decimal separator.
 */

#include "runtime_info.h"

#include "proc_file.h"

#include <fcntl.h>
#include <inttypes.h>
#include <string.h>

#define UPTIME_PATH "/proc/uptime"
#define LOADAVG_PATH "/proc/loadavg"
#define SMALL_FILE_SIZE 128

static int is_digit(char c)
{
    return c >= '0' && c <= '9';
}

static int parse_whole(const char **p, uint64_t *value)
{
    const char *s = *p;
    uint64_t result = 0;

    if (!is_digit(*s)) {
        return -1;
    }
    while (is_digit(*s)) {
        unsigned int digit = (unsigned int)(*s - '0');

        if (result > (UINT64_MAX - digit) / 10) {
            return -1;
        }
        result = result * 10 + digit;
        s++;
    }

    *p = s;
    *value = result;
    return 0;
}

/* Parse "DIGITS.DD" into hundredths, advancing *p. */
static int parse_hundredths(const char **p, uint64_t *value)
{
    const char *s = *p;
    uint64_t whole;
    uint64_t fraction;

    if (parse_whole(&s, &whole) != 0 || *s != '.' || !is_digit(s[1]) || !is_digit(s[2])) {
        return -1;
    }
    fraction = (uint64_t)(s[1] - '0') * 10 + (uint64_t)(s[2] - '0');
    s += 3;

    if (whole > (UINT64_MAX - fraction) / 100) {
        return -1;
    }

    *p = s;
    *value = whole * 100 + fraction;
    return 0;
}

static int at_text_end(const char *p)
{
    return *p == '\0' || (*p == '\n' && p[1] == '\0');
}

int parse_uptime(const char *text, struct uptime_reading *out)
{
    struct uptime_reading result;
    const char *p = text;

    if (text == NULL || out == NULL) {
        return -1;
    }

    if (parse_hundredths(&p, &result.uptime_cs) != 0 || *p++ != ' '
        || parse_hundredths(&p, &result.idle_cs) != 0 || !at_text_end(p)) {
        return -1;
    }

    *out = result;
    return 0;
}

int parse_loadavg(const char *text, struct loadavg_reading *out)
{
    struct loadavg_reading result;
    const char *p = text;
    uint64_t last_pid;
    int i;

    if (text == NULL || out == NULL) {
        return -1;
    }

    for (i = 0; i < 3; i++) {
        if (parse_hundredths(&p, &result.load_hundredths[i]) != 0 || *p++ != ' ') {
            return -1;
        }
    }

    if (parse_whole(&p, &result.runnable) != 0 || *p++ != '/'
        || parse_whole(&p, &result.total) != 0 || *p++ != ' '
        || parse_whole(&p, &last_pid) != 0 || !at_text_end(p)) {
        return -1;
    }

    *out = result;
    return 0;
}

int read_uptime(struct uptime_reading *out, int *error)
{
    char text[SMALL_FILE_SIZE];
    size_t length;
    int truncated;
    int result;

    result = proc_read_file(AT_FDCWD, UPTIME_PATH, text, sizeof text, &length, &truncated);
    if (result != 0) {
        *error = result;
        return -1;
    }
    if (truncated || parse_uptime(text, out) != 0) {
        *error = 0;
        return -1;
    }
    return 0;
}

static void print_hundredths(FILE *out, uint64_t value)
{
    fprintf(out, "%" PRIu64 ".%02" PRIu64, value / 100, value % 100);
}

static void print_failure(FILE *out, const char *label, const char *path, int error)
{
    fprintf(out, "%s: unavailable (%s: %s)\n", label, path,
            error != 0 ? strerror(error) : "unexpected format");
}

static int report_uptime(FILE *out)
{
    struct uptime_reading reading;
    int error;

    if (read_uptime(&reading, &error) != 0) {
        print_failure(out, "Uptime", UPTIME_PATH, error);
        print_failure(out, "Idle time", UPTIME_PATH, error);
        return -1;
    }

    fputs("Uptime: ", out);
    print_hundredths(out, reading.uptime_cs);
    fputs(" seconds\n", out);

    fputs("Idle time: ", out);
    print_hundredths(out, reading.idle_cs);
    fputs(" seconds (summed over all CPUs)\n", out);
    return 0;
}

static int report_loadavg(FILE *out)
{
    struct loadavg_reading reading;
    char text[SMALL_FILE_SIZE];
    size_t length;
    int truncated;
    int error;
    int i;

    error = proc_read_file(AT_FDCWD, LOADAVG_PATH, text, sizeof text, &length, &truncated);
    if (error == 0 && (truncated || parse_loadavg(text, &reading) != 0)) {
        error = -1;
    }
    if (error != 0) {
        print_failure(out, "Load average (1, 5, 15 min)", LOADAVG_PATH, error > 0 ? error : 0);
        print_failure(out, "Scheduling entities (runnable/total)", LOADAVG_PATH, error > 0 ? error : 0);
        return -1;
    }

    fputs("Load average (1, 5, 15 min):", out);
    for (i = 0; i < 3; i++) {
        fputc(' ', out);
        print_hundredths(out, reading.load_hundredths[i]);
    }
    fputc('\n', out);
    fprintf(out, "Scheduling entities (runnable/total): %" PRIu64 "/%" PRIu64 "\n",
            reading.runnable, reading.total);
    return 0;
}

int report_runtime(FILE *out)
{
    int status = 0;

    status |= report_uptime(out);
    status |= report_loadavg(out);
    return (status != 0) ? -1 : 0;
}
