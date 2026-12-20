#include "error.h"

#include "codes.h"

#include <common.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { STDERR_FD = 2 };

typedef struct ErrorMessage {
    const char *prefix;
    const char *suffix;
} ErrorMessage;

static const ErrorMessage MESSAGES[ERR_KIND_COUNT] = {
    [ERR_USAGE] = {"wish: usage: wish [batch file]\n", NULL},
    [ERR_BATCH_OPEN] = {"wish: cannot open batch file: ", "\n"},
    [ERR_READ] = {"wish: failed to read input\n", NULL},
    [ERR_REDIRECT_SYNTAX] = {"wish: redirection requires exactly one file\n", NULL},
    [ERR_EMPTY_COMMAND] = {"wish: empty command around '&'\n", NULL},
    [ERR_TOO_MANY_ARGS] = {"wish: too many arguments\n", NULL},
    [ERR_TOO_MANY_COMMANDS] = {"wish: too many parallel commands\n", NULL},
    [ERR_EXIT_ARGS] = {"wish: exit takes no arguments\n", NULL},
    [ERR_CD_ARGS] = {"wish: cd requires exactly one argument\n", NULL},
    [ERR_CD_FAILED] = {"wish: cannot change directory to: ", "\n"},
    [ERR_PATH_TOO_MANY] = {"wish: too many path entries\n", NULL},
    [ERR_PATH_TOO_LONG] = {"wish: path entry is too long\n", NULL},
    [ERR_PATH_TOTAL_TOO_LONG] = {"wish: path is too long\n", NULL},
    [ERR_FORK] = {"wish: cannot create process\n", NULL},
    [ERR_WAIT] = {"wish: wait failed\n", NULL},
    [ERR_COMMAND_NOT_FOUND] = {"wish: command not found: ", "\n"},
    [ERR_EXEC] = {"wish: cannot execute: ", "\n"},
    [ERR_REDIRECT_OPEN] = {"wish: cannot redirect output to: ", "\n"},
};

static void write_text(const char *text) {
    if (!write_all(STDERR_FD, text, strlen(text))) {
        (void)fflush(stdout);
        _exit((int)ERROR_IO);
    }
}

/* Messages are static strings, written straight to stderr. */
void error_report(ErrorKind kind, const char *detail) {
    const ErrorMessage *message;

    if (kind <= ERR_NONE || kind >= ERR_KIND_COUNT) {
        return;
    }

    message = &MESSAGES[kind];
    write_text(message->prefix);
    if (detail != NULL && message->suffix != NULL) {
        write_text(detail);
        write_text(message->suffix);
    }
}

[[noreturn]] void fatal_error(ErrorKind kind, ExitCode code, const char *detail) {
    error_report(kind, detail);
    exit((int)code);
}
