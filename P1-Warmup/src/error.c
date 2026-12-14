#include "error.h"

#include "codes.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

[[noreturn]] void fatal_usage(const char *program) {
    assert(program != NULL);
    (void)fprintf(stderr, "usage: %s <input> <output>\n", program);
    exit((int)ERROR_INVALID_ARGUMENTS);
}

[[noreturn]] void fatal_open(const char *path) {
    assert(path != NULL);
    (void)fprintf(stderr, "error: cannot open file '%s'\n", path);
    exit((int)ERROR_FILE_NOT_FOUND);
}

[[noreturn]] void fatal_temp(void) {
    (void)fprintf(stderr, "error: cannot create temporary file\n");
    exit((int)ERROR_TEMP);
}

[[noreturn]] void fatal_same_file(void) {
    (void)fprintf(stderr, "Input and output file must differ\n");
    exit((int)ERROR_SAME_FILE);
}

[[noreturn]] void fatal_write(void) {
    (void)fprintf(stderr, "error: write failed\n");
    exit((int)ERROR_WRITE);
}

[[noreturn]] void fatal_read(void) {
    (void)fprintf(stderr, "error: failed to read input\n");
    exit((int)ERROR_READ);
}
