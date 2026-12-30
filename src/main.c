/*
 * Project 01 - Linux System Explorer
 *
 * First experiment: obtain the running kernel's identity using uname(2).
 * Build: make
 * Run:   ./build/system-info
 */

#include <stdio.h>
#include <sys/utsname.h>

int main(void)
{
    struct utsname system_info;

    if (uname(&system_info) == -1) {
        perror("uname");
        return 1;
    }

    printf("Kernel system name: %s\n", system_info.sysname);
    printf("UTS node name: %s\n", system_info.nodename);
    printf("Kernel release: %s\n", system_info.release);
    printf("Kernel version: %s\n", system_info.version);
    printf("Machine architecture: %s\n", system_info.machine);

    return 0;
}
