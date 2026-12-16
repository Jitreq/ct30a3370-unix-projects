#include "cli.h"

#include "codes.h"
#include "error.h"

#include <assert.h>
#include <string.h>

Options parse_cli(int argc, char *argv[], const char *program) {
    Options opts = {&argv[1], 0, NULL};
    bool options = true;

    for (int i = 1; i < argc; i++) {
        const char *argument = argv[i];

        if (options && strcmp(argument, "--") == 0) {
            options = false;
            continue;
        }
        if (options && strcmp(argument, "-o") == 0) {
            if (i + 1 >= argc) {
                fatal_error(program, ERROR_INVALID_ARGUMENTS, NULL);
            }
            opts.output = argv[++i];
            continue;
        }
        if (options && argument[0] == '-' && argument[1] != '\0') {
            fatal_error(program, ERROR_INVALID_ARGUMENTS, NULL);
        }
        /* Compact paths into argv so they stay valid. */
        assert(1 + opts.count <= (size_t)i);
        argv[1 + opts.count] = argv[i];
        opts.count++;
    }
    if (opts.count == 0) {
        fatal_error(program, ERROR_INVALID_ARGUMENTS, NULL);
    }
    return opts;
}

bool output_is_stdout(const char *path) {
    return path == NULL || strcmp(path, "-") == 0;
}
