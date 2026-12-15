#include "executor.h"

#include "codes.h"
#include "error.h"
#include "parser.h"
#include "path.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { PROGRAM_PATH_SIZE = 4096, STDERR_FD = 2, OUTPUT_MODE = 0666 };

/* Run exit, cd, or path in the shell process; true if handled. */
static bool run_builtin(ShellPath *path, const Command *command) {
    if (strcmp(command->args[0], "exit") == 0) {
        if (command->argc != 1) {
            error_report(ERR_EXIT_ARGS, NULL);
        } else {
            exit(SUCCESS);
        }
        return true;
    }
    if (strcmp(command->args[0], "cd") == 0) {
        if (command->argc != 2) {
            error_report(ERR_CD_ARGS, NULL);
        } else if (chdir(command->args[1]) != 0) {
            error_report(ERR_CD_FAILED, command->args[1]);
        }
        return true;
    }
    if (strcmp(command->args[0], "path") == 0) {
        PathStatus status = path_set(path, &command->args[1], command->argc - 1);

        if (status == PATH_TOO_MANY_ENTRIES) {
            error_report(ERR_PATH_TOO_MANY, NULL);
        } else if (status == PATH_ENTRY_TOO_LONG) {
            error_report(ERR_PATH_TOO_LONG, NULL);
        }
        return true;
    }
    return false;
}

/* Child half of fork: redirect stdout+stderr, then find the program and execv; never returns. */
static void child_exec(const ShellPath *path, const Command *command) {
    char program[PROGRAM_PATH_SIZE];

    if (command->redirect != NULL) {
        int fd = open(command->redirect, O_WRONLY | O_CREAT | O_TRUNC, OUTPUT_MODE);

        if (fd < 0 || dup2(fd, STDOUT_FILENO) < 0 || dup2(fd, STDERR_FILENO) < 0) {
            error_report(ERR_REDIRECT_OPEN, command->redirect);
            _exit(ERROR_EXEC);
        }
        /* Keep it if open() reused fd 1 or 2; dup2 now owns that descriptor. */
        if (fd > STDERR_FD) {
            (void)close(fd);
        }
    }
    if (!path_resolve(path, command->args[0], program, sizeof program)) {
        error_report(ERR_COMMAND_NOT_FOUND, command->args[0]);
        _exit(ERROR_EXEC);
    }
    execv(program, command->args);
    error_report(ERR_EXEC, command->args[0]);
    _exit(ERROR_EXEC);
}

/* Built-ins run in the shell; externals fork, redirect stdout+stderr, execv. */
void execute_line(ShellPath *path, const CommandList *list) {
    pid_t pids[MAX_COMMANDS];
    size_t pid_count = 0;

    assert(path != NULL);
    assert(list != NULL);
    assert(list->count <= (size_t)MAX_COMMANDS);
    for (size_t i = 0; i < list->count; i++) {
        const Command *command = &list->commands[i];
        pid_t pid;

        if (run_builtin(path, command)) {
            continue;
        }
        pid = fork();
        if (pid < 0) {
            error_report(ERR_FORK, NULL);
            continue;
        }
        if (pid == 0) {
            child_exec(path, command);
        }
        pids[pid_count] = pid;
        pid_count++;
    }

    for (size_t i = 0; i < pid_count; i++) {
        int status;

        while (waitpid(pids[i], &status, 0) == -1 && errno == EINTR) {
        }
    }
}
