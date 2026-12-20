#include "path.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

_Static_assert(PATH_BUFFER_SIZE >= MAX_PATH_DIRS * MAX_PATH_LENGTH + MAX_PATH_DIRS,
               "path buffer must hold the largest valid search path");

/* Search path is a colon-separated string in fixed storage. */
void path_init(ShellPath *path) {
    assert(path != NULL);
    (void)memcpy(path->dirs, "/bin", sizeof "/bin");
}

/* Check all entries first so a bad update leaves the old path alone. */
PathStatus path_set(ShellPath *path, char *const dirs[], size_t count) {
    char joined[PATH_BUFFER_SIZE];
    size_t used = 0;

    assert(path != NULL);
    assert(count == 0 || dirs != NULL);
    if (count > (size_t)MAX_PATH_DIRS) {
        return PATH_TOO_MANY_ENTRIES;
    }
    for (size_t i = 0; i < count; i++) {
        size_t length = strlen(dirs[i]);
        size_t separator = i > 0 ? 1 : 0;

        if (length > (size_t)MAX_PATH_LENGTH) {
            return PATH_ENTRY_TOO_LONG;
        }
        if (separator != 0) {
            joined[used++] = ':';
        }
        (void)memcpy(joined + used, dirs[i], length);
        used += length;
    }
    assert(used < sizeof joined);
    joined[used] = '\0';
    (void)memcpy(path->dirs, joined, used + 1);
    return PATH_OK;
}

static bool is_executable(const char *path) {
    struct stat info;

    return stat(path, &info) == 0 && !S_ISDIR(info.st_mode) && access(path, X_OK) == 0;
}

/* Names containing / skip PATH lookup. Result lands in caller buffer. */
bool path_resolve(const ShellPath *path, const char *name, char *buffer, size_t size) {
    const char *cursor;

    assert(path != NULL);
    assert(name != NULL);
    assert(buffer != NULL);
    assert(size > 0);
    if (strchr(name, '/') != NULL) {
        size_t length = strlen(name) + 1;

        if (length > size) {
            return false;
        }
        (void)memcpy(buffer, name, length);
        return is_executable(buffer);
    }
    if (path->dirs[0] == '\0') {
        return false;
    }
    cursor = path->dirs;

    /* Try each colon-separated directory in order; empty entries mean cwd. */
    cursor = path->dirs;
    for (;;) {
        const char *end = strchr(cursor, ':');
        size_t length = end != NULL ? (size_t)(end - cursor) : strlen(cursor);
        int written;

        if (length == 0) {
            written = snprintf(buffer, size, "./%s", name);
        } else {
            written = snprintf(buffer, size, "%.*s/%s", (int)length, cursor, name);
        }
        if (written > 0 && (size_t)written < size && is_executable(buffer)) {
            return true;
        }
        if (end == NULL) {
            break;
        }
        cursor = end + 1;
    }
    return false;
}
