#ifndef OSFINALPROJECT_VERTEX_LOCK_H
#define OSFINALPROJECT_VERTEX_LOCK_H

#include <semaphore.h>
#include "config.h"
#include "scheduler.h"

struct vertex_locks_t {
    struct scheduler_queue_t *scheduler;
    int   count;
};

struct vertex_locks_t *vertex_locks_create(int vertex_count, enum scheduler_type type);
void vertex_locks_destroy(struct vertex_locks_t *vl);

void vertex_lock_acquire(struct vertex_locks_t *vl, int node, int traveler_idx, int burst_time);
void vertex_lock_release(struct vertex_locks_t *vl, int node);

#endif /* OSFINALPROJECT_VERTEX_LOCK_H */
