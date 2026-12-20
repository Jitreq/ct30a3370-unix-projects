/* pzip: run-length compress files through a worker pool. */
#include "cli.h"
#include "codes.h"
#include "error.h"
#include "rle.h"
#include "workers.h"

#include <assert.h>
#include <common.h>
#include <errno.h>
#include <fcntl.h>
#include <fts.h>
#include <signal.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

enum { FTS_ROOT_LEVEL = 0 };

/* One chunk plus its encoded output (worst case 5 bytes per byte). */
typedef struct Job {
    unsigned char in[RLE_CHUNK_SIZE];
    size_t in_len;
    unsigned char out[RLE_CHUNK_SIZE * RLE_MAX_FACTOR];
    size_t out_len;
} Job;

/* Ring of chunk slots; next_fill/next_drain are stream indexes. */
typedef struct PzipState {
    Job *jobs;
    WorkerPool pool;
    RleWriter writer;
    size_t slots;
    size_t next_fill;
    size_t next_drain;
    ErrorCode error;
    const char *error_detail;
} PzipState;

typedef void (*VisitFn)(const char *path, void *context);

static void encode_job(void *argument) {
    Job *job = argument;

    assert(job != NULL);
    assert(job->in_len <= (size_t)RLE_CHUNK_SIZE);
    job->out_len = rle_encode(job->in, job->in_len, job->out);
    assert(job->out_len <= sizeof job->out);
}

/* Wait for the oldest encoded chunk, merge it, advance the drain index. */
static bool drain_one(PzipState *state) {
    size_t index;
    Job *job;

    assert(state != NULL);
    assert(state->next_drain < state->next_fill);
    index = state->next_drain;
    job = pool_job(&state->pool, index);
    pool_wait(&state->pool, index);
    if (!rle_writer_push(&state->writer, job->out, job->out_len)) {
        state->error = ERROR_WRITE;
        state->error_detail = NULL;
        return false;
    }
    state->next_drain++;
    return true;
}

/* Fill a free slot; if the ring is full, drain one first. */
static bool submit_chunk(PzipState *state, const unsigned char *data, size_t length) {
    Job *job;
    size_t index;

    assert(state != NULL);
    assert(data != NULL);
    assert(length > 0 && length <= (size_t)RLE_CHUNK_SIZE);
    /* Ring full: drain the oldest slot before reusing it. */
    if (state->next_fill - state->next_drain == state->slots && !drain_one(state)) {
        return false;
    }
    assert(state->next_fill - state->next_drain < state->slots);
    index = state->next_fill;
    job = pool_job(&state->pool, index);
    (void)memcpy(job->in, data, length);
    job->in_len = length;
    pool_submit(&state->pool, index);
    state->next_fill++;
    return true;
}

/* Drain remaining chunks and join the workers. */
static bool finish_pool(PzipState *state) {
    assert(state != NULL);
    while (state->next_drain < state->next_fill) {
        if (!drain_one(state)) {
            return false;
        }
    }
    pool_stop(&state->pool);
    return true;
}

static int compare_names(const FTSENT **first, const FTSENT **second) {
    return strcmp((*first)->fts_name, (*second)->fts_name);
}

