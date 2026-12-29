/*
 * Project 01 - Linux System Explorer
 * Module 02: logical CPU counts and page size from sysconf(3).
 */

#include "cpu_info.h"

#include <errno.h>
#include <string.h>
#include <unistd.h>

enum query_result {
    QUERY_OK,
    QUERY_UNAVAILABLE,
    QUERY_ERROR
};

/*
 * sysconf() returns -1 both for an error and for a value that is indeterminate
 * or unsupported. Only errno tells them apart, so it must be cleared first.
 */
static enum query_result query_sysconf(int name, long *value, int *error)
{
    long result;

    errno = 0;
    result = sysconf(name);
    if (result == -1) {
        *error = errno;
        return (errno == 0) ? QUERY_UNAVAILABLE : QUERY_ERROR;
    }

    *value = result;
    return QUERY_OK;
}

static int print_query(FILE *out, const char *label, int name, const char *unit)
{
    long value = 0;
    int error = 0;

    switch (query_sysconf(name, &value, &error)) {
    case QUERY_OK:
        fprintf(out, "%s: %ld%s\n", label, value, unit);
        return 0;
    case QUERY_UNAVAILABLE:
        fprintf(out, "%s: unavailable (not determined on this system)\n", label);
        return 0;
    case QUERY_ERROR:
    default:
        fprintf(out, "%s: unavailable (sysconf: %s)\n", label, strerror(error));
        return -1;
    }
}

int report_cpu(FILE *out)
{
    int status = 0;

    if (print_query(out, "Logical CPUs configured", _SC_NPROCESSORS_CONF, "") != 0) {
        status = -1;
    }
    if (print_query(out, "Logical CPUs online", _SC_NPROCESSORS_ONLN, "") != 0) {
        status = -1;
    }
    if (print_query(out, "Page size", _SC_PAGESIZE, " bytes") != 0) {
        status = -1;
    }

    return status;
}
