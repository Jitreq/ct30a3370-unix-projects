#include "stream.h"

#include "error.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { BLOCK_SIZE = 64 * 1024 };

/* Exact positioned read; short read or seek failure is an error. */
static bool read_at(FILE *input, void *buffer, size_t size, off_t offset) {
    assert(size > 0);
    assert(offset >= 0);

    return fseeko(input, offset, SEEK_SET) == 0 && fread(buffer, 1, size, input) == size;
}

/* Write bytes through stdio's buffer. */
static void write_bytes(FILE *output, const void *data, size_t size) {
    if (fwrite(data, 1, size, output) != size) {
        fatal_write();
    }
}

/* Emit lines from a seekable input in reverse using a fixed 64 KiB buffer. */
void reverse_stream(FILE *input, FILE *output, off_t size) {
    unsigned char buffer[BLOCK_SIZE + 1];
    off_t end = size;
    off_t block_start;
    size_t pos;

    assert(size >= 0);
    if (size == 0) {
        return;
    }
    pos = size > (off_t)BLOCK_SIZE ? (size_t)BLOCK_SIZE : (size_t)size;
    block_start = size - (off_t)pos;
    if (!read_at(input, buffer, pos, block_start)) {
        fatal_read();
    }

    while (end > 0) {
        size_t search = pos;
        unsigned char saved = 0;
        unsigned char *newline;
        size_t index;
        off_t line_start;

        if (buffer[search - 1] == '\n') {
            search--;
        }
        if (search < pos) {
            saved = buffer[search];
        }
        buffer[search] = '\0';
        newline = (unsigned char *)strrchr((char *)buffer, '\n');
        if (search < pos) {
            buffer[search] = saved;
        }
        if (newline != NULL) {
            index = (size_t)(newline - buffer);
            line_start = block_start + (off_t)index + 1;
            write_bytes(output, buffer + index + 1, pos - (index + 1));
            end = line_start;
            pos = (size_t)(line_start - block_start);
            continue;
        }
        if (block_start == 0) {
            write_bytes(output, buffer, pos);
            end = 0;
            continue;
        }
        {
            off_t next_end = block_start;
            size_t needed = next_end > (off_t)BLOCK_SIZE ? (size_t)BLOCK_SIZE : (size_t)next_end;

            /* Load the previous block and keep looking. */
            block_start = next_end - (off_t)needed;
            if (!read_at(input, buffer, needed, block_start)) {
                fatal_read();
            }
            pos = needed;
        }
    }
}
