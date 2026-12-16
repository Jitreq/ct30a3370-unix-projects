/*
 * Host-order RLE records: a 4-byte uint32 count followed by one byte.
 */
#include "rle.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

_Static_assert(sizeof(uint32_t) == 4, "RLE counts must be 32 bits");

size_t rle_encode(const unsigned char *input, size_t length, unsigned char *output) {
    size_t used = 0;
    size_t index = 0;

    assert(input != NULL || length == 0);
    assert(output != NULL);
    assert(length <= (size_t)RLE_CHUNK_SIZE);
    while (index < length) {
        unsigned char byte = input[index];
        size_t start = index;
        uint32_t count;

        /* Extend the run, then store its count and byte. */
        while (index < length && input[index] == byte) {
            index++;
        }
        count = (uint32_t)(index - start);
        (void)memcpy(output + used, &count, sizeof count);
        output[used + sizeof count] = byte;
        used += RLE_RUN_SIZE;
    }
    return used;
}
