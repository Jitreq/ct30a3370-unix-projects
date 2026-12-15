#include "parser.h"

#include "error.h"

#include <string.h>

ErrorKind parse_line(char *line, CommandList *list) {
    char *cursor = line;
    Command *command = &list->commands[0];

    command->argc = 0;
    list->count = 0;
    for (;;) {
        cursor += strspn(cursor, " \t\n");
        if (*cursor == '\0') {
            break;
        }
        if (command->argc < (size_t)MAX_ARGS) {
            command->args[command->argc] = cursor;
            command->argc++;
        }
        cursor += strcspn(cursor, " \t\n");
        if (*cursor != '\0') {
            *cursor = '\0';
            cursor++;
        }
    }
    command->args[command->argc] = NULL;
    list->count = command->argc > 0 ? 1 : 0;
    return ERR_NONE;
}
