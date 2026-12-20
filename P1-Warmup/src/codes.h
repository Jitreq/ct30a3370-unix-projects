#ifndef CODES_H
#define CODES_H

typedef enum ErrorCode {
    SUCCESS = 0,
    /* All failure paths exit with status 1; names identify the cause. */
    ERROR_INVALID_ARGUMENTS = 1,
    ERROR_FILE_NOT_FOUND = 1,
    ERROR_TEMP = 1,
    ERROR_SAME_FILE = 1,
    ERROR_WRITE = 1,
    ERROR_READ = 1
} ErrorCode;

#endif // CODES_H
