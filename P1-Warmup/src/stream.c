#include "stream.h"

#include "error.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

enum { BLOCK_SIZE = 64 * 1024, NO_LINE_END = -1 /* line stops in a later block */ };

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

/* Forward copy for a line that crossed a block boundary. */
static void copy_range(FILE *input, off_t start, FILE *output, off_t end) {
    unsigned char buffer[BLOCK_SIZE];

    assert(start >= 0);
    assert(end >= start);
    while (start < end) {
        size_t size = end - start > (off_t)BLOCK_SIZE ? (size_t)BLOCK_SIZE : (size_t)(end - start);

        if (!read_at(input, buffer, size, start)) {
            fatal_read();
        }
        write_bytes(output, buffer, size);
        start += (off_t)size;
    }
}

/* Emit lines from a seekable input in reverse using a fixed 64 KiB buffer. */
void reverse_stream(FILE *input, FILE *output, off_t size) {
    unsigned char buffer[BLOCK_SIZE + 1];
    off_t end = size;
    off_t block_start;
    size_t pos;
    off_t line_end = NO_LINE_END;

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
        off_t line_start;

        /* A trailing newline belongs to this line, so search before it. */
        if (line_end == NO_LINE_END && search > 0 && buffer[search - 1] == '\n') {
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
            size_t index = (size_t)(newline - buffer);

            line_start = block_start + (off_t)index + 1;
            if (line_end == NO_LINE_END) {
                /* Complete line already sits in this block. */
                write_bytes(output, buffer + index + 1, pos - (index + 1));
                if (end == size && pos > 0 && buffer[pos - 1] != '\n') {
                    write_bytes(output, "\n", 1);
                }
            } else {
                /* Line started in a later block; copy the full range forward. */
                copy_range(input, line_start, output, line_end);
                line_end = NO_LINE_END;
            }
            end = line_start;
            pos = (size_t)(line_start - block_start);
            continue;
        }

        if (block_start == 0) {
            /* No earlier newline: this line reaches the start of the file. */
            copy_range(input, 0, output, line_end != NO_LINE_END ? line_end : (off_t)pos);
            end = 0;
            continue;
        }
        if (line_end == NO_LINE_END) {
            /* Remember the line's end while we scan earlier blocks for its start. */
            line_end = block_start + (off_t)pos;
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
