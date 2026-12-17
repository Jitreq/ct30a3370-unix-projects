#include "cli.h"
#include "codes.h"
#include "error.h"
#include "rle.h"

#include <common.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>

enum { RLE_READ_CHUNK = RLE_CHUNK_SIZE / RLE_RUN_SIZE * RLE_RUN_SIZE };
_Static_assert(RLE_READ_CHUNK % RLE_RUN_SIZE == 0, "read chunks must align to records");

static void decode_file(const char *path, int output) {
    unsigned char buffer[RLE_READ_CHUNK];
    struct stat info;
    int fd = open(path, O_RDONLY | O_NONBLOCK);

    if (fd < 0) {
        fatal_error("punzip", ERROR_FILE_NOT_FOUND, path);
    }
    if (fstat(fd, &info) != 0 || info.st_size % RLE_RUN_SIZE != 0) {
        (void)close(fd);
        fatal_error("punzip", ERROR_FORMAT, NULL);
    }
    for (;;) {
        ssize_t got = read_chunk(fd, buffer, sizeof buffer);

        if (got < 0) {
            (void)close(fd);
            fatal_error("punzip", ERROR_READ, NULL);
        }
        if (got == 0) {
            break;
        }
        if ((size_t)got % RLE_RUN_SIZE != 0) {
            (void)close(fd);
            fatal_error("punzip", ERROR_FORMAT, NULL);
        }
        if (!rle_decode(buffer, (size_t)got, (RleTarget){output, RLE_SEQUENTIAL_OFFSET})) {
            (void)close(fd);
            fatal_error("punzip", ERROR_WRITE, NULL);
        }
    }
    (void)close(fd);
}

int main(int argc, char *argv[]) {
    Options opts = parse_cli(argc, argv, "punzip");
    int output = STDOUT_FILENO;
    bool close_output = false;

    if (!output_is_stdout(opts.output)) {
        if (same_file_path(opts.output, opts.paths[0])) {
            fatal_error("punzip", ERROR_SAME_FILE, NULL);
        }
        output = open(opts.output, O_WRONLY | O_CREAT | O_TRUNC, OUTPUT_MODE);
        if (output < 0) {
            fatal_error("punzip", ERROR_FILE_NOT_FOUND, opts.output);
        }
        close_output = true;
    }
    for (size_t i = 0; i < opts.count; i++) {
        decode_file(opts.paths[i], output);
    }
    if (close_output && close(output) != 0) {
        fatal_error("punzip", ERROR_WRITE, NULL);
    }
    return SUCCESS;
}
