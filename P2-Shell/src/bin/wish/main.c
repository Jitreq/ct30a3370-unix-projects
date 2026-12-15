#include "codes.h"
#include "error.h"

#include <stdio.h>

enum { LINE_SIZE = 256 };

int main(void) {
    char line[LINE_SIZE];

    for (;;) {
        (void)fputs("wish> ", stdout);
        (void)fflush(stdout);
        if (fgets(line, sizeof line, stdin) == NULL) {
            if (ferror(stdin)) {
                error_report(ERR_READ, NULL);
                return ERROR_IO;
            }
            break;
        }
    }
    return SUCCESS;
}
