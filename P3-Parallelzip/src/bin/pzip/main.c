#include "cli.h"
#include "codes.h"
#include "error.h"
#include "rle.h"

#include <common.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
    Options opts = parse_cli(argc, argv, "pzip");
    unsigned char input[RLE_CHUNK_SIZE];
    unsigned char encoded[RLE_CHUNK_SIZE * RLE_MAX_FACTOR];
    int fd = open(opts.paths[0], O_RDONLY);

    if (fd < 0) {
        fatal_error("pzip", ERROR_FILE_NOT_FOUND, opts.paths[0]);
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
        if (!write_all(STDOUT_FILENO, encoded, size)) {
            (void)close(fd);
            fatal_error("pzip", ERROR_WRITE, NULL);
        }
    }
    (void)close(fd);
    return SUCCESS;
}
