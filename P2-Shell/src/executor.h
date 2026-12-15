#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "parser.h"
#include "path.h"

/* Execute one parsed line: external commands are forked and waited. */
void execute_line(ShellPath *path, const CommandList *list);

#endif // EXECUTOR_H
