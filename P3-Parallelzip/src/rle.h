#ifndef RLE_H
#define RLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

enum {
    RLE_RUN_SIZE = (int)sizeof(uint32_t) + 1,
    RLE_CHUNK_SIZE = 64 * 1024,
    RLE_MAX_FACTOR = RLE_RUN_SIZE
};

/* Encode one chunk into run records; length must be <= RLE_CHUNK_SIZE. */
size_t rle_encode(const unsigned char *input, size_t length, unsigned char *output);

#endif // RLE_H
