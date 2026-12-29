/*
 * Project 01 - Linux System Explorer
 * Module 02: read one named field from /proc/meminfo-format text.
 *
 * Each line is "Name:<blanks><decimal value><blanks>kB". Fields are matched
 * by exact name at the start of a line, never by line number or substring.
 */

#include "meminfo.h"

#include <string.h>

/* Lines longer than 254 characters (plus newline) are treated as malformed. */
#define LINE_BUFFER_SIZE 256

#define BYTES_PER_KB 1024u

static int is_blank(char c)
{
    return c == ' ' || c == '\t';
}

static const char *skip_blanks(const char *text)
{
    while (is_blank(*text)) {
        text++;
    }
    return text;
}

/* Parse "<blanks><digits><blanks>kB<blanks>" with the newline already removed. */
static enum meminfo_status parse_kb_value(const char *text, uint64_t *bytes)
{
    const char *p = skip_blanks(text);
    uint64_t value = 0;

    if (*p < '0' || *p > '9') {
        return MEMINFO_MALFORMED;
    }

    while (*p >= '0' && *p <= '9') {
        unsigned int digit = (unsigned int)(*p - '0');

        if (value > (UINT64_MAX - digit) / 10) {
            return MEMINFO_OVERFLOW;
        }
        value = value * 10 + digit;
        p++;
    }

    if (*p != '\0' && !is_blank(*p)) {
        return MEMINFO_MALFORMED;
    }

    p = skip_blanks(p);
    if (strncmp(p, "kB", 2) != 0 || (p[2] != '\0' && !is_blank(p[2]))) {
        return MEMINFO_BAD_UNIT;
    }

    p = skip_blanks(p + 2);
    if (*p != '\0') {
        return MEMINFO_MALFORMED;
    }

    if (value > UINT64_MAX / BYTES_PER_KB) {
        return MEMINFO_OVERFLOW;
    }

    *bytes = value * BYTES_PER_KB;
    return MEMINFO_OK;
}

static void discard_rest_of_line(FILE *stream)
{
    int c;

    do {
        c = fgetc(stream);
    } while (c != EOF && c != '\n');
}

enum meminfo_status meminfo_find_bytes(FILE *stream, const char *name, uint64_t *bytes)
{
    char line[LINE_BUFFER_SIZE];
    enum meminfo_status result = MEMINFO_NOT_FOUND;
    uint64_t value = 0;
    size_t name_length;
    int found = 0;

    if (stream == NULL || name == NULL || bytes == NULL) {
        return MEMINFO_INVALID_ARGUMENT;
    }

    name_length = strlen(name);
    if (name_length == 0 || strchr(name, ':') != NULL) {
        return MEMINFO_INVALID_ARGUMENT;
    }

    while (fgets(line, sizeof line, stream) != NULL) {
        size_t length = strlen(line);
        int complete = (length > 0 && line[length - 1] == '\n') || feof(stream);
        int matches = strncmp(line, name, name_length) == 0 && line[name_length] == ':';

        if (!complete) {
            discard_rest_of_line(stream);
        }

        if (!matches) {
            continue;
        }

        if (found) {
            return MEMINFO_MALFORMED;
        }
        found = 1;

        if (!complete) {
            result = MEMINFO_MALFORMED;
            continue;
        }

        line[strcspn(line, "\n")] = '\0';
        result = parse_kb_value(line + name_length + 1, &value);
    }

    if (ferror(stream)) {
        return MEMINFO_READ_ERROR;
    }

    if (result == MEMINFO_OK) {
        *bytes = value;
    }
    return result;
}

const char *meminfo_status_text(enum meminfo_status status)
{
    switch (status) {
    case MEMINFO_OK:
        return "ok";
    case MEMINFO_NOT_FOUND:
        return "field not found";
    case MEMINFO_MALFORMED:
        return "malformed line";
    case MEMINFO_BAD_UNIT:
        return "unit is missing or not kB";
    case MEMINFO_OVERFLOW:
        return "value does not fit in 64 bits";
    case MEMINFO_READ_ERROR:
        return "read error";
    case MEMINFO_INVALID_ARGUMENT:
        return "invalid argument";
    default:
        return "unknown status";
    }
}
