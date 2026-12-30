#ifndef EFA_CPU_INFO_H
#define EFA_CPU_INFO_H

#include <stdio.h>

/*
 * Print the logical CPU counts and the page size reported by sysconf().
 * Returns 0 on success, or -1 if any query failed with an error.
 * A value the system cannot determine is reported as unavailable, not as an error.
 */
int report_cpu(FILE *out);

#endif
