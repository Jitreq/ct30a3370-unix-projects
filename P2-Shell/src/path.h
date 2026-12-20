#ifndef PATH_H
#define PATH_H

#include <stdbool.h>
#include <stddef.h>

enum {
    MAX_PATH_DIRS = 32,
    MAX_PATH_LENGTH = 1024,
    PATH_BUFFER_SIZE = MAX_PATH_DIRS * MAX_PATH_LENGTH + MAX_PATH_DIRS
};

typedef struct ShellPath {
    char dirs[PATH_BUFFER_SIZE];
} ShellPath;

typedef enum PathStatus {
    PATH_OK = 0,
    PATH_TOO_MANY_ENTRIES,
    PATH_ENTRY_TOO_LONG,
    PATH_TOO_LONG
} PathStatus;

/* Initialize the search path to /bin. */
void path_init(ShellPath *path);
/* Replace the search path; old entries are kept on validation failure. */
PathStatus path_set(ShellPath *path, char *const dirs[], size_t count);
/* Resolve a command name into buffer; names containing / skip lookup. */
bool path_resolve(const ShellPath *path, const char *name, char *buffer, size_t size);

#endif // PATH_H
