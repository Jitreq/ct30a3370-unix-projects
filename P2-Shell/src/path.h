#ifndef PATH_H
#define PATH_H

#include <stdbool.h>
#include <stddef.h>

typedef struct ShellPath {
    char dirs[4096];
} ShellPath;

/* Initialize the search path to /bin. */
void path_init(ShellPath *path);
/* Resolve a command name into buffer; names containing / skip lookup. */
bool path_resolve(const ShellPath *path, const char *name, char *buffer, size_t size);

#endif // PATH_H
