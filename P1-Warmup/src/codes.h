#ifndef CODES_H
#define CODES_H

typedef enum ErrorCode {
    SUCCESS = 0,
    ERROR_INVALID_ARGUMENTS = 1, // 1
    ERROR_FILE_NOT_FOUND = 1,    // 2
    ERROR_TEMP = 1,              // 3
    ERROR_SAME_FILE = 1,         // 4
    ERROR_WRITE = 1,             // 5
    ERROR_READ = 1               // 6
} ErrorCode;

#endif // CODES_H
