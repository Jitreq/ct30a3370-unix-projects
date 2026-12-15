#include "cli.h"

#include "codes.h"
#include "error.h"

#include <stddef.h>

Options parse_cli(int argc, char *argv[]) {
    Options opts = {NULL};

    if (argc > 2) {
        fatal_error(ERR_USAGE, ERROR_USAGE, NULL);
    }
    if (argc == 2) {
        opts.batch = argv[1];
    }
    return opts;
}
