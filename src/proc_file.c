/*
 * Project 01 - Linux System Explorer
 * Module 03: read a small procfs file with bounded memory.
 *
 * procfs files have no fixed size (stat(2) reports 0 bytes), so the only way
 * to know where one ends is to read() until it returns 0.
 */

#include "proc_file.h"

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

static ssize_t read_retrying(int fd, char *buffer, size_t size)
{
    ssize_t count;

    do {
        count = read(fd, buffer, size);
    } while (count == -1 && errno == EINTR);

    return count;
}

int proc_read_file(int dirfd, const char *name, char *buffer, size_t size,
                   size_t *length, int *truncated)
{
    size_t used = 0;
    int error = 0;
    int fd;

    if (name == NULL || buffer == NULL || size == 0 || length == NULL || truncated == NULL) {
        return EINVAL;
    }

    *length = 0;
    *truncated = 0;
    buffer[0] = '\0';

    fd = openat(dirfd, name, O_RDONLY | O_CLOEXEC);
    if (fd == -1) {
        return errno;
    }

    while (used < size - 1) {
        ssize_t count = read_retrying(fd, buffer + used, size - 1 - used);

        if (count == -1) {
            error = errno;
            break;
        }
        if (count == 0) {
            break;
        }
        used += (size_t)count;
    }

    /* The buffer is full: one more byte means the file was larger. */
    if (error == 0 && used == size - 1) {
        char extra;
        ssize_t count = read_retrying(fd, &extra, 1);

        if (count == -1) {
            error = errno;
        } else if (count > 0) {
            *truncated = 1;
        }
    }

    close(fd);

    if (error != 0) {
        buffer[0] = '\0';
        return error;
    }

    buffer[used] = '\0';
    *length = used;
    return 0;
}
