#ifndef EFA_MEMORY_INFO_H
#define EFA_MEMORY_INFO_H

#include <stdint.h>
#include <stdio.h>

/*
 * Convert a struct sysinfo memory field, which counts units of mem_unit bytes,
 * to bytes. A mem_unit of 0 means the count is already in bytes (kernels
 * before Linux 2.3.23). Returns 0, or -1 if bytes is NULL or the result does
 * not fit in 64 bits, in which case *bytes is unchanged.
 */
int sysinfo_to_bytes(unsigned long count, unsigned int mem_unit, uint64_t *bytes);

/*
 * Print total, free and available memory, and total and free swap, in bytes
 * and MiB. Returns 0 on success, or -1 if a source failed with an error.
 * A field that this kernel does not report is printed as unavailable and is
 * not treated as an error.
 */
int report_memory(FILE *out);

#endif
