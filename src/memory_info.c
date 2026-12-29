/*
 * Project 01 - Linux System Explorer
 * Module 02: memory statistics.
 *
 * Total, free and swap values come from sysinfo(2), which exposes them as
 * typed fields. MemAvailable has no sysinfo() field, so it is read from
 * /proc/meminfo by name.
 */

#include "memory_info.h"

#include "meminfo.h"

#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <string.h>
#include <sys/sysinfo.h>

#define MEMINFO_PATH "/proc/meminfo"

static void print_bytes(FILE *out, const char *label, uint64_t bytes)
{
    fprintf(out, "%s: %" PRIu64 " bytes (%.1f MiB)\n",
            label, bytes, (double)bytes / (1024.0 * 1024.0));
}

/* struct sysinfo memory fields are counts of mem_unit bytes, not bytes. */
int sysinfo_to_bytes(unsigned long count, unsigned int mem_unit, uint64_t *bytes)
{
    /* Kernels before Linux 2.3.23 had no mem_unit and reported bytes. */
    uint64_t unit = (mem_unit == 0) ? 1 : mem_unit;

    if (bytes == NULL) {
        return -1;
    }

    if ((uint64_t)count > UINT64_MAX / unit) {
        return -1;
    }

    *bytes = (uint64_t)count * unit;
    return 0;
}

static int print_sysinfo_field(FILE *out, const char *label, unsigned long count,
                               unsigned int mem_unit)
{
    uint64_t bytes;

    if (sysinfo_to_bytes(count, mem_unit, &bytes) != 0) {
        fprintf(out, "%s: unavailable (sysinfo value does not fit in 64 bits)\n", label);
        return -1;
    }

    print_bytes(out, label, bytes);
    return 0;
}

static int print_available(FILE *out)
{
    FILE *stream = fopen(MEMINFO_PATH, "r");
    enum meminfo_status status;
    uint64_t bytes = 0;

    if (stream == NULL) {
        fprintf(out, "Memory available: unavailable (%s: %s)\n", MEMINFO_PATH, strerror(errno));
        return -1;
    }

    status = meminfo_find_bytes(stream, "MemAvailable", &bytes);
    fclose(stream);

    switch (status) {
    case MEMINFO_OK:
        print_bytes(out, "Memory available", bytes);
        return 0;
    case MEMINFO_NOT_FOUND:
        fprintf(out, "Memory available: unavailable (MemAvailable is not reported by this kernel)\n");
        return 0;
    default:
        fprintf(out, "Memory available: unavailable (%s MemAvailable: %s)\n",
                MEMINFO_PATH, meminfo_status_text(status));
        return -1;
    }
}

int report_memory(FILE *out)
{
    struct sysinfo info;
    int sysinfo_errno = 0;
    int status = 0;

    if (sysinfo(&info) == -1) {
        sysinfo_errno = errno;
        status = -1;
    }

    if (sysinfo_errno != 0) {
        fprintf(out, "Memory total: unavailable (sysinfo: %s)\n", strerror(sysinfo_errno));
        fprintf(out, "Memory free: unavailable (sysinfo: %s)\n", strerror(sysinfo_errno));
    } else {
        status |= print_sysinfo_field(out, "Memory total", info.totalram, info.mem_unit);
        status |= print_sysinfo_field(out, "Memory free", info.freeram, info.mem_unit);
    }

    status |= print_available(out);

    if (sysinfo_errno != 0) {
        fprintf(out, "Swap total: unavailable (sysinfo: %s)\n", strerror(sysinfo_errno));
        fprintf(out, "Swap free: unavailable (sysinfo: %s)\n", strerror(sysinfo_errno));
    } else {
        status |= print_sysinfo_field(out, "Swap total", info.totalswap, info.mem_unit);
        status |= print_sysinfo_field(out, "Swap free", info.freeswap, info.mem_unit);
    }

    return (status != 0) ? -1 : 0;
}
