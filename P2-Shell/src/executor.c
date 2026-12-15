#include "executor.h"

#include "codes.h"
#include "error.h"
#include "parser.h"
#include "path.h"

#include <assert.h>
#include <errno.h>
#include <sys/wait.h>
#include <unistd.h>

enum { PROGRAM_PATH_SIZE = 4096 };

/* Child half of fork: find the program and execv; never returns. */
static void child_exec(const ShellPath *path, const Command *command) {
    char program[PROGRAM_PATH_SIZE];

    if (!path_resolve(path, command->args[0], program, sizeof program)) {
        _exit(ERROR_EXEC);
    }
    execv(program, command->args);
    _exit(ERROR_EXEC);
}

/* Externals fork, execv in the child, and are waited for in order. */
void execute_line(ShellPath *path, const CommandList *list) {
    assert(path != NULL);
    assert(list != NULL);
    assert(list->count <= (size_t)MAX_COMMANDS);
    for (size_t i = 0; i < list->count; i++) {
        const Command *command = &list->commands[i];
        pid_t pid = fork();
        int status;

        if (pid < 0) {
            error_report(ERR_FORK, NULL);
            continue;
        }
        if (pid == 0) {
            child_exec(path, command);
        }
        while (waitpid(pid, &status, 0) == -1 && errno == EINTR) {
        }
    }
}
