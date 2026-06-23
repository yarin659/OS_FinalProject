/*
 * =============================================================================
 * vertex_lock.c — מיפוי אבני דרך
 * =============================================================================
 *
 * Milestone 6 — סנכרון גישה לצמתים
 *   קטע: יצירת מנגנון נעילה בזיכרון משותף — מבטיח שרק נוסע אחד בכל קודקוד
 *   פונקציות:
 *     - vertex_locks_create()  → mmap(MAP_SHARED) להקצאת struct בזיכרון משותף,
 *                                יוצר scheduler_queue_t עם semaphores לכל קודקוד
 *     - vertex_locks_destroy() → scheduler_destroy() + munmap
 *     - vertex_lock_acquire()  → wrapper ל-scheduler_acquire() — חוסם עד שהתור מגיע
 *     - vertex_lock_release()  → wrapper ל-scheduler_release() — מעיר נוסע הבא
 *
 * Milestone 7 — אלגוריתמי תזמון
 *   קטע: vertex_locks_create() מקבל את סוג ה-scheduler (FCFS/SJF) ומעביר אותו לscheduler
 *   פונקציות:
 *     - vertex_locks_create()  → העברת enum scheduler_type לscheduler_create()
 *                                קובעת איזה אלגוריתם יעבוד בפועל
 * =============================================================================
 */
// הטמעת wrapper של נעילת קודקודים - ממשק דק סביב מטפל בתור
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

// הגדרת נעילות קודקודים בזיכרון משותף
struct vertex_locks_t *vertex_locks_create(int vertex_count, enum scheduler_type type) {
    // הקצאה בזיכרון משותף כדי שכל הילדים בפורק ניגשו לאותו locks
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
    // אתחול מטפל בתור עם המדיניות שצוינה (FCFS או SJF)
    vl->scheduler = scheduler_create(vertex_count, type);
    if (vl->scheduler == NULL) {
        perror("vertex_locks_create: scheduler_create");
        munmap(vl, sizeof(struct vertex_locks_t));
        return NULL;
    }
    return vl;
}

// ניקוי זיכרון משותף
void vertex_locks_destroy(struct vertex_locks_t *vl) {
    if (!vl) return;
    if (vl->scheduler) {
        scheduler_destroy(vl->scheduler);
    }
    munmap(vl, sizeof(struct vertex_locks_t));
}

// קבלת נעילה על קודקוד - חוסם עד שזה התור של הנוסע
void vertex_lock_acquire(struct vertex_locks_t *vl, int node, int traveler_idx, int burst_time) {
    scheduler_acquire(vl->scheduler, node, traveler_idx, burst_time);
}

// שחרור נעילה על קודקוד והעוררת הנוסע הבא
void vertex_lock_release(struct vertex_locks_t *vl, int node) {
    scheduler_release(vl->scheduler, node);
}
