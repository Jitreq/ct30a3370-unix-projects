#include "cli.h"
#include "codes.h"
#include "error.h"
#include "stream.h"

#include <assert.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>

enum { SPOOL_BLOCK_SIZE = 64 * 1024 };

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
        if (input != stdin) {
            (void)fclose(input);
        }
        fatal_read();
    }
    return input;
}

static FILE *open_output(const Options *opts) {
    FILE *output;

    assert(opts != NULL);
    if (opts->output == NULL) {
        return stdout;
    }
    output = fopen(opts->output, "w");
    if (output == NULL) {
        fatal_open(opts->output);
    }
    return output;
}

/* Pipes and terminals are spooled to an anonymous temp file first. */
static off_t prepare_input(FILE **input_ptr) {
    FILE *input;
    unsigned char copy[SPOOL_BLOCK_SIZE];
    FILE *spool;
    size_t count;
    off_t size;

    assert(input_ptr != NULL);
    input = *input_ptr;
    assert(input != NULL);
    size = fseeko(input, 0, SEEK_END) == 0 ? ftello(input) : -1;
    if (size >= 0) {
        return size;
    }
    /* The failed seek may have set stdio's error flag. */
    clearerr(input);
    spool = tmpfile();
    if (spool == NULL) {
        fatal_temp();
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
    if (input != stdin) {
        (void)fclose(input);
    }
    input = spool;
    if (fseeko(input, 0, SEEK_END) != 0) {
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
    if (input != stdin) {
        (void)fclose(input);
    }
    if (output != stdout) {
        (void)fclose(output);
    }
}

int main(int argc, char *argv[]) {
    Options opts = parse_cli(argc, argv, "reverse");
    FILE *input;
    FILE *output;
    struct stat input_info;
    struct stat output_info;
    off_t size;

    input = open_input(&opts);
    if (opts.output != NULL) {
        if (opts.input != NULL && stat(opts.input, &input_info) == 0 &&
            stat(opts.output, &output_info) == 0 && input_info.st_dev == output_info.st_dev &&
            input_info.st_ino == output_info.st_ino) {
            (void)fclose(input);
            fatal_same_file();
        }
    }
    output = open_output(&opts);
    size = prepare_input(&input);
    reverse_stream(input, output, size);
    finish_stream(input, output);
    return SUCCESS;
}
