/*
 * Project 01 - Linux System Explorer
 *
 * Module 01: obtain the running kernel's identity using uname(2).
 * Module 02: report logical CPU counts, page size and memory statistics.
 * Module 03: report system runtime and inspect a process through /proc.
 * Build: make
 * Run:   ./build/system-info            full report, ending with this process
 *        ./build/system-info --pid PID  inspect one process
 */

#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/utsname.h>
#include <unistd.h>

#include "cpu_info.h"
#include "memory_info.h"
#include "process_info.h"
#include "runtime_info.h"

static void print_usage(FILE *out)
{
    fprintf(out, "usage: system-info [--pid PID]\n");
}

int main(int argc, char *argv[])
{
    struct utsname system_info;
    int status = 0;

    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        print_usage(stdout);
        return 0;
    }

    if (argc == 3 && strcmp(argv[1], "--pid") == 0) {
        pid_t pid;

        if (parse_pid_argument(argv[2], &pid) != 0) {
            fprintf(stderr, "system-info: invalid PID '%s': expected a decimal number from 1 to %d\n",
                    argv[2], INT_MAX);
            return 2;
        }
        return (report_process(stdout, pid) == 0) ? 0 : 1;
    }

    if (argc != 1) {
        print_usage(stderr);
        return 2;
    }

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

    printf("\n");
    if (report_runtime(stdout) != 0) {
        status = 1;
    }

    /* getpid() is a system call that always succeeds. */
    printf("\n");
    if (report_process(stdout, getpid()) != 0) {
        status = 1;
    }

    return status;
}
