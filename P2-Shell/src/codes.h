#ifndef CODES_H
#define CODES_H

typedef enum ExitCode {
    SUCCESS = 0,
    /* All failure paths exit with status 1; names identify the cause. */
    ERROR_USAGE = 1,
    ERROR_EXEC = 1,
    ERROR_IO = 1
} ExitCode;

#endif // CODES_H
