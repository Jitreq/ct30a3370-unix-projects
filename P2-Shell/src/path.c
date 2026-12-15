#include "path.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* Search path is a colon-separated string in fixed storage. */
void path_init(ShellPath *path) {
    assert(path != NULL);
    (void)memcpy(path->dirs, "/bin", sizeof "/bin");
}

/* Names containing / skip PATH lookup. Result lands in caller buffer. */
bool path_resolve(const ShellPath *path, const char *name, char *buffer, size_t size) {
    const char *cursor;

    assert(path != NULL);
    assert(name != NULL);
    assert(buffer != NULL);
    assert(size > 0);
    if (path->dirs[0] == '\0') {
        return false;
    }
    cursor = path->dirs;
    if (strchr(name, '/') != NULL) {
        size_t length = strlen(name) + 1;

        if (length > size) {
            return false;
        }
        (void)memcpy(buffer, name, length);
        return access(buffer, X_OK) == 0;
    }

    /* Try each colon-separated directory in order. */
    while (*cursor != '\0') {
        const char *end = strchr(cursor, ':');
        size_t length = end != NULL ? (size_t)(end - cursor) : strlen(cursor);
        int written = snprintf(buffer, size, "%.*s/%s", (int)length, cursor, name);

        if (length > 0 && written > 0 && (size_t)written < size && access(buffer, X_OK) == 0) {
            return true;
        }
        if (end == NULL) {
            break;
        }
        cursor = end + 1;
    }
    return false;
}
