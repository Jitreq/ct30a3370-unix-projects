#ifndef CODES_H
#define CODES_H

/* Shared by pzip and punzip; ERROR_FORMAT covers punzip archive errors. */
typedef enum ErrorCode {
    SUCCESS = 0,
    ERROR_INVALID_ARGUMENTS = 1,
    ERROR_FILE_NOT_FOUND = 2,
    ERROR_MEMORY_ALLOCATION = 3,
    ERROR_WRITE = 4,
    ERROR_READ = 5,
    ERROR_THREAD = 6,    /* Thread creation or synchronization setup failed. */
    ERROR_FORMAT = 7,    /* Compressed input is not a sequence of RLE runs. */
    ERROR_SAME_FILE = 8, /* -o names one of the input files. */
    ERROR_UNKNOWN = 99
} ErrorCode;

#endif // CODES_H
