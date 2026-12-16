#include "cli.h"
#include "codes.h"
#include "error.h"
#include "rle.h"
#include "workers.h"

#include <assert.h>
#include <common.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

typedef struct Job {
    unsigned char in[RLE_CHUNK_SIZE];
    size_t in_len;
    unsigned char out[RLE_CHUNK_SIZE * RLE_MAX_FACTOR];
    size_t out_len;
} Job;

typedef struct PzipState {
    Job *jobs;
    WorkerPool pool;
    RleWriter writer;
    size_t slots;
    size_t next_fill;
    size_t next_drain;
} PzipState;

static void encode_job(void *argument) {
    Job *job = argument;

    assert(job != NULL);
    assert(job->in_len <= (size_t)RLE_CHUNK_SIZE);
    job->out_len = rle_encode(job->in, job->in_len, job->out);
    assert(job->out_len <= sizeof job->out);
}

static void drain_one(PzipState *state) {
    size_t index = state->next_drain;
    Job *job = pool_job(&state->pool, index);

    pool_wait(&state->pool, index);
    if (!rle_writer_push(&state->writer, job->out, job->out_len)) {
        fatal_error("pzip", ERROR_WRITE, NULL);
    }
    state->next_drain++;
}

static void submit_chunk(PzipState *state, const unsigned char *data, size_t length) {
    size_t index;
    Job *job;

    if (state->next_fill - state->next_drain == state->slots) {
        drain_one(state);
    }
    index = state->next_fill;
    job = pool_job(&state->pool, index);
    (void)memcpy(job->in, data, length);
    job->in_len = length;
    pool_submit(&state->pool, index);
    state->next_fill++;
}

static void finish_pool(PzipState *state) {
    while (state->next_drain < state->next_fill) {
        drain_one(state);
    }
    pool_stop(&state->pool);
}

int main(int argc, char *argv[]) {
    Options opts = parse_cli(argc, argv, "pzip");
    PzipState state = {0};
    unsigned char input[RLE_CHUNK_SIZE];
    int output = STDOUT_FILENO;
    bool close_output = false;

    if (!output_is_stdout(opts.output)) {
        output = open(opts.output, O_WRONLY | O_CREAT | O_TRUNC, OUTPUT_MODE);
        if (output < 0) {
            fatal_error("pzip", ERROR_FILE_NOT_FOUND, opts.output);
        }
        close_output = true;
    }
    state.slots = worker_count(SIZE_MAX);
    state.jobs = malloc(state.slots * sizeof(Job));
    if (state.jobs == NULL) {
        fatal_error("pzip", ERROR_MEMORY_ALLOCATION, NULL);
    }
    if (!pool_init(&state.pool, state.slots, state.jobs, sizeof(Job), encode_job)) {
        fatal_error("pzip", ERROR_THREAD, NULL);
    }
    rle_writer_init(&state.writer, output);
    for (size_t index = 0; index < opts.count; index++) {
        int fd = open(opts.paths[index], O_RDONLY);

        if (fd < 0) {
            fatal_error("pzip", ERROR_FILE_NOT_FOUND, opts.paths[index]);
        }
        for (;;) {
            ssize_t length = read_chunk(fd, input, sizeof input);

            if (length < 0) {
                (void)close(fd);
                fatal_error("pzip", ERROR_READ, NULL);
            }
            if (length == 0) {
                break;
            }
            submit_chunk(&state, input, (size_t)length);
        }
        (void)close(fd);
    }
    finish_pool(&state);
    if (!rle_writer_finish(&state.writer)) {
        fatal_error("pzip", ERROR_WRITE, NULL);
    }
    free(state.jobs);
    if (close_output && close(output) != 0) {
        fatal_error("pzip", ERROR_WRITE, NULL);
    }
    return SUCCESS;
}
