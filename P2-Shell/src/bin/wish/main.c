#include <stdio.h>

enum { LINE_SIZE = 256 };

int main(void) {
    char line[LINE_SIZE];

    for (;;) {
        (void)fputs("wish> ", stdout);
        (void)fflush(stdout);
        if (fgets(line, sizeof line, stdin) == NULL) {
            break;
        }
    }
    return 0;
}
