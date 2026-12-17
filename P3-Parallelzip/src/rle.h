#ifndef RLE_H
#define RLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

enum {
    RLE_RUN_SIZE = (int)sizeof(uint32_t) + 1,
    RLE_CHUNK_SIZE = 64 * 1024,
    RLE_MAX_FACTOR = RLE_RUN_SIZE,
    RLE_BUFFER_SIZE = 64 * 1024,
    RLE_SEQUENTIAL_OFFSET = -1
};

/* Encode one chunk into run records; length must be <= RLE_CHUNK_SIZE. */
size_t rle_encode(const unsigned char *input, size_t length, unsigned char *output);

/* Sum the decoded byte count of an aligned chunk; false if malformed. */
bool rle_count(const unsigned char *data, size_t length, uint64_t *total);

typedef struct RleTarget {
    int fd;
    off_t offset; /* RLE_SEQUENTIAL_OFFSET writes sequentially. */
} RleTarget;

/* Expand records to target.fd; a real offset uses pwrite, sentinel uses write. */
bool rle_decode(const unsigned char *data, size_t length, RleTarget target);

/* Keeps the pending run so matching bytes across chunks and files merge. */
typedef struct RleWriter {
    int fd;
    uint32_t byte;
    uint64_t count;
    bool pending;
    bool failed;
    unsigned char buffer[RLE_BUFFER_SIZE];
    size_t used;
} RleWriter;

void rle_writer_init(RleWriter *writer, int fd);
/* Feed encoded runs in stream order; false on bad size or write error. */
bool rle_writer_push(RleWriter *writer, const unsigned char *runs, size_t length);
/* Flush the last run plus buffered records. */
bool rle_writer_finish(RleWriter *writer);

#endif // RLE_H
