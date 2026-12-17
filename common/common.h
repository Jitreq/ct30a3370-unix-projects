#ifndef COMMON_H
#define COMMON_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>

/* True when both paths resolve to the same device and inode. */
bool same_file_path(const char *first, const char *second);

/* Fill buffer up to capacity, retrying EINTR and short reads.
   Returns the number of bytes read, or -1 on error. */
ssize_t read_chunk(int fd, void *buffer, size_t capacity);

/* Write all size bytes, retrying EINTR and short writes; false on error. */
bool write_all(int fd, const void *buffer, size_t size);
bool pwrite_all(int fd, const void *buffer, size_t size, off_t offset);

#endif // COMMON_H
