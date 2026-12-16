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
