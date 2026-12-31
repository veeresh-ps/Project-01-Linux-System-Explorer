#ifndef EFA_PROC_FILE_H
#define EFA_PROC_FILE_H

#include <stddef.h>

/*
 * Read a small procfs file completely into `buffer` and terminate it with
 * '\0'. `name` is opened relative to `dirfd`; pass AT_FDCWD for an absolute
 * path. *length receives the number of bytes stored (not counting the '\0').
 * *truncated is set to 1 if the file holds more than size - 1 bytes.
 *
 * Returns 0 on success, or the errno value of the failing open() or read().
 */
int proc_read_file(int dirfd, const char *name, char *buffer, size_t size,
                   size_t *length, int *truncated);

#endif
