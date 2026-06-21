#ifndef OSFINALPROJECT_SCHEDULER_H
#define OSFINALPROJECT_SCHEDULER_H

#include <semaphore.h>
#include <sys/mman.h>
#include "config.h"

enum scheduler_type {
    SCHEDULER_FCFS,
    SCHEDULER_SJF
};

struct scheduler_queue_t {
    int traveler_queue[MAX_TRAVELERS];
    int burst_times[MAX_TRAVELERS];
    int queue_sizes[MAX_VERTICES];
    enum scheduler_type type;
    sem_t semaphores[MAX_VERTICES];
    sem_t queue_lock;
    int count;
};

struct scheduler_queue_t *scheduler_create(int vertex_count, enum scheduler_type type);
void scheduler_destroy(struct scheduler_queue_t *sq);

void scheduler_acquire(struct scheduler_queue_t *sq, int vertex, int traveler_idx, int burst_time);
void scheduler_release(struct scheduler_queue_t *sq, int vertex);

const char* scheduler_type_to_string(enum scheduler_type type);

#endif /* OSFINALPROJECT_SCHEDULER_H */
