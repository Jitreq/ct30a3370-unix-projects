#include "common.h"

#include <assert.h>
#include <errno.h>
#include <stddef.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

bool same_file_path(const char *first, const char *second) {
    struct stat first_info;
    struct stat second_info;

    assert(first != NULL);
    assert(second != NULL);
    if (stat(first, &first_info) != 0 || stat(second, &second_info) != 0) {
        return false;
    }
    return first_info.st_dev == second_info.st_dev && first_info.st_ino == second_info.st_ino;
}

/* Fill buffer until capacity or EOF; -1 on any read error. */
ssize_t read_chunk(int fd, void *buffer, size_t capacity) {
    unsigned char *cursor = buffer;
    size_t used = 0;

    assert(fd >= 0);
    assert(buffer != NULL);
    /* Short reads are normal; keep going until full or EOF. */
    while (used < capacity) {
        ssize_t count = read(fd, cursor + used, capacity - used);

        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count < 0) {
            return -1;
        }
        if (count == 0) {
            break;
        }
        used += (size_t)count;
    }
    return (ssize_t)used;
}

/* Shared retry loop for write_all/pwrite_all. */
static bool write_loop(int fd, const void *buffer, size_t size, off_t offset, bool positioned) {
    const unsigned char *cursor = buffer;

    assert(fd >= 0);
    assert(buffer != NULL || size == 0);
    assert(!positioned || offset >= 0);
    while (size > 0) {
        /* Retry only EINTR; a short write just advances the cursor. */
        ssize_t written = positioned ? pwrite(fd, cursor, size, offset) : write(fd, cursor, size);

        if (written < 0 && errno == EINTR) {
            continue;
        }
        if (written <= 0) {
            return false;
        }
        cursor += (size_t)written;
        size -= (size_t)written;
        offset += (off_t)written;
    }
    return true;
}

bool write_all(int fd, const void *buffer, size_t size) {
    return write_loop(fd, buffer, size, 0, false);
}

bool pwrite_all(int fd, const void *buffer, size_t size, off_t offset) {
    return write_loop(fd, buffer, size, offset, true);
}
