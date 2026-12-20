#include "executor.h"

#include "codes.h"
#include "error.h"
#include "parser.h"
#include "path.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { PROGRAM_PATH_SIZE = 4096, STDERR_FD = 2, OUTPUT_MODE = 0666 };

/* Open a command's redirect target; report and return -1 on failure. */
static int open_redirect(const Command *command) {
    int fd = open(command->redirect, O_WRONLY | O_CREAT | O_TRUNC, OUTPUT_MODE);

    if (fd < 0) {
        error_report(ERR_REDIRECT_OPEN, command->redirect);
    }
    return fd;
}

static bool is_builtin(const Command *command) {
    return strcmp(command->args[0], "exit") == 0 || strcmp(command->args[0], "cd") == 0 ||
           strcmp(command->args[0], "path") == 0;
}

/* Run exit, cd, or path in the shell process; true if handled. */
static bool run_builtin(ShellPath *path, const Command *command, bool *exit_requested) {
    if (strcmp(command->args[0], "exit") == 0) {
        if (command->argc != 1) {
            error_report(ERR_EXIT_ARGS, NULL);
        } else {
            *exit_requested = true;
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
        } else if (status == PATH_TOO_LONG) {
            error_report(ERR_PATH_TOTAL_TOO_LONG, NULL);
        }
        return true;
    }
    return false;
}

/* Redirect stdout+stderr for a built-in in the shell process. */
static bool redirect_builtin(const Command *command, int saved[2], bool *changed) {
    int fd;
    int out_copy;
    int err_copy;

    *changed = false;
    if (command->redirect == NULL) {
        return true;
    }
    out_copy = dup(STDOUT_FILENO);
    err_copy = dup(STDERR_FILENO);
    if (out_copy < 0 || err_copy < 0) {
        if (out_copy >= 0) {
            (void)close(out_copy);
        }
        if (err_copy >= 0) {
            (void)close(err_copy);
        }
        error_report(ERR_REDIRECT_OPEN, command->redirect);
        return false;
    }
    fd = open_redirect(command);
    if (fd < 0) {
        (void)close(out_copy);
        (void)close(err_copy);
        return false;
    }
    if (dup2(fd, STDOUT_FILENO) < 0 || dup2(fd, STDERR_FILENO) < 0) {
        if (fd > STDERR_FD) {
            (void)close(fd);
        }
        (void)dup2(out_copy, STDOUT_FILENO);
        (void)dup2(err_copy, STDERR_FILENO);
        (void)close(out_copy);
        (void)close(err_copy);
        error_report(ERR_REDIRECT_OPEN, command->redirect);
        return false;
    }
    if (fd > STDERR_FD) {
        (void)close(fd);
    }
    saved[0] = out_copy;
    saved[1] = err_copy;
    *changed = true;
    return true;
}

static void restore_builtin_redirect(const int saved[2]) {
    (void)dup2(saved[0], STDOUT_FILENO);
    (void)dup2(saved[1], STDERR_FILENO);
    (void)close(saved[0]);
    (void)close(saved[1]);
}

/* Child half of fork: redirect stdout+stderr, then execv; never returns. */
static void child_exec(const ShellPath *path, const Command *command) {
    char program[PROGRAM_PATH_SIZE];

    if (command->redirect != NULL) {
        int fd = open_redirect(command);

        if (fd < 0) {
            _exit(ERROR_EXEC);
        }
        if (dup2(fd, STDOUT_FILENO) < 0 || dup2(fd, STDERR_FILENO) < 0) {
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
    bool exit_requested = false;

    assert(path != NULL);
    assert(list != NULL);
    assert(list->count <= (size_t)MAX_COMMANDS);
    for (size_t i = 0; i < list->count; i++) {
        const Command *command = &list->commands[i];
        pid_t pid;

        if (is_builtin(command)) {
            int saved[2];
            bool changed;

            if (!redirect_builtin(command, saved, &changed)) {
                continue;
            }
            (void)fflush(stdout);
            (void)run_builtin(path, command, &exit_requested);
            (void)fflush(stdout);
            if (changed) {
                restore_builtin_redirect(saved);
            }
            if (exit_requested) {
                break;
            }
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
        pid_t waited;

        do {
            waited = waitpid(pids[i], &status, 0);
        } while (waited == -1 && errno == EINTR);
        if (waited == -1) {
            error_report(ERR_WAIT, NULL);
        }
    }
    if (exit_requested) {
        exit(SUCCESS);
    }
}
