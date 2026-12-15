#ifndef PARSER_H
#define PARSER_H

#include "error.h"

#include <stddef.h>

enum { MAX_ARGS = 64, MAX_COMMANDS = 64 };

typedef struct Command {
    char *args[MAX_ARGS + 1];
    size_t argc;
    char *redirect;
} Command;

/* A line holds one or more non-empty commands split on '&'. */
typedef struct CommandList {
    Command commands[MAX_COMMANDS];
    size_t count;
} CommandList;

/* Parse one input line in place; returns ERR_NONE on success. */
ErrorKind parse_line(char *line, CommandList *list);

#endif // PARSER_H
