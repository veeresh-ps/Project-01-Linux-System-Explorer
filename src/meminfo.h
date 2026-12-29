#ifndef EFA_MEMINFO_H
#define EFA_MEMINFO_H

#include <stdint.h>
#include <stdio.h>

enum meminfo_status {
    MEMINFO_OK = 0,
    MEMINFO_NOT_FOUND,        /* no line for the requested field */
    MEMINFO_MALFORMED,        /* bad number, trailing text, duplicate or overlong line */
    MEMINFO_BAD_UNIT,         /* unit missing or not "kB" */
    MEMINFO_OVERFLOW,         /* value does not fit in 64 bits when converted to bytes */
    MEMINFO_READ_ERROR,       /* the stream reported an I/O error */
    MEMINFO_INVALID_ARGUMENT  /* NULL pointer, empty name or name containing ':' */
};

/*
 * Find the field `name` in a /proc/meminfo-format stream and store its value
 * in bytes. "kB" in /proc/meminfo means 1024 bytes.
 *
 * The whole stream is read from its current position. Fields may appear in
 * any order and unknown fields are ignored. On any status other than
 * MEMINFO_OK, *bytes is left unchanged.
 */
enum meminfo_status meminfo_find_bytes(FILE *stream, const char *name, uint64_t *bytes);

/* A short, human-readable description of a status value. */
const char *meminfo_status_text(enum meminfo_status status);

#endif
