#ifndef CODES_H
#define CODES_H

typedef enum ExitCode {
    SUCCESS = 0,
    ERROR_USAGE = 1, // 1
    ERROR_EXEC = 1,  // 2
    ERROR_IO = 1     // 3
} ExitCode;

#endif // CODES_H
