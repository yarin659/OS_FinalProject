// Milestone 6: struct vertex_locks_t, vertex_locks_create() (mmap shared), vertex_locks_destroy(), vertex_lock_acquire(), vertex_lock_release()
// Milestone 7: vertex_locks_create() מקבל enum scheduler_type ומעביר לscheduler_create() — קובע FCFS/SJF
// wrapper של נעילת קודקודים - ממשק פשוט לתהליכי נוסעים להכנס/לצאת מקודקודים
// משולב לmultiplexer עם scheduler לקוד תיאום
#ifndef OSFINALPROJECT_VERTEX_LOCK_H
#define OSFINALPROJECT_VERTEX_LOCK_H

#include <semaphore.h>
#include "config.h"
#include "scheduler.h"

// wrapper סביב מטפל בתור - מספק ממשק נעילה/בטול-נעילה נקי לקודקודים
struct vertex_locks_t {
    struct scheduler_queue_t *scheduler;  // מטפל בתור בסיס עם תורים וsemaphores
    int count;                            // מספר קודקודים
};

// יצירת מבנה נעילת קודקודים עם סוג מטפל בתור שצוין
struct vertex_locks_t *vertex_locks_create(int vertex_count, enum scheduler_type type);
// הריסת נעילות קודקודים וניקוי מטפל בתור
void vertex_locks_destroy(struct vertex_locks_t *vl);

// ניסיון להכנס לקודקוד - חוסם עד שזה התור שלנו
void vertex_lock_acquire(struct vertex_locks_t *vl, int node, int traveler_idx, int burst_time);
// יציאה מקודקוד ואפשרות לנוסע הבא להכנס
void vertex_lock_release(struct vertex_locks_t *vl, int node);

#endif /* OSFINALPROJECT_VERTEX_LOCK_H */
