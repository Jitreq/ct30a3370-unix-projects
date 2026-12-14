#ifndef ERROR_H
#define ERROR_H

#include "codes.h"

[[noreturn]] void fatal_usage(const char *program);
[[noreturn]] void fatal_open(const char *path);
[[noreturn]] void fatal_temp(void);
[[noreturn]] void fatal_same_file(void);
[[noreturn]] void fatal_write(void);
[[noreturn]] void fatal_read(void);

#endif // ERROR_H
