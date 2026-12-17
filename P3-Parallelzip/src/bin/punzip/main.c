#include "cli.h"
#include "codes.h"
#include "error.h"
#include "rle.h"

#include <common.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>

enum { RLE_READ_CHUNK = RLE_CHUNK_SIZE / RLE_RUN_SIZE * RLE_RUN_SIZE };
_Static_assert(RLE_READ_CHUNK % RLE_RUN_SIZE == 0, "read chunks must align to records");

int main(int argc, char *argv[]) {
    Options opts = parse_cli(argc, argv, "punzip");
    unsigned char buffer[RLE_READ_CHUNK];
    int fd = open(opts.paths[0], O_RDONLY | O_NONBLOCK);
    struct stat info;

    if (fd < 0) {
        fatal_error("punzip", ERROR_FILE_NOT_FOUND, opts.paths[0]);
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
        if (!rle_decode(buffer, (size_t)got, (RleTarget){STDOUT_FILENO, RLE_SEQUENTIAL_OFFSET})) {
            (void)close(fd);
            fatal_error("punzip", ERROR_WRITE, NULL);
        }
    }
    (void)close(fd);
    return SUCCESS;
}
