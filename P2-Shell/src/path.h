#ifndef PATH_H
#define PATH_H

#include <stdbool.h>
#include <stddef.h>

typedef struct ShellPath {
    char dirs[4096];
} ShellPath;

typedef enum PathStatus { PATH_OK = 0, PATH_TOO_MANY_ENTRIES, PATH_ENTRY_TOO_LONG } PathStatus;

/* Initialize the search path to /bin. */
void path_init(ShellPath *path);
/* Replace the search path with the given entries. */
PathStatus path_set(ShellPath *path, char *const dirs[], size_t count);
/* Resolve a command name into buffer; names containing / skip lookup. */
bool path_resolve(const ShellPath *path, const char *name, char *buffer, size_t size);

#endif // PATH_H
