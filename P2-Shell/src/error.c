#include "error.h"

#include "codes.h"

#include <stdio.h>
#include <stdlib.h>

static void write_message(const char *prefix, const char *suffix, const char *detail) {
    (void)fputs(prefix, stderr);
    if (detail != NULL && suffix != NULL) {
        (void)fputs(detail, stderr);
        (void)fputs(suffix, stderr);
    }
}

/* Report one shell error kind; details are only printed when expected. */
void error_report(ErrorKind kind, const char *detail) {
    switch (kind) {
        case ERR_USAGE:
            write_message("wish: usage: wish [batch file]\n", NULL, detail);
            break;
        case ERR_BATCH_OPEN:
            write_message("wish: cannot open batch file: ", "\n", detail);
            break;
        case ERR_READ:
            write_message("wish: failed to read input\n", NULL, detail);
            break;
        case ERR_REDIRECT_SYNTAX:
            write_message("wish: redirection requires exactly one file\n", NULL, detail);
            break;
        case ERR_EMPTY_COMMAND:
            write_message("wish: empty command around '&'\n", NULL, detail);
            break;
        case ERR_EXIT_ARGS:
            write_message("wish: exit takes no arguments\n", NULL, detail);
            break;
        case ERR_CD_ARGS:
            write_message("wish: cd requires exactly one argument\n", NULL, detail);
            break;
        case ERR_CD_FAILED:
            write_message("wish: cannot change directory to: ", "\n", detail);
            break;
        case ERR_PATH_TOO_MANY:
            write_message("wish: too many path entries\n", NULL, detail);
            break;
        case ERR_PATH_TOO_LONG:
            write_message("wish: path entry is too long\n", NULL, detail);
            break;
        case ERR_FORK:
            write_message("wish: cannot create process\n", NULL, detail);
            break;
        case ERR_COMMAND_NOT_FOUND:
            write_message("wish: command not found: ", "\n", detail);
            break;
        case ERR_EXEC:
            write_message("wish: cannot execute: ", "\n", detail);
            break;
        case ERR_REDIRECT_OPEN:
            write_message("wish: cannot redirect output to: ", "\n", detail);
            break;
        default:
            break;
    }
}

[[noreturn]] void fatal_error(ErrorKind kind, ExitCode code, const char *detail) {
    error_report(kind, detail);
    exit((int)code);
}
