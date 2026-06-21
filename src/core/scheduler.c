#include <sys/mman.h>
#include <stdio.h>
#include <string.h>

#ifndef MAP_ANONYMOUS
#ifdef MAP_ANON
#define MAP_ANONYMOUS MAP_ANON
#else
#define MAP_ANONYMOUS 0x1000
#endif
#endif

#include "scheduler.h"

struct scheduler_queue_t *scheduler_create(int vertex_count, enum scheduler_type type) {
    struct scheduler_queue_t *sq = mmap(
        NULL, sizeof(struct scheduler_queue_t),
        PROT_READ | PROT_WRITE,
        MAP_SHARED | MAP_ANONYMOUS,
        -1, 0
    );
    if (sq == MAP_FAILED) {
        perror("scheduler_create: mmap");
        return NULL;
    }

    memset(sq, 0, sizeof(struct scheduler_queue_t));
    sq->count = vertex_count;
    sq->type = type;

    for (int i = 0; i < vertex_count; i++) {
        if (sem_init(&sq->semaphores[i], 1, 1) != 0) {
            perror("scheduler_create: sem_init (semaphore)");
            munmap(sq, sizeof(struct scheduler_queue_t));
            return NULL;
        }
        sq->queue_sizes[i] = 0;
    }

    if (sem_init(&sq->queue_lock, 1, 1) != 0) {
        perror("scheduler_create: sem_init (queue_lock)");
        munmap(sq, sizeof(struct scheduler_queue_t));
        return NULL;
    }

    return sq;
}

void scheduler_destroy(struct scheduler_queue_t *sq) {
    if (!sq) return;
    for (int i = 0; i < sq->count; i++) {
        sem_destroy(&sq->semaphores[i]);
    }
    sem_destroy(&sq->queue_lock);
    munmap(sq, sizeof(struct scheduler_queue_t));
}

static int find_next_traveler_fcfs(struct scheduler_queue_t *sq, int vertex) {
    if (sq->queue_sizes[vertex] == 0) {
        return -1;
    }
    int traveler = sq->traveler_queue[vertex * MAX_TRAVELERS];
    for (int i = 1; i < sq->queue_sizes[vertex]; i++) {
        sq->traveler_queue[vertex * MAX_TRAVELERS + i - 1] = sq->traveler_queue[vertex * MAX_TRAVELERS + i];
    }
    sq->queue_sizes[vertex]--;
    return traveler;
}

static int find_next_traveler_sjf(struct scheduler_queue_t *sq, int vertex) {
    if (sq->queue_sizes[vertex] == 0) {
        return -1;
    }

    int min_idx = 0;
    int min_burst = sq->burst_times[vertex * MAX_TRAVELERS + 0];

    for (int i = 1; i < sq->queue_sizes[vertex]; i++) {
        if (sq->burst_times[vertex * MAX_TRAVELERS + i] < min_burst) {
            min_burst = sq->burst_times[vertex * MAX_TRAVELERS + i];
            min_idx = i;
        }
    }

    int traveler = sq->traveler_queue[vertex * MAX_TRAVELERS + min_idx];

    for (int i = min_idx; i < sq->queue_sizes[vertex] - 1; i++) {
        sq->traveler_queue[vertex * MAX_TRAVELERS + i] = sq->traveler_queue[vertex * MAX_TRAVELERS + i + 1];
        sq->burst_times[vertex * MAX_TRAVELERS + i] = sq->burst_times[vertex * MAX_TRAVELERS + i + 1];
    }
    sq->queue_sizes[vertex]--;
    return traveler;
}

void scheduler_acquire(struct scheduler_queue_t *sq, int vertex, int traveler_idx, int burst_time) {
    sem_wait(&sq->queue_lock);
    int queue_pos = vertex * MAX_TRAVELERS + sq->queue_sizes[vertex];
    sq->traveler_queue[queue_pos] = traveler_idx;
    sq->burst_times[queue_pos] = burst_time;
    sq->queue_sizes[vertex]++;
    sem_post(&sq->queue_lock);

    sem_wait(&sq->semaphores[vertex]);
}

void scheduler_release(struct scheduler_queue_t *sq, int vertex) {
    sem_wait(&sq->queue_lock);

    int next_traveler = -1;
    if (sq->type == SCHEDULER_FCFS) {
        next_traveler = find_next_traveler_fcfs(sq, vertex);
    } else if (sq->type == SCHEDULER_SJF) {
        next_traveler = find_next_traveler_sjf(sq, vertex);
    }

    sem_post(&sq->queue_lock);

    if (next_traveler != -1) {
        sem_post(&sq->semaphores[vertex]);
    }
}

const char* scheduler_type_to_string(enum scheduler_type type) {
    switch (type) {
        case SCHEDULER_FCFS:
            return "FCFS";
        case SCHEDULER_SJF:
            return "SJF";
        default:
            return "UNKNOWN";
    }
}
