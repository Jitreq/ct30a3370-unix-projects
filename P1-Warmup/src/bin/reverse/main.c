#include "cli.h"
#include "codes.h"
#include "error.h"
#include "stream.h"

#include <assert.h>
#include <common.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

enum { SPOOL_BLOCK_SIZE = 64 * 1024, OUTPUT_MODE = 0666 };

static bool same_output(const Options *opts) {
    assert(opts != NULL);
    assert(opts->output == NULL || opts->input != NULL);
    return opts->output != NULL && same_file_path(opts->input, opts->output);
}

static FILE *open_input(const Options *opts) {
    FILE *input = stdin;
    struct stat info;

    assert(opts != NULL);
    if (opts->input != NULL) {
        input = fopen(opts->input, "r");
        if (input == NULL) {
            fatal_open(opts->input);
        }
    }
    /* fopen succeeds on directories, but reading them fails. */
    if (fstat(fileno(input), &info) != 0 || S_ISDIR(info.st_mode)) {
        fatal_read();
    }
    return input;
}

static FILE *open_output(const Options *opts) {
    FILE *output;
    int fd;

    assert(opts != NULL);
    if (opts->output == NULL) {
        return stdout;
    }
    /* Open without truncating; preparation failures must preserve the old file. */
    fd = open(opts->output, O_WRONLY | O_CREAT, OUTPUT_MODE);
    if (fd < 0) {
        fatal_open(opts->output);
    }
    output = fdopen(fd, "w");
    if (output == NULL) {
        (void)close(fd);
        fatal_open(opts->output);
    }
    return output;
}

static void truncate_output(FILE *output) {
    struct stat info;

    assert(output != NULL);
    if (fstat(fileno(output), &info) != 0) {
        fatal_write();
    }
    if (S_ISREG(info.st_mode) && ftruncate(fileno(output), 0) != 0) {
        fatal_write();
    }
}

/* Pipes and terminals are spooled to an anonymous temp file first. */
static off_t prepare_input(FILE **input_ptr) {
    FILE *input;
    unsigned char copy[SPOOL_BLOCK_SIZE];
    FILE *spool;
    size_t count;
    off_t size;
    int first = EOF;
    bool have_first = false;

    assert(input_ptr != NULL);
    input = *input_ptr;
    assert(input != NULL);
    if (fseeko(input, 0, SEEK_END) == 0) {
        size = ftello(input);
        if (size < 0) {
            fatal_read();
        }
        if (size > 0) {
            return size;
        }
        /* Pseudo-files can report size 0 even when they contain data. */
        if (fseeko(input, 0, SEEK_SET) != 0) {
            fatal_read();
        }
        first = fgetc(input);
        if (first == EOF) {
            if (ferror(input)) {
                fatal_read();
            }
            return 0;
        }
        have_first = true;
    } else {
        /* The failed seek may have set stdio's error flag. */
        clearerr(input);
    }
    spool = tmpfile();
    if (spool == NULL) {
        fatal_temp();
    }
    if (have_first) {
        unsigned char byte = (unsigned char)first;

        if (fwrite(&byte, 1, 1, spool) != 1) {
            fatal_write();
        }
    }
    for (;;) {
        count = fread(copy, 1, sizeof copy, input);
        if (count == 0) {
            break;
        }
        if (fwrite(copy, 1, count, spool) != count) {
            fatal_write();
        }
        if (feof(input)) {
            break;
        }
    }
    if (ferror(input)) {
        fatal_read();
    }
    if (input != stdin && fclose(input) != 0) {
        fatal_read();
    }
    input = spool;
    if (fflush(spool) != 0 || fseeko(input, 0, SEEK_END) != 0) {
        fatal_read();
    }
    size = ftello(input);
    if (size < 0) {
        fatal_read();
    }
    *input_ptr = input;
    return size;
}

static void finish_stream(FILE *input, FILE *output) {
    assert(input != NULL);
    assert(output != NULL);
    if (fflush(output) != 0) {
        fatal_write();
    }
    if (input != stdin && fclose(input) != 0) {
        fatal_read();
    }
    if (output != stdout && fclose(output) != 0) {
        fatal_write();
    }
}

int main(int argc, char *argv[]) {
    Options opts = parse_cli(argc, argv, "reverse");
    FILE *input;
    FILE *output;
    off_t size;

    if (same_output(&opts)) {
        fatal_same_file();
    }
    input = open_input(&opts);
    output = open_output(&opts);
    size = prepare_input(&input);
    if (opts.output != NULL) {
        truncate_output(output);
    }
    reverse_stream(input, output, size);
    finish_stream(input, output);
    return SUCCESS;
}
