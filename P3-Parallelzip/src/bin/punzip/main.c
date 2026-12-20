/* punzip: decode run-length compressed archives, in parallel when possible. */
#include "cli.h"
#include "codes.h"
#include "error.h"
#include "rle.h"
#include "workers.h"

#include <assert.h>
#include <common.h>
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

enum { RLE_READ_CHUNK = RLE_CHUNK_SIZE / RLE_RUN_SIZE * RLE_RUN_SIZE };
_Static_assert(RLE_READ_CHUNK % RLE_RUN_SIZE == 0, "read chunks must align to records");

/* Compressed chunk plus where its decoded bytes belong. */
typedef struct PunzipJob {
    unsigned char in[RLE_READ_CHUNK];
    size_t length;
    off_t offset;
    int fd;
    bool ok;
} PunzipJob;

/* Identity of an input archive captured during validation. */
typedef struct ArchiveInput {
    dev_t dev;
    ino_t ino;
} ArchiveInput;

/* Recheck an opened archive against its validated identity and alignment. */
static ErrorCode check_archive(int fd, const ArchiveInput *input) {
    struct stat info;

    if (fstat(fd, &info) != 0) {
        return ERROR_READ;
    }
    if (!S_ISREG(info.st_mode) || info.st_dev != input->dev || info.st_ino != input->ino ||
        info.st_size < 0) {
        return ERROR_READ;
    }
    if (info.st_size % RLE_RUN_SIZE != 0) {
        return ERROR_FORMAT;
    }
    return SUCCESS;
}

/* pwrite needs a non-append regular file; everything else streams in order. */
static bool output_seekable(int fd) {
    struct stat info;
    int flags;

    if (fstat(fd, &info) != 0 || !S_ISREG(info.st_mode)) {
        return false;
    }
    flags = fcntl(fd, F_GETFL);
    return flags >= 0 && ((unsigned)flags & (unsigned)O_APPEND) == 0;
}

/* Pipe/append path: decode chunks in order with write(). */
static ErrorCode decode_sequential(const Options *opts, const ArchiveInput *inputs, int output,
                                   const char **detail) {
    unsigned char buffer[RLE_READ_CHUNK];
    uint64_t total = 0;

    for (size_t i = 0; i < opts->count; i++) {
        ErrorCode status;
        int fd = open(opts->paths[i], O_RDONLY | O_NONBLOCK);

        if (fd < 0) {
            *detail = opts->paths[i];
            return ERROR_FILE_NOT_FOUND;
        }
        status = check_archive(fd, &inputs[i]);
        if (status != SUCCESS) {
            (void)close(fd);
            return status;
        }
        for (;;) {
            uint64_t added;
            ssize_t got = read_chunk(fd, buffer, sizeof buffer);

            if (got < 0) {
                (void)close(fd);
                return ERROR_READ;
            }
            if (got == 0) {
                break;
            }
            /* Chunks must end on record boundaries to decode independently. */
            if ((size_t)got % RLE_RUN_SIZE != 0 || !rle_count(buffer, (size_t)got, &added) ||
                added > (uint64_t)INT64_MAX - total) {
                (void)close(fd);
                return ERROR_FORMAT;
            }
            total += added;
            if (!rle_decode(buffer, (size_t)got, (RleTarget){output, RLE_SEQUENTIAL_OFFSET})) {
                (void)close(fd);
                return ERROR_WRITE;
            }
        }
        (void)close(fd);
    }
    return SUCCESS;
}

static void decode_job(void *argument) {
    PunzipJob *job = argument;

    assert(job != NULL);
    assert(job->length > 0 && job->length <= sizeof job->in);
    assert(job->length % RLE_RUN_SIZE == 0);
    assert(job->offset >= 0);
    assert(job->fd >= 0);
    job->ok = rle_decode(job->in, job->length, (RleTarget){job->fd, job->offset});
}

/* Wait for one chunk and check the worker write result. */
static bool drain_one(WorkerPool *pool, size_t index) {
    PunzipJob *job = pool_job(pool, index);

    pool_wait(pool, index);
    return job->ok;
}