/* fts gives sorted recursion; hidden entries and symlinks are skipped. */
static bool walk_directory(char *path, VisitFn visit, void *context) {
    char *paths[2] = {path, NULL};
    FTS *tree = fts_open(paths, FTS_PHYSICAL | FTS_NOCHDIR | FTS_COMFOLLOW, compare_names);
    FTSENT *entry;
    bool ok = true;

    if (tree == NULL) {
        return false;
    }
    for (;;) {
        errno = 0;
        entry = fts_read(tree);
        if (entry == NULL) {
            if (errno != 0) {
                ok = false;
            }
            break;
        }
        if (entry->fts_info == FTS_DNR || entry->fts_info == FTS_ERR || entry->fts_info == FTS_NS) {
            ok = false;
            break;
        }
        if (entry->fts_level == FTS_ROOT_LEVEL) {
            continue;
        }
        /* Skip hidden entries; hidden directories need FTS_SKIP to stop descent. */
        if (entry->fts_name[0] == '.') {
            if (entry->fts_info == FTS_D) {
                (void)fts_set(tree, entry, FTS_SKIP);
            }
            continue;
        }
        if (entry->fts_info == FTS_F) {
            visit(entry->fts_path, context);
        } else if (entry->fts_info != FTS_D && entry->fts_info != FTS_DP &&
                   entry->fts_info != FTS_SL && entry->fts_info != FTS_SLNONE) {
            /* Directories are traversed; symlinks are skipped. */
            ok = false;
            break;
        }
    }
    (void)fts_close(tree);
    return ok;
}

/* Walk arguments in order; directories expand sorted via fts. */
static bool walk_inputs(const Options *opts, VisitFn visit, void *context) {
    for (size_t i = 0; i < opts->count; i++) {
        struct stat info;

        /* Directories expand sorted; explicit files are visited as-is. */
        if (stat(opts->paths[i], &info) == 0 && S_ISDIR(info.st_mode)) {
            if (!walk_directory(opts->paths[i], visit, context)) {
                return false;
            }
        } else {
            visit(opts->paths[i], context);
        }
    }
    return true;
}

typedef struct PzipInput {
    char *path;
    dev_t dev;
    ino_t ino;
} PzipInput;

typedef struct InputList {
    PzipInput *entries;
    size_t count;
    size_t capacity;
} InputList;

typedef struct ValidateContext {
    bool check_same;
    struct stat output_stat;
    InputList *inputs;
} ValidateContext;

/* Copy one validated input path and its identity into the ordered list. */
static void append_input(InputList *list, const char *path, const struct stat *info) {
    size_t length;
    char *copy;

    assert(list != NULL);
    assert(path != NULL);
    assert(info != NULL);
    if (list->count == list->capacity) {
        size_t capacity = list->capacity == 0 ? 16 : list->capacity * 2;
        PzipInput *entries = realloc(list->entries, capacity * sizeof *entries);

        if (entries == NULL) {
            fatal_error("pzip", ERROR_MEMORY_ALLOCATION, NULL);
        }
        list->entries = entries;
        list->capacity = capacity;
    }
    length = strlen(path) + 1;
    copy = malloc(length);
    if (copy == NULL) {
        fatal_error("pzip", ERROR_MEMORY_ALLOCATION, NULL);
    }
    (void)memcpy(copy, path, length);
    list->entries[list->count].path = copy;
    list->entries[list->count].dev = info->st_dev;
    list->entries[list->count].ino = info->st_ino;
    list->count++;
}

static void free_inputs(InputList *list) {
    assert(list != NULL);
    for (size_t i = 0; i < list->count; i++) {
        free(list->entries[i].path);
    }
    free(list->entries);
    list->entries = NULL;
    list->count = 0;
    list->capacity = 0;
}

/* Check every regular file before output is opened/truncated. */
static void validate_visit(const char *path, void *context) {
    ValidateContext *check = context;
    struct stat info;
    int fd;

    assert(check != NULL);
    assert(check->inputs != NULL);
    fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        fatal_error("pzip", ERROR_FILE_NOT_FOUND, path);
    }
    if (fstat(fd, &info) != 0 || !S_ISREG(info.st_mode)) {
        (void)close(fd);
        fatal_error("pzip", ERROR_READ, NULL);
    }
    (void)close(fd);
    if (check->check_same && info.st_dev == check->output_stat.st_dev &&
        info.st_ino == check->output_stat.st_ino) {
        fatal_error("pzip", ERROR_SAME_FILE, NULL);
    }
    append_input(check->inputs, path, &info);
}

