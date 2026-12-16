#ifndef ERROR_H
#define ERROR_H

#include "codes.h"

/* Print an error message to stderr and exit with its code. */
[[noreturn]] void fatal_error(const char *program, ErrorCode code, const char *detail);

#endif // ERROR_H
