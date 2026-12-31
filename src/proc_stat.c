/*
 * Project 01 - Linux System Explorer
 * Module 03: parse the text of /proc/PID/stat.
 *
 * Splitting this line on spaces is a classic bug: the command name in
 * field 2 is chosen by whoever named the executable, and may itself contain
 * spaces and ')'. The numeric fields never contain ')', so the command name
 * ends at the LAST ')' in the text.
 */

#include "proc_stat.h"

#include <limits.h>
#include <string.h>

#define FIELD_STATE 3
#define FIELD_PPID 4
#define FIELD_NUM_THREADS 20
#define FIELD_START_TIME 22

static int is_digit(char c)
{
    return c >= '0' && c <= '9';
}

static int is_ascii_letter(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

/* A field ends at a single space, at the final newline or at the end of the text. */
static int at_field_end(const char *p)
{
    return *p == ' ' || *p == '\0' || (*p == '\n' && p[1] == '\0');
}

/* Parse a non-negative decimal number no larger than `max`, advancing *p. */
static enum proc_stat_status parse_unsigned(const char **p, unsigned long long max,
                                            unsigned long long *value)
{
    const char *s = *p;
    unsigned long long result = 0;

    if (!is_digit(*s)) {
        return PROC_STAT_MALFORMED;
    }

    while (is_digit(*s)) {
        unsigned int digit = (unsigned int)(*s - '0');

        if (result > (max - digit) / 10) {
            return PROC_STAT_OVERFLOW;
        }
        result = result * 10 + digit;
        s++;
    }

    *p = s;
    *value = result;
    return PROC_STAT_OK;
}

/* Skip a field of the form [-]digits; its value is not needed. */
static const char *skip_integer(const char *p)
{
    if (*p == '-') {
        p++;
    }
    if (!is_digit(*p)) {
        return NULL;
    }
    while (is_digit(*p)) {
        p++;
    }
    return p;
}

enum proc_stat_status proc_stat_parse(const char *text, struct proc_stat *out)
{
    struct proc_stat result;
    enum proc_stat_status status;
    unsigned long long value;
    const char *comm_start;
    const char *comm_end;
    const char *p;
    size_t comm_length;
    int field;

    if (text == NULL || out == NULL) {
        return PROC_STAT_INVALID_ARGUMENT;
    }

    memset(&result, 0, sizeof result);

    /* Field 1: the process ID. */
    p = text;
    status = parse_unsigned(&p, LONG_MAX, &value);
    if (status != PROC_STAT_OK) {
        return status;
    }
    result.pid = (long)value;

    /* Field 2: "(COMM)", ending at the last ')' in the whole text. */
    if (p[0] != ' ' || p[1] != '(') {
        return PROC_STAT_MALFORMED;
    }
    comm_start = p + 2;
    comm_end = strrchr(comm_start, ')');
    if (comm_end == NULL) {
        return PROC_STAT_MALFORMED;
    }
    comm_length = (size_t)(comm_end - comm_start);
    if (comm_length >= sizeof result.comm) {
        return PROC_STAT_COMM_TOO_LONG;
    }
    memcpy(result.comm, comm_start, comm_length);
    result.comm[comm_length] = '\0';

    /* Fields 3 onwards, each preceded by exactly one space. */
    p = comm_end + 1;
    for (field = FIELD_STATE; *p != '\0' && !(*p == '\n' && p[1] == '\0'); field++) {
        if (*p != ' ') {
            return PROC_STAT_MALFORMED;
        }
        p++;

        switch (field) {
        case FIELD_STATE:
            if (!is_ascii_letter(*p)) {
                return PROC_STAT_MALFORMED;
            }
            result.state = *p++;
            break;
        case FIELD_PPID:
        case FIELD_NUM_THREADS:
            status = parse_unsigned(&p, LONG_MAX, &value);
            if (status != PROC_STAT_OK) {
                return status;
            }
            if (field == FIELD_PPID) {
                result.ppid = (long)value;
            } else {
                result.num_threads = (long)value;
            }
            break;
        case FIELD_START_TIME:
            status = parse_unsigned(&p, ULLONG_MAX, &result.start_time);
            if (status != PROC_STAT_OK) {
                return status;
            }
            break;
        default:
            p = skip_integer(p);
            if (p == NULL) {
                return PROC_STAT_MALFORMED;
            }
            break;
        }

        if (!at_field_end(p)) {
            return PROC_STAT_MALFORMED;
        }
    }

    /* `field` is now the number of the first field that was not present. */
    if (field <= FIELD_START_TIME) {
        return PROC_STAT_TOO_FEW_FIELDS;
    }

    *out = result;
    return PROC_STAT_OK;
}

const char *proc_stat_status_text(enum proc_stat_status status)
{
    switch (status) {
    case PROC_STAT_OK:
        return "ok";
    case PROC_STAT_MALFORMED:
        return "malformed text";
    case PROC_STAT_TOO_FEW_FIELDS:
        return "fewer than 22 fields";
    case PROC_STAT_COMM_TOO_LONG:
        return "command name too long";
    case PROC_STAT_OVERFLOW:
        return "number too large";
    case PROC_STAT_INVALID_ARGUMENT:
        return "invalid argument";
    default:
        return "unknown status";
    }
}
