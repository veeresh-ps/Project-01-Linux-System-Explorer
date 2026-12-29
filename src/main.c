/*
 * Project 01 - Linux System Explorer
 *
 * Module 01: obtain the running kernel's identity using uname(2).
 * Module 02: report logical CPU counts, page size and memory statistics.
 * Build: make
 * Run:   ./build/system-info
 */

#include <stdio.h>
#include <sys/utsname.h>

#include "cpu_info.h"
#include "memory_info.h"

int main(void)
{
    struct utsname system_info;
    int status = 0;

    if (uname(&system_info) == -1) {
        perror("uname");
        return 1;
    }

    printf("Kernel system name: %s\n", system_info.sysname);
    printf("UTS node name: %s\n", system_info.nodename);
    printf("Kernel release: %s\n", system_info.release);
    printf("Kernel version: %s\n", system_info.version);
    printf("Machine architecture: %s\n", system_info.machine);

    printf("\n");
    if (report_cpu(stdout) != 0) {
        status = 1;
    }

    printf("\n");
    if (report_memory(stdout) != 0) {
        status = 1;
    }

    return status;
}
