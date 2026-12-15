#ifndef EXECUTOR_H
#define EXECUTOR_H

#include "parser.h"
#include "path.h"

/* Execute one parsed line: built-ins in-process, externals forked and waited. */
void execute_line(ShellPath *path, const CommandList *list);

#endif // EXECUTOR_H
