/* wish: small shell with built-ins, redirection, and parallel commands. */
#include "cli.h"
#include "codes.h"
#include "error.h"
#include "executor.h"
#include "parser.h"
#include "path.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    Options opts = parse_cli(argc, argv);
    FILE *input = stdin;
    bool interactive = true;
    ShellPath path;
    CommandList list;
    char *line = NULL;
    size_t capacity = 0;

    if (opts.batch != NULL) {
        input = fopen(opts.batch, "r");
        if (input == NULL) {
            fatal_error(ERR_BATCH_OPEN, ERROR_USAGE, opts.batch);
        }
        interactive = false;
    }

    path_init(&path);
    for (;;) {
        ErrorKind error;

        if (interactive) {
            (void)fputs("wish> ", stdout);
            (void)fflush(stdout);
        }
        if (getline(&line, &capacity, input) == -1) {
            if (ferror(input)) {
                error_report(ERR_READ, NULL);
                free(line);
                if (input != stdin) {
                    (void)fclose(input);
                }
                return ERROR_IO;
            }
            break;
        }
        error = parse_line(line, &list);
        if (error != ERR_NONE) {
            error_report(error, NULL);
            continue;
        }
        if (list.count > 0) {
            execute_line(&path, &list);
        }
    }

    free(line);
    if (input != stdin) {
        (void)fclose(input);
    }
    return SUCCESS;
}
