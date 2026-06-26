/*
 * =============================================================================
 * scheduler.c — מיפוי אבני דרך
 * =============================================================================
 *
 * Milestone 6 — סנכרון גישה לצמתים
 *   קטע: יצירת semaphores בזיכרון משותף לסנכרון בין תהליכי הילדים
 *   פונקציות:
 *     - scheduler_create()   → mmap(MAP_SHARED), sem_init(pshared=1) לכל קודקוד +
 *                              queue_lock mutex; כולל אתחול תורים וגדלים
 *     - scheduler_destroy()  → sem_destroy() לכל semaphore + munmap
 *     - scheduler_acquire()  → נוסע נוסף לתור (עם queue_lock), ואז sem_wait() —
 *                              חוסם עד שזה התורו
 *     - scheduler_release()  → בוחר את הנוסע הבא לפי מדיניות, sem_post() להעירו
 *
 * Milestone 7 — אלגוריתמי תזמון (FCFS ו-SJF)
 *   קטע: החלפת הסדר האקראי בניהול מסודר של תורי המתנה
 *   פונקציות:
 *     - find_next_traveler_fcfs() → מוציא את הראשון בתור (First-Come First-Served)
 *     - find_next_traveler_sjf()  → מחפש את ה-burst_time המינימלי בתור (Shortest Job First)
 *     - scheduler_release()       → קורא לאחת מהן לפי sq->type
 *     - scheduler_type_to_string() → ממיר SCHEDULER_FCFS/SJF למחרוזת לתצוגה ב-GUI
 * =============================================================================
 */
// הטמעת מטפל בתור - מנהל גישה לקודקודים בין תהליכים בפורק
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

// יצירת מטפל בתור בזיכרון משותף כדי שכל תהליך בפורק יראה אותם semaphores
struct scheduler_queue_t *scheduler_create(int vertex_count, enum scheduler_type type) {
    // הקצאה בזיכרון משותף כדי שתהליכי ילדים יוכלו לגשת אליו
    struct scheduler_queue_t *sq = mmap(
        NULL, sizeof(struct scheduler_queue_t),
        PROT_READ | PROT_WRITE,
        MAP_SHARED | MAP_ANONYMOUS,  // משותף בין הורה וילדים בפורק
        -1, 0
    );
    if (sq == MAP_FAILED) {
        perror("scheduler_create: mmap");
        return NULL;
    }

    memset(sq, 0, sizeof(struct scheduler_queue_t));
    sq->count = vertex_count;
    sq->type = type;

    // אתחול semaphore לכל קודקוד (מתחיל ב-1 = קודקוד חופשי)
    for (int i = 0; i < vertex_count; i++) {
        if (sem_init(&sq->semaphores[i], 1, 1) != 0) {  // pshared=1 לתהליכי ילדים
            perror("scheduler_create: sem_init (semaphore)");
            munmap(sq, sizeof(struct scheduler_queue_t));
            return NULL;
        }
        sq->queue_sizes[i] = 0;
    }

    // mutex להגנה על שינויי התור
    if (sem_init(&sq->queue_lock, 1, 1) != 0) {
        perror("scheduler_create: sem_init (queue_lock)");
        munmap(sq, sizeof(struct scheduler_queue_t));
        return NULL;
    }

    return sq;
}

// ניקוי - הריסת כל ה-semaphores ו-unmap של זיכרון משותף
void scheduler_destroy(struct scheduler_queue_t *sq) {
    if (!sq) return;
    for (int i = 0; i < sq->count; i++) {
        sem_destroy(&sq->semaphores[i]);
    }
    sem_destroy(&sq->queue_lock);
    munmap(sq, sizeof(struct scheduler_queue_t));
}

// FCFS: בחור את הנוסע הראשון בתור (הוגנות - הממתין הוותיק לוא ראשון)
static int find_next_traveler_fcfs(struct scheduler_queue_t *sq, int vertex) {
    if (sq->queue_sizes[vertex] == 0) {
        return -1;
    }
    // הוצא והחזר את הנוסע הראשון
    int traveler = sq->traveler_queue[vertex * MAX_TRAVELERS];
    for (int i = 1; i < sq->queue_sizes[vertex]; i++) {
        sq->traveler_queue[vertex * MAX_TRAVELERS + i - 1] = sq->traveler_queue[vertex * MAX_TRAVELERS + i];
    }
    sq->queue_sizes[vertex]--;
    return traveler;
}