/* Read a validated file in 64 KiB chunks and feed the worker ring. */
static bool encode_input(const PzipInput *input, PzipState *state) {
    unsigned char buffer[RLE_CHUNK_SIZE];
    struct stat info;
    int fd = open(input->path, O_RDONLY | O_NONBLOCK);

    assert(input != NULL);
    assert(state != NULL);
    if (fd < 0) {
        state->error = ERROR_FILE_NOT_FOUND;
        state->error_detail = input->path;
        return false;
    }
    if (fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) || info.st_dev != input->dev ||
        info.st_ino != input->ino) {
        (void)close(fd);
        state->error = ERROR_READ;
        state->error_detail = NULL;
        return false;
    }
    for (;;) {
        ssize_t length = read_chunk(fd, buffer, sizeof buffer);

        if (length < 0) {
            (void)close(fd);
            state->error = ERROR_READ;
            state->error_detail = NULL;
            return false;
        }
        if (length == 0) {
            break;
        }
        if (!submit_chunk(state, buffer, (size_t)length)) {
            (void)close(fd);
            return false;
        }
    }
    (void)close(fd);
    return true;
}

int main(int argc, char *argv[]) {
    Options opts;
    InputList inputs = {0};
    ValidateContext check = {false, {0}, &inputs};
    PzipState state = {0};
    int output = STDOUT_FILENO;
    bool close_output = false;
    bool stdout_output;

    (void)signal(SIGPIPE, SIG_IGN);
    opts = parse_cli(argc, argv, "pzip");
    stdout_output = output_is_stdout(opts.output);

    /* Check all inputs before opening/truncating the output. */
    if (!stdout_output && stat(opts.output, &check.output_stat) == 0) {
        check.check_same = true;
    }
    if (!walk_inputs(&opts, validate_visit, &check)) {
        fatal_error("pzip", ERROR_READ, NULL);
    }
    if (!stdout_output) {
        output = open(opts.output, O_WRONLY | O_CREAT | O_TRUNC, OUTPUT_MODE);
        if (output < 0) {
            fatal_error("pzip", ERROR_FILE_NOT_FOUND, opts.output);
        }
        close_output = true;
    }

    /* One slot per worker. */
    state.slots = worker_count(SIZE_MAX);
    state.jobs = malloc(state.slots * sizeof(Job));
    if (state.jobs == NULL) {
        free_inputs(&inputs);
        if (close_output) {
            (void)close(output);
        }
        fatal_error("pzip", ERROR_MEMORY_ALLOCATION, NULL);
    }

    {
        ErrorCode error = SUCCESS;
        const char *detail = NULL;
        char detail_buffer[4096];

        if (!pool_init(&state.pool, state.slots, state.jobs, sizeof(Job), encode_job)) {
            error = ERROR_THREAD;
        } else {
            bool pool_stopped = false;

            rle_writer_init(&state.writer, output);
            for (size_t i = 0; i < inputs.count; i++) {
                if (!encode_input(&inputs.entries[i], &state)) {
                    error = state.error;
                    detail = state.error_detail;
                    break;
                }
            }
            if (error == SUCCESS) {
                if (finish_pool(&state)) {
                    pool_stopped = true;
                } else {
                    error = state.error;
                    detail = state.error_detail;
                }
            }
            if (!pool_stopped) {
                pool_stop(&state.pool);
            }
            if (error == SUCCESS && !rle_writer_finish(&state.writer)) {
                error = ERROR_WRITE;
            }
        }
        if (detail != NULL) {
            (void)snprintf(detail_buffer, sizeof detail_buffer, "%s", detail);
            detail = detail_buffer;
        }
        free(state.jobs);
        free_inputs(&inputs);
        if (close_output && close(output) != 0 && error == SUCCESS) {
            error = ERROR_WRITE;
            detail = NULL;
        }
        if (error != SUCCESS) {
            fatal_error("pzip", error, detail);
        }
    }
    return SUCCESS;
}
