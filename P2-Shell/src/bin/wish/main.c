/* wish: small shell with built-ins, redirection, and parallel commands. */
#include "cli.h"
#include "codes.h"
#include "error.h"
#include "executor.h"
#include "parser.h"
#include "path.h"

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* Give children valid standard descriptors even if the shell started with some closed. */
static void normalize_std_fds(void) {
    for (int fd = 0; fd <= 2; fd++) {
        if (fcntl(fd, F_GETFD) == -1 && errno == EBADF) {
            int flags = fd == STDIN_FILENO ? O_RDONLY : O_WRONLY;
            int null_fd = open("/dev/null", flags);

            if (null_fd < 0) {
                _exit((int)ERROR_IO);
            }
            if (null_fd != fd) {
                if (dup2(null_fd, fd) < 0) {
                    _exit((int)ERROR_IO);
                }
                (void)close(null_fd);
            }
        }
    }
}

static void set_close_on_exec(FILE *file, const char *path) {
    int fd = fileno(file);
    int flags = fcntl(fd, F_GETFD);

    if (flags < 0 || fcntl(fd, F_SETFD, flags | FD_CLOEXEC) < 0) {
        fatal_error(ERR_BATCH_OPEN, ERROR_USAGE, path);
    }
}

int main(int argc, char *argv[]) {
    Options opts;
    FILE *input = stdin;
    bool interactive = true;
    ShellPath path;
    CommandList list;
    char *line = NULL;
    size_t capacity = 0;

    normalize_std_fds();
    opts = parse_cli(argc, argv);
    if (opts.batch != NULL) {
        input = fopen(opts.batch, "r");
        if (input == NULL) {
            fatal_error(ERR_BATCH_OPEN, ERROR_USAGE, opts.batch);
        }
        set_close_on_exec(input, opts.batch);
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
