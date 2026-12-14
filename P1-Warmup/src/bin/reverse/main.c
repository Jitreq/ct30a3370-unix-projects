#include "cli.h"
#include "codes.h"
#include "error.h"
#include "stream.h"

#include <stdio.h>
#include <sys/types.h>

int main(int argc, char *argv[]) {
    Options opts = parse_cli(argc, argv, "reverse");
    FILE *input = stdin;
    FILE *output = stdout;
    off_t size;

    if (opts.input != NULL) {
        input = fopen(opts.input, "r");
        if (input == NULL) {
            fatal_open(opts.input);
        }
    }
    if (opts.output != NULL) {
        output = fopen(opts.output, "w");
        if (output == NULL) {
            fatal_open(opts.output);
        }
    }
    if (fseeko(input, 0, SEEK_END) != 0) {
        fatal_read();
    }
    size = ftello(input);
    if (size < 0) {
        fatal_read();
    }
    reverse_stream(input, output, size);
    if (fflush(output) != 0) {
        fatal_write();
    }
    if (input != stdin) {
        (void)fclose(input);
    }
    if (output != stdout) {
        (void)fclose(output);
    }
    return SUCCESS;
}