/* Regular-file path: running counts give each chunk its pwrite offset. */
static ErrorCode decode_parallel(const Options *opts, const ArchiveInput *inputs, int output,
                                 const char **detail) {
    WorkerPool pool;
    size_t slots = worker_count(SIZE_MAX);
    PunzipJob *jobs = malloc(slots * sizeof(PunzipJob));
    size_t next_fill = 0;
    size_t next_drain = 0;
    uint64_t total = 0;
    ErrorCode error;
    int fd = -1;

    if (jobs == NULL) {
        return ERROR_MEMORY_ALLOCATION;
    }
    if (!pool_init(&pool, slots, jobs, sizeof(PunzipJob), decode_job)) {
        free(jobs);
        return ERROR_THREAD;
    }
    for (size_t i = 0; i < opts->count; i++) {
        ErrorCode status;
        fd = open(opts->paths[i], O_RDONLY | O_NONBLOCK);

        if (fd < 0) {
            *detail = opts->paths[i];
            error = ERROR_FILE_NOT_FOUND;
            goto fail;
        }
        status = check_archive(fd, &inputs[i]);
        if (status != SUCCESS) {
            error = status;
            goto fail;
        }
        for (;;) {
            PunzipJob *job;
            ssize_t got;
            uint64_t added;

            assert(next_fill - next_drain <= slots);
            /* Ring full: wait for the oldest chunk before reusing its slot. */
            if (next_fill - next_drain == slots) {
                if (!drain_one(&pool, next_drain)) {
                    error = ERROR_WRITE;
                    goto fail;
                }
                next_drain++;
            }
            job = pool_job(&pool, next_fill);
            got = read_chunk(fd, job->in, sizeof job->in);
            if (got < 0) {
                error = ERROR_READ;
                goto fail;
            }
            if (got == 0) {
                break;
            }
            /* Need aligned records and a running offset that still fits off_t. */
            if ((size_t)got % RLE_RUN_SIZE != 0 || !rle_count(job->in, (size_t)got, &added) ||
                added > (uint64_t)INT64_MAX - total) {
                error = ERROR_FORMAT;
                goto fail;
            }
            job->length = (size_t)got;
            job->offset = (off_t)total;
            job->fd = output;
            total += added;
            pool_submit(&pool, next_fill);
            next_fill++;
        }
        (void)close(fd);
        fd = -1;
    }
    /* Drain the tail before stopping workers. */
    while (next_drain < next_fill) {
        if (!drain_one(&pool, next_drain)) {
            error = ERROR_WRITE;
            goto fail;
        }
        next_drain++;
    }
    pool_stop(&pool);
    /* Out-of-order pwrite can extend the file; clip it to the exact length. */
    if (ftruncate(output, (off_t)total) != 0) {
        free(jobs);
        return ERROR_WRITE;
    }
    free(jobs);
    return SUCCESS;

fail:
    if (fd >= 0) {
        (void)close(fd);
    }
    pool_stop(&pool);
    free(jobs);
    return error;
}

/* Validate regular file and record alignment, saving its identity. */
static ErrorCode validate_input(const char *path, ArchiveInput *input, const char **detail) {
    struct stat info;
    int fd = open(path, O_RDONLY | O_NONBLOCK);

    if (fd < 0) {
        *detail = path;
        return ERROR_FILE_NOT_FOUND;
    }
    /* Archives must be regular files made of whole records. */
    if (fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) || info.st_size < 0) {
        (void)close(fd);
        return ERROR_READ;
    }
    if (info.st_size % RLE_RUN_SIZE != 0) {
        (void)close(fd);
        return ERROR_FORMAT;
    }
    input->dev = info.st_dev;
    input->ino = info.st_ino;
    (void)close(fd);
    return SUCCESS;
}

int main(int argc, char *argv[]) {
    Options opts;
    ArchiveInput *inputs;
    const char *detail = NULL;
    ErrorCode error = SUCCESS;
    int output = STDOUT_FILENO;
    bool close_output = false;
    bool stdout_output;

    (void)signal(SIGPIPE, SIG_IGN);
    opts = parse_cli(argc, argv, "punzip");
    stdout_output = output_is_stdout(opts.output);

    /* Refuse -o equal to an input before truncating anything. */
    if (!stdout_output) {
        for (size_t i = 0; i < opts.count; i++) {
            if (same_file_path(opts.output, opts.paths[i])) {
                fatal_error("punzip", ERROR_SAME_FILE, NULL);
            }
        }
    }
    inputs = calloc(opts.count, sizeof *inputs);
    if (inputs == NULL) {
        fatal_error("punzip", ERROR_MEMORY_ALLOCATION, NULL);
    }
    /* Validate every archive before creating/truncating the output. */
    for (size_t i = 0; i < opts.count; i++) {
        error = validate_input(opts.paths[i], &inputs[i], &detail);
        if (error != SUCCESS) {
            free(inputs);
            fatal_error("punzip", error, detail);
        }
    }
    if (!stdout_output) {
        output = open(opts.output, O_WRONLY | O_CREAT | O_TRUNC, OUTPUT_MODE);
        if (output < 0) {
            free(inputs);
            fatal_error("punzip", ERROR_FILE_NOT_FOUND, opts.output);
        }
        close_output = true;
    }

    /* Parallel pwrite only works for seekable regular files. */
    if (output_seekable(output)) {
        error = decode_parallel(&opts, inputs, output, &detail);
    } else {
        error = decode_sequential(&opts, inputs, output, &detail);
    }
    free(inputs);
    if (close_output && close(output) != 0 && error == SUCCESS) {
        error = ERROR_WRITE;
        detail = NULL;
    }
    if (error != SUCCESS) {
        fatal_error("punzip", error, detail);
    }
    return SUCCESS;
}
