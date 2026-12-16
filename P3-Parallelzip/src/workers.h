#ifndef WORKERS_H
#define WORKERS_H

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>

enum { WORKER_MAX = 32 };

/* Worker count: online CPUs, capped by jobs and WORKER_MAX. */
size_t worker_count(size_t jobs);

/* Slot lifecycle: free -> ready -> working -> done -> free. */
typedef enum WorkerState { WORKER_FREE = 0, WORKER_READY, WORKER_WORKING, WORKER_DONE } WorkerState;

typedef struct WorkerPool {
    void (*fn)(void *);
    void *jobs;
    size_t stride;
    size_t slots;
    pthread_t threads[WORKER_MAX];
    WorkerState state[WORKER_MAX];
    bool stop;
    pthread_mutex_t mutex;
    pthread_cond_t work_ready;
    pthread_cond_t work_done;
} WorkerPool;

/* Start `slots` workers over a jobs array (each entry stride bytes). */
bool pool_init(WorkerPool *pool, size_t slots, void *jobs, size_t stride, void (*fn)(void *));

/* Ring slot for job index: index % slots. */
void *pool_job(WorkerPool *pool, size_t index);

/* Queue a filled job for the workers. */
void pool_submit(WorkerPool *pool, size_t index);
/* Wait for job index to finish, then free its slot. */
void pool_wait(WorkerPool *pool, size_t index);

/* Drain/join all workers and destroy the sync objects. */
void pool_stop(WorkerPool *pool);

#endif // WORKERS_H