// SJF: בחור את הנוסע עם ה-burst time הקצר ביותר (יעילות - מזעור זמן המתנה כולל)
static int find_next_traveler_sjf(struct scheduler_queue_t *sq, int vertex) {
    if (sq->queue_sizes[vertex] == 0) {
        return -1;
    }

    // חפש את הנוסע עם ה-burst time המינימלי
    int min_idx = 0;
    int min_burst = sq->burst_times[vertex * MAX_TRAVELERS + 0];

    for (int i = 1; i < sq->queue_sizes[vertex]; i++) {
        if (sq->burst_times[vertex * MAX_TRAVELERS + i] < min_burst) {
            min_burst = sq->burst_times[vertex * MAX_TRAVELERS + i];
            min_idx = i;
        }
    }

    // הוצא והחזר את העבודה הקצרה ביותר
    int traveler = sq->traveler_queue[vertex * MAX_TRAVELERS + min_idx];

    // סיום התור (הסט נוסעים נותרים למטה)
    for (int i = min_idx; i < sq->queue_sizes[vertex] - 1; i++) {
        sq->traveler_queue[vertex * MAX_TRAVELERS + i] = sq->traveler_queue[vertex * MAX_TRAVELERS + i + 1];
        sq->burst_times[vertex * MAX_TRAVELERS + i] = sq->burst_times[vertex * MAX_TRAVELERS + i + 1];
    }
    sq->queue_sizes[vertex]--;
    return traveler;
}

// נוסע מנסה להכנס לקודקוד - חוסם עד שזה התור שלו
void scheduler_acquire(struct scheduler_queue_t *sq, int vertex, int traveler_idx, int burst_time) {
    // נעל תור כדי להוסיף נוסע זה לרשימת המחכים
    sem_wait(&sq->queue_lock);
    int queue_pos = vertex * MAX_TRAVELERS + sq->queue_sizes[vertex];
    sq->traveler_queue[queue_pos] = traveler_idx;
    sq->burst_times[queue_pos] = burst_time;
    sq->queue_sizes[vertex]++;
    //  הדפסת הגעה ומי ממתין כרגע בתור
    printf("\n[SCHEDULER] === Traveler Arrival ===");
    printf("\n[SCHEDULER] Traveler %d arrived at Vertex %d (Burst Time: %d).", traveler_idx, vertex, burst_time);
    printf("\n[SCHEDULER] Current Waiting Queue for Vertex %d (Size: %d): ", vertex, sq->queue_sizes[vertex]);
    for (int i = 0; i < sq->queue_sizes[vertex]; i++) {
        int idx = vertex * MAX_TRAVELERS + i;
        printf("[Traveler: %d, Burst: %d] ", sq->traveler_queue[idx], sq->burst_times[idx]);
    }
    printf("\n[SCHEDULER] ========================\n");
    fflush(stdout);

    sem_post(&sq->queue_lock);

    // חסימה על semaphore של קודקוד עד שזה התור שלנו להכנס
    // ערך Semaphore: 1 = חופשי (אנחנו מקבלים), 0 = תפוס (אנחנו מחכים)
    sem_wait(&sq->semaphores[vertex]);
}

// שחרור קודקוד והעוררת הנוסע הבא בתור (לפי מדיניות התזמון)
void scheduler_release(struct scheduler_queue_t *sq, int vertex) {
    // נעל תור כדי לבחור את הנוסע הבא
    sem_wait(&sq->queue_lock);

    int next_traveler = -1;
    if (sq->type == SCHEDULER_FCFS) {
        // הוגן: עיבוד בסדר הגעה
        next_traveler = find_next_traveler_fcfs(sq, vertex);
    } else if (sq->type == SCHEDULER_SJF) {
        // יעיל: עיבוד עבודות קצרות ראשונות
        next_traveler = find_next_traveler_sjf(sq, vertex);
        // הדפסת החלטת התזמון (מי נבחר ולמה)
        printf("\n[SCHEDULER] >>> TIMING DECISION AT VERTEX %d <<<", vertex);
        printf("\n[SCHEDULER] Policy in-use: %s", scheduler_type_to_string(sq->type));

        if (next_traveler != -1) {
            printf("\n[SCHEDULER] Decision: Selected Traveler %d to enter Vertex %d.", next_traveler, vertex);
            if (sq->type == SCHEDULER_FCFS) {
                printf("\n[SCHEDULER] Reason: FCFS selected the oldest traveler in queue.");
            } else if (sq->type == SCHEDULER_SJF) {
                printf("\n[SCHEDULER] Reason: SJF selected the traveler with the shortest burst time.");
            }
            printf("\n[SCHEDULER] Remaining Queue Size for Vertex %d: %d", vertex, sq->queue_sizes[vertex]);
        } else {
            printf("\n[SCHEDULER] Decision: Queue is empty. No one is waiting. Vertex %d is now FREE.", vertex);
        }
        printf("\n[SCHEDULER] >>>>>>>>>>>>>>>>>>>><<<<<<<<<<<<<<<<<<<<\n");
        fflush(stdout);
    }

    sem_post(&sq->queue_lock);

    // אם יש נוסע הבא, העירו אותו
    // אם לא מישהו מחכה, ה-semaphore נשאר ב-1 להגעה הבאה
    if (next_traveler != -1) {
        sem_post(&sq->semaphores[vertex]);
    }
}

// עוזר להמרת סוג מטפל בתור לטקסט תצוגה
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
