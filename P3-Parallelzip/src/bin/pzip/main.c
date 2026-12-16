#include "cli.h"
#include "codes.h"
#include "error.h"
#include "rle.h"

#include <common.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

typedef struct Pending {
    bool has;
    unsigned char byte;
    uint64_t count;
} Pending;

static bool write_pending(Pending *pending, int output) {
    while (pending->has && pending->count > 0) {
        uint32_t part = pending->count > UINT32_MAX ? UINT32_MAX : (uint32_t)pending->count;
        unsigned char record[RLE_RUN_SIZE];

        (void)memcpy(record, &part, sizeof part);
        record[sizeof part] = pending->byte;
        if (!write_all(output, record, sizeof record)) {
            return false;
        }
        pending->count -= part;
    }
    pending->has = false;
    return true;
}

static bool merge_encoded(Pending *pending, const unsigned char *data, size_t length, int output) {
    for (size_t offset = 0; offset < length; offset += RLE_RUN_SIZE) {
        uint32_t count;
        unsigned char byte;

        (void)memcpy(&count, data + offset, sizeof count);
        byte = data[offset + sizeof count];
        if (count == 0) {
            continue;
        }
        if (pending->has && pending->byte == byte) {
            pending->count += count;
            continue;
        }
        if (pending->has && !write_pending(pending, output)) {
            return false;
        }
        pending->has = true;
        pending->byte = byte;
        pending->count = count;
    }
    return true;
}

int main(int argc, char *argv[]) {
    Options opts = parse_cli(argc, argv, "pzip");
    unsigned char input[RLE_CHUNK_SIZE];
    unsigned char encoded[RLE_CHUNK_SIZE * RLE_MAX_FACTOR];
    Pending pending = {false, 0, 0};
    int output = STDOUT_FILENO;
    bool close_output = false;

    if (!output_is_stdout(opts.output)) {
        output = open(opts.output, O_WRONLY | O_CREAT | O_TRUNC, OUTPUT_MODE);
        if (output < 0) {
            fatal_error("pzip", ERROR_FILE_NOT_FOUND, opts.output);
        }
        close_output = true;
    }
    for (size_t index = 0; index < opts.count; index++) {
        int fd = open(opts.paths[index], O_RDONLY);

        if (fd < 0) {
            fatal_error("pzip", ERROR_FILE_NOT_FOUND, opts.paths[index]);
        }
        for (;;) {
            ssize_t length = read_chunk(fd, input, sizeof input);

            if (length < 0) {
                (void)close(fd);
                fatal_error("pzip", ERROR_READ, NULL);
            }
            if (length == 0) {
                break;
            }
            size_t size = rle_encode(input, (size_t)length, encoded);
            if (!merge_encoded(&pending, encoded, size, output)) {
                (void)close(fd);
                fatal_error("pzip", ERROR_WRITE, NULL);
            }
        }
        (void)close(fd);
    }
    if (!write_pending(&pending, output)) {
        fatal_error("pzip", ERROR_WRITE, NULL);
    }
    if (close_output && close(output) != 0) {
        fatal_error("pzip", ERROR_WRITE, NULL);
    }
    return SUCCESS;
}
