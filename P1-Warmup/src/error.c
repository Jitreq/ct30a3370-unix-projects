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

[[noreturn]] void fatal_usage(const char *program) {
    int code = (int)ERROR_INVALID_ARGUMENTS;

    assert(program != NULL);
    write_error("usage: ", code);
    write_error(program, code);
    write_error(" <input> <output>\n", code);
    exit(code);
}

[[noreturn]] void fatal_open(const char *path) {
    int code = (int)ERROR_FILE_NOT_FOUND;

    assert(path != NULL);
    write_error("error: cannot open file '", code);
    write_error(path, code);
    write_error("'\n", code);
    exit(code);
}

[[noreturn]] void fatal_temp(void) {
    int code = (int)ERROR_TEMP;

    write_error("error: cannot create temporary file\n", code);
    exit(code);
}

[[noreturn]] void fatal_same_file(void) {
    int code = (int)ERROR_SAME_FILE;

    write_error("Input and output file must differ\n", code);
    exit(code);
}

[[noreturn]] void fatal_write(void) {
    int code = (int)ERROR_WRITE;

    write_error("error: write failed\n", code);
    exit(code);
}

[[noreturn]] void fatal_read(void) {
    int code = (int)ERROR_READ;

    write_error("error: failed to read input\n", code);
    exit(code);
}
