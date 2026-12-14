#include "cli.h"

#include "error.h"

#include <stddef.h>

Options parse_cli(int argc, char *argv[], const char *program) {
    Options opts = {NULL, NULL};

    if (argc > 3) {
        fatal_usage(program);
    }
    if (argc >= 2) {
        opts.input = argv[1];
    }
    if (argc == 3) {
        opts.output = argv[2];
    }
    return opts;
}
