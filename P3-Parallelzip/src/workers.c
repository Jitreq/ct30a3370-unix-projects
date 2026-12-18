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

/* Take the first ready slot, run its job without the lock, mark it done. */
static void *worker_main(void *argument) {
    WorkerPool *pool = argument;

    pthread_mutex_lock(&pool->mutex);
    for (;;) {
        /* Find a ready slot under the lock; WORKER_MAX means none. */
        size_t found = WORKER_MAX;

        for (size_t i = 0; i < pool->slots; i++) {
            if (pool->state[i] == WORKER_READY) {
                found = i;
                pool->state[i] = WORKER_WORKING;
                break;
            }
        }
        if (found == WORKER_MAX) {
            if (pool->stop) {
                pthread_mutex_unlock(&pool->mutex);
                break;
            }
            pthread_cond_wait(&pool->work_ready, &pool->mutex);
            continue;
        }
        /* Run the job unlocked so workers overlap. */
        pthread_mutex_unlock(&pool->mutex);
        pool->fn((char *)pool->jobs + found * pool->stride);
        pthread_mutex_lock(&pool->mutex);
        /* Mark done and wake the main thread waiting in pool_wait(). */
        pool->state[found] = WORKER_DONE;
        pthread_cond_broadcast(&pool->work_done);
    }
    return NULL;
}

/* pthread_* return 0 on success or a positive error number, not a bool. */
bool pool_init(WorkerPool *pool, size_t slots, void *jobs, size_t stride, void (*fn)(void *)) {
    size_t created = 0;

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
        (void)pthread_mutex_destroy(&pool->mutex);
        return false;
    }
    if (pthread_cond_init(&pool->work_done, NULL) != 0) {
        (void)pthread_cond_destroy(&pool->work_ready);
        (void)pthread_mutex_destroy(&pool->mutex);
        return false;
    }
    for (size_t i = 0; i < slots; i++) {
        if (pthread_create(&pool->threads[i], NULL, worker_main, pool) != 0) {
            break;
        }
        created++;
    }
    /* Partial creation: stop the threads that exist and undo sync setup. */
    if (created != slots) {
        pthread_mutex_lock(&pool->mutex);
        pool->stop = true;
        pthread_cond_broadcast(&pool->work_ready);
        pthread_mutex_unlock(&pool->mutex);
        for (size_t i = 0; i < created; i++) {
            (void)pthread_join(pool->threads[i], NULL);
        }
        (void)pthread_cond_destroy(&pool->work_done);
        (void)pthread_cond_destroy(&pool->work_ready);
        (void)pthread_mutex_destroy(&pool->mutex);
        return false;
    }
    return true;
}

void *pool_job(WorkerPool *pool, size_t index) {
    assert(pool != NULL);
    assert(pool->slots > 0);
    assert(pool->jobs != NULL);
    return (char *)pool->jobs + (index % pool->slots) * pool->stride;
}

void pool_submit(WorkerPool *pool, size_t index) {
    assert(pool != NULL);
    assert(pool->slots > 0 && pool->slots <= (size_t)WORKER_MAX);
    pthread_mutex_lock(&pool->mutex);
    /* Mark ready and poke one sleeping worker. */
    assert(pool->state[index % pool->slots] == WORKER_FREE);
    pool->state[index % pool->slots] = WORKER_READY;
    pthread_cond_signal(&pool->work_ready);
    pthread_mutex_unlock(&pool->mutex);
}

void pool_wait(WorkerPool *pool, size_t index) {
    size_t slot;

    assert(pool != NULL);
    assert(pool->slots > 0);
    slot = index % pool->slots;
    pthread_mutex_lock(&pool->mutex);
    assert(pool->state[slot] != WORKER_FREE);
    /* Block until this slot is done, then hand it back as free. */
    while (pool->state[slot] != WORKER_DONE) {
        pthread_cond_wait(&pool->work_done, &pool->mutex);
    }
    pool->state[slot] = WORKER_FREE;
    pthread_mutex_unlock(&pool->mutex);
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
