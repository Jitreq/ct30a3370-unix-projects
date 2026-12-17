/*
 * Host-order RLE records: a 4-byte uint32 count followed by one byte.
 */
#include "rle.h"

#include <assert.h>
#include <common.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>

_Static_assert(sizeof(uint32_t) == 4, "RLE counts must be 32 bits");

/* Sequential writes skip the relative offset. */
static bool write_at(const unsigned char *data, size_t size, RleTarget target, off_t relative) {
    assert(data != NULL);
    assert(size > 0);
    assert(target.fd >= 0);
    assert(target.offset == (off_t)RLE_SEQUENTIAL_OFFSET || target.offset >= 0);
    assert(relative >= 0);
    if (target.offset == (off_t)RLE_SEQUENTIAL_OFFSET) {
        return write_all(target.fd, data, size);
    }
    return pwrite_all(target.fd, data, size, target.offset + relative);
}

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

bool rle_count(const unsigned char *data, size_t length, uint64_t *total) {
    uint64_t sum = 0;

    assert(data != NULL || length == 0);
    assert(total != NULL);
    /* Records are fixed size; a remainder means corrupt input. */
    if (length % RLE_RUN_SIZE != 0) {
        return false;
    }
    for (size_t offset = 0; offset < length; offset += RLE_RUN_SIZE) {
        uint32_t count;

        (void)memcpy(&count, data + offset, sizeof count);
        /* Stop if adding this run would wrap uint64_t. */
        if (sum > UINT64_MAX - count) {
            return false;
        }
        sum += count;
    }
    *total = sum;
    return true;
}

bool rle_decode(const unsigned char *data, size_t length, RleTarget target) {
    unsigned char buffer[RLE_BUFFER_SIZE];
    size_t used = 0;
    off_t written = 0;

    assert(data != NULL || length == 0);
    assert(target.fd >= 0);
    assert(target.offset == (off_t)RLE_SEQUENTIAL_OFFSET || target.offset >= 0);
    if (length % RLE_RUN_SIZE != 0) {
        return false;
    }
    for (size_t pos = 0; pos < length; pos += RLE_RUN_SIZE) {
        uint32_t count;
        unsigned char byte;

        (void)memcpy(&count, data + pos, sizeof count);
        byte = data[pos + sizeof count];
        /* Expand long runs through the fixed buffer. */
        while (count > 0) {
            size_t space = sizeof buffer - used;
            size_t piece = count < space ? (size_t)count : space;

            (void)memset(buffer + used, byte, piece);
            used += piece;
            count -= (uint32_t)piece;
            if (used == sizeof buffer) {
                if (!write_at(buffer, used, target, written)) {
                    return false;
                }
                written += (off_t)used;
                used = 0;
            }
        }
    }
    if (used > 0 && !write_at(buffer, used, target, written)) {
        return false;
    }
    return true;
}

void rle_writer_init(RleWriter *writer, int fd) {
    assert(writer != NULL);
    assert(fd >= 0);
    writer->fd = fd;
    writer->byte = 0;
    writer->count = 0;
    writer->pending = false;
    writer->failed = false;
    writer->used = 0;
}

static bool flush_buffer(RleWriter *writer) {
    assert(writer != NULL);
    assert(writer->used <= sizeof writer->buffer);
    if (writer->used > 0) {
        if (!write_all(writer->fd, writer->buffer, writer->used)) {
            writer->failed = true;
            writer->used = 0;
            return false;
        }
        writer->used = 0;
    }
    return true;
}

/* Emit the pending run, splitting counts longer than uint32_t. */
static bool put_pending(RleWriter *writer) {
    uint64_t count = writer->count;
    unsigned char byte = (unsigned char)writer->byte;

    assert(writer != NULL);
    assert(writer->pending);
    assert(writer->count > 0);
    while (count > 0) {
        uint32_t part = count > UINT32_MAX ? UINT32_MAX : (uint32_t)count;

        if (writer->failed) {
            return false;
        }
        /* Flush before a record would not fit in the output buffer. */
        if (writer->used + RLE_RUN_SIZE > sizeof writer->buffer && !flush_buffer(writer)) {
            return false;
        }
        assert(writer->used + RLE_RUN_SIZE <= sizeof writer->buffer);
        (void)memcpy(writer->buffer + writer->used, &part, sizeof part);
        writer->buffer[writer->used + sizeof part] = byte;
        writer->used += RLE_RUN_SIZE;
        count -= part;
    }
    return true;
}

/* Merge runs on chunk boundaries; emit on byte change or bad input. */
bool rle_writer_push(RleWriter *writer, const unsigned char *runs, size_t length) {
    assert(writer != NULL);
    assert(runs != NULL || length == 0);
    if (writer->failed || length % RLE_RUN_SIZE != 0) {
        writer->failed = true;
        return false;
    }
    for (size_t offset = 0; offset < length; offset += RLE_RUN_SIZE) {
        uint32_t count;
        unsigned char byte;

        (void)memcpy(&count, runs + offset, sizeof count);
        byte = runs[offset + sizeof count];
        if (count == 0) {
            continue;
        }
        /* Same byte continues the pending run across a chunk edge. */
        if (writer->pending && writer->byte == byte) {
            writer->count += count;
            continue;
        }
        /* Byte changed: emit the old run before starting a new one. */
        if (writer->pending && !put_pending(writer)) {
            writer->failed = true;
            return false;
        }
        writer->byte = byte;
        writer->count = count;
        writer->pending = true;
    }
    return true;
}

bool rle_writer_finish(RleWriter *writer) {
    assert(writer != NULL);
    if (writer->failed) {
        return false;
    }
    if (writer->pending && !put_pending(writer)) {
        writer->failed = true;
        return false;
    }
    writer->pending = false;
    writer->count = 0;
    return flush_buffer(writer);
}
