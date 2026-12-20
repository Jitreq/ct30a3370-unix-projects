#ifndef ERROR_H
#define ERROR_H

#include "codes.h"

typedef enum ErrorKind {
    ERR_NONE = 0,
    ERR_USAGE,
    ERR_BATCH_OPEN,
    ERR_READ,
    ERR_REDIRECT_SYNTAX,
    ERR_EMPTY_COMMAND,
    ERR_TOO_MANY_ARGS,
    ERR_TOO_MANY_COMMANDS,
    ERR_EXIT_ARGS,
    ERR_CD_ARGS,
    ERR_CD_FAILED,
    ERR_PATH_TOO_MANY,
    ERR_PATH_TOO_LONG,
    ERR_PATH_TOTAL_TOO_LONG,
    ERR_FORK,
    ERR_WAIT,
    ERR_COMMAND_NOT_FOUND,
    ERR_EXEC,
    ERR_REDIRECT_OPEN,
    ERR_KIND_COUNT
} ErrorKind;

/* Report a recoverable shell error to stderr. */
void error_report(ErrorKind kind, const char *detail);
/* Report a fatal shell error and exit with the given status. */
[[noreturn]] void fatal_error(ErrorKind kind, ExitCode code, const char *detail);

#endif // ERROR_H
