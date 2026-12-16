#include "error.h"

#include "codes.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

[[noreturn]] void fatal_error(const char *program, ErrorCode code, const char *detail) {
    assert(program != NULL);
    assert(code != SUCCESS);
    switch (code) {
        case ERROR_INVALID_ARGUMENTS:
            (void)fprintf(stderr, "usage: %s [-o FILE] file [file ...]\n", program);
            break;
        case ERROR_FILE_NOT_FOUND:
            assert(detail != NULL);
            (void)fprintf(stderr, "%s: cannot open file '%s'\n", program, detail);
            break;
        case ERROR_MEMORY_ALLOCATION:
            (void)fprintf(stderr, "%s: malloc failed\n", program);
            break;
        case ERROR_WRITE:
            (void)fprintf(stderr, "%s: write failed\n", program);
            break;
        case ERROR_READ:
            (void)fprintf(stderr, "%s: read failed\n", program);
            break;
        case ERROR_THREAD:
            (void)fprintf(stderr, "%s: cannot create thread\n", program);
            break;
        case ERROR_FORMAT:
            (void)fprintf(stderr, "%s: invalid compressed data\n", program);
            break;
        case ERROR_SAME_FILE:
            (void)fprintf(stderr, "%s: input and output must differ\n", program);
            break;
        default:
            (void)fprintf(stderr, "%s: unknown error\n", program);
            break;
    }
    exit((int)code);
}
