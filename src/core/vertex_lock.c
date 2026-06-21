#include <sys/mman.h>
#include <stdio.h>

#ifndef MAP_ANONYMOUS
#ifdef MAP_ANON
#define MAP_ANONYMOUS MAP_ANON
#else
#define MAP_ANONYMOUS 0x1000
#endif
#endif

#include "vertex_lock.h"

struct vertex_locks_t *vertex_locks_create(int vertex_count, enum scheduler_type type) {
    struct vertex_locks_t *vl = mmap(
        NULL, sizeof(struct vertex_locks_t),
        PROT_READ | PROT_WRITE,
        MAP_SHARED | MAP_ANONYMOUS,
        -1, 0
    );
    if (vl == MAP_FAILED) {
        perror("vertex_locks_create: mmap");
        return NULL;
    }

    vl->count = vertex_count;
    vl->scheduler = scheduler_create(vertex_count, type);
    if (vl->scheduler == NULL) {
        perror("vertex_locks_create: scheduler_create");
        munmap(vl, sizeof(struct vertex_locks_t));
        return NULL;
    }
    return vl;
}

void vertex_locks_destroy(struct vertex_locks_t *vl) {
    if (!vl) return;
    if (vl->scheduler) {
        scheduler_destroy(vl->scheduler);
    }
    munmap(vl, sizeof(struct vertex_locks_t));
}

void vertex_lock_acquire(struct vertex_locks_t *vl, int node, int traveler_idx, int burst_time) {
    scheduler_acquire(vl->scheduler, node, traveler_idx, burst_time);
}

void vertex_lock_release(struct vertex_locks_t *vl, int node) {
    scheduler_release(vl->scheduler, node);
}
