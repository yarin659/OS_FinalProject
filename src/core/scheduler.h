// Milestone 6: enum scheduler_type, struct scheduler_queue_t (semaphores בזיכרון משותף), scheduler_create/destroy/acquire/release()
// Milestone 7: find_next_traveler_fcfs() ו-find_next_traveler_sjf() — האלגוריתמים; scheduler_type_to_string() לתצוגה ב-GUI
// מטפל בתור - מנהל גישה לקודקודים משותפים בעזרת semaphores
// מיישם שני אלגוריתמים: FCFS (סדר הגיוני) ו-SJF (מזעור זמן המתנה)
#ifndef OSFINALPROJECT_SCHEDULER_H
#define OSFINALPROJECT_SCHEDULER_H

#include <semaphore.h>
#include <sys/mman.h>
#include "config.h"

// שתי מדיניויות תזמון לגישת קודקודים
enum scheduler_type {
    SCHEDULER_FCFS,  // First-Come First-Served: עיבוד בקולות בסדר הגעה
    SCHEDULER_SJF    // Shortest Job First: עדיפות לנוסעים עם burst times קצרים יותר
};

// מבנה זיכרון משותף - עקבוי אחרי תורים ו-semaphores לכל קודקוד
struct scheduler_queue_t {
    int traveler_queue[MAX_TRAVELERS];  // תור ליניארי של מזהי נוסעים מחכים (array 2D שטוח)
    int burst_times[MAX_TRAVELERS];     // burst time לכל נוסע בתור
    int queue_sizes[MAX_VERTICES];      // כמה נוסעים מחכים בכל קודקוד
    enum scheduler_type type;           // איזה אלגוריתם תזמון להשתמש
    sem_t semaphores[MAX_VERTICES];     // semaphore לכל קודקוד (1 = חופשי, 0 = תפוס)
    sem_t queue_lock;                   // mutex שמגן על שינויי התור
    int count;                          // סך הכל מספר קודקודים
};

// יצירה ואתחול של מטפל בתור עם semaphores בזיכרון משותף
struct scheduler_queue_t *scheduler_create(int vertex_count, enum scheduler_type type);
// ניקוי semaphores ו-unmap של זיכרון משותף
void scheduler_destroy(struct scheduler_queue_t *sq);

// נוסע מנסה להשיג קודקוד - חוסם עד שהקודקוד חופשי
void scheduler_acquire(struct scheduler_queue_t *sq, int vertex, int traveler_idx, int burst_time);
// שחרור קודקוד והעוררת הנוסע הבא בתור
void scheduler_release(struct scheduler_queue_t *sq, int vertex);

// המרת סוג מטפל בתור לטקסט תצוגה
const char* scheduler_type_to_string(enum scheduler_type type);

#endif /* OSFINALPROJECT_SCHEDULER_H */
