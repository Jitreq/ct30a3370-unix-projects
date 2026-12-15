#include "cli.h"
#include "codes.h"
#include "error.h"

#include <stdbool.h>
#include <stdio.h>

enum { LINE_SIZE = 256 };

int main(int argc, char *argv[]) {
    Options opts = parse_cli(argc, argv);
    FILE *input = stdin;
    bool interactive = true;
    char line[LINE_SIZE];

    if (opts.batch != NULL) {
        input = fopen(opts.batch, "r");
        if (input == NULL) {
            fatal_error(ERR_BATCH_OPEN, ERROR_USAGE, opts.batch);
        }
        interactive = false;
    }

    for (;;) {
        if (interactive) {
            (void)fputs("wish> ", stdout);
            (void)fflush(stdout);
        }
        if (fgets(line, sizeof line, input) == NULL) {
            if (ferror(input)) {
                error_report(ERR_READ, NULL);
                if (input != stdin) {
                    (void)fclose(input);
                }
                return ERROR_IO;
            }
            break;
        }
    }

    if (input != stdin) {
        (void)fclose(input);
    }
    return SUCCESS;
}
