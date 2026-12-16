/* Worker pool for pzip and punzip; slots are submitted and drained in order. */
#include "workers.h"

#include <assert.h>
#include <pthread.h>
#include <stddef.h>
#include <unistd.h>

size_t worker_count(size_t jobs) {
    long online = sysconf(_SC_NPROCESSORS_ONLN);
    size_t count = online > 0 ? (size_t)online : 1;

    if (count > (size_t)WORKER_MAX) {
        count = (size_t)WORKER_MAX;
    }
    if (count > jobs) {
        count = jobs;
    }
    return count == 0 ? 1 : count;
}

/* Wait for work or stop; jobs are run by the worker loop. */
static void *worker_main(void *argument) {
    WorkerPool *pool = argument;

    pthread_mutex_lock(&pool->mutex);
    while (!pool->stop) {
        pthread_cond_wait(&pool->work_ready, &pool->mutex);
    }
    pthread_mutex_unlock(&pool->mutex);
    return NULL;
}

bool pool_init(WorkerPool *pool, size_t slots, void *jobs, size_t stride, void (*fn)(void *)) {
    assert(pool != NULL);
    assert(jobs != NULL);
    assert(stride > 0);
    assert(fn != NULL);
    if (slots == 0 || slots > WORKER_MAX) {
        return false;
    }
    pool->fn = fn;
    pool->jobs = jobs;
    pool->stride = stride;
    pool->slots = slots;
    pool->stop = false;
    for (size_t i = 0; i < WORKER_MAX; i++) {
        pool->state[i] = WORKER_FREE;
    }
    if (pthread_mutex_init(&pool->mutex, NULL) != 0) {
        return false;
    }
    if (pthread_cond_init(&pool->work_ready, NULL) != 0) {
        return false;
    }
    if (pthread_cond_init(&pool->work_done, NULL) != 0) {
        return false;
    }
    for (size_t i = 0; i < slots; i++) {
        if (pthread_create(&pool->threads[i], NULL, worker_main, pool) != 0) {
            return false;
        }
    }
    return true;
}

void pool_stop(WorkerPool *pool) {
    assert(pool != NULL);
    pthread_mutex_lock(&pool->mutex);
    pool->stop = true;
    pthread_cond_broadcast(&pool->work_ready);
    pthread_mutex_unlock(&pool->mutex);
    for (size_t i = 0; i < pool->slots; i++) {
        (void)pthread_join(pool->threads[i], NULL);
    }
    (void)pthread_cond_destroy(&pool->work_done);
    (void)pthread_cond_destroy(&pool->work_ready);
    (void)pthread_mutex_destroy(&pool->mutex);
}
