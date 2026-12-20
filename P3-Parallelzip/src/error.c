#include "error.h"

#include "codes.h"

#include <assert.h>
#include <common.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void write_error(const char *text, int code) {
    if (!write_all(STDERR_FILENO, text, strlen(text))) {
        _exit(code);
    }
}

[[noreturn]] void fatal_error(const char *program, ErrorCode code, const char *detail) {
    int status = (int)code;

    assert(program != NULL);
    assert(code != SUCCESS);
    if (code == ERROR_INVALID_ARGUMENTS) {
        write_error("usage: ", status);
        write_error(program, status);
        write_error(" [-o FILE] file [file ...]\n", status);
    } else {
        write_error(program, status);
        switch (code) {
            case ERROR_FILE_NOT_FOUND:
                assert(detail != NULL);
                write_error(": cannot open file '", status);
                write_error(detail, status);
                write_error("'\n", status);
                break;
            case ERROR_MEMORY_ALLOCATION:
                write_error(": malloc failed\n", status);
                break;
            case ERROR_WRITE:
                write_error(": write failed\n", status);
                break;
            case ERROR_READ:
                write_error(": read failed\n", status);
                break;
            case ERROR_THREAD:
                write_error(": cannot create thread\n", status);
                break;
            case ERROR_FORMAT:
                write_error(": invalid compressed data\n", status);
                break;
            case ERROR_SAME_FILE:
                write_error(": input and output must differ\n", status);
                break;
            default:
                write_error(": unknown error\n", status);
                break;
        }
    }
    exit(status);
}
