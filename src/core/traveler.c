/*
 * =============================================================================
 * traveler.c — מיפוי אבני דרך
 * =============================================================================
 *
 * Milestone 4 — תהליכים מרובים ותהליך אב
 *   קטע: יצירת תהליכי ילדים עם fork() וניהולם
 *   פונקציות:
 *     - traveler_create_subprocess() → fork(); הילד קורא ל-traveler_main(),
 *                                      ההורה שומר את ה-PID
 *     - traveler_destroy_subprocess() → שולח SIGTERM לילד (משמש ב-Stop ובסיום מסלול)
 *     - traveler_free()              → הריגת subprocess + שחרור dijkstra_result
 *
 * Milestone 5 — תקשורת בין תהליכים (IPC)
 *   קטע: הילד מחשב את מסלולו ושולח הודעות IPC לאב דרך pipe
 *   פונקציות:
 *     - traveler_main()  → (רץ בתהליך הילד) קורא dijkstra_compute(), ואז
 *                          עובר קודקוד-אחר-קודקוד תוך שליחת הודעות:
 *                          MSG_WAITING / MSG_ARRIVED / MSG_LEAVING / MSG_FINISHED
 *
 * Milestone 6 — סנכרון גישה לצמתים
 *   קטע: הוספת קטע קריטי בכניסה לכל קודקוד
 *   פונקציות:
 *     - traveler_main()  → לפני MSG_ARRIVED קורא vertex_lock_acquire() (חוסם),
 *                          לאחר הMSG_ARRIVED ממתין burst_time, ואז vertex_lock_release()
 * =============================================================================
 */
// ניהול תהליכים לתהליכי-משנה של נוסעים
#include "traveler.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "dijkstra.h"
#include "vertex_lock.h"

// fork של תהליך ילד לנוסע זה שיעבור דרך הגרף
pid_t traveler_create_subprocess(struct traveler_t *traveler, int index, int write_fd) {
    traveler->traveler_index = index;
    const pid_t pid = fork();

    if (pid < 0) {
        printf("traveler_create_subprocess: fork failed.\n");
        return pid;
    }

    if (pid == 0) {
        // תהליך ילד: חישוב נתיב וחציית הגרף
        const int return_value = traveler_main(traveler, write_fd);
        exit(return_value);
    }

    // תהליך הורה: עקבוי אחר ה-PID של הילד
    traveler->subprocess_pid = pid;
    traveler->has_subprocess = TRUE;
    return pid;
}

// הריגת תהליך-משנה של נוסע (משמש כאשר המשתמש לחץ על Stop או בניקוי)
void traveler_destroy_subprocess(struct traveler_t *traveler) {
    if (!traveler->has_subprocess) return;

    traveler->has_subprocess = FALSE;

    if (traveler->subprocess_pid == 0) return;

    errno = 0;
    // בדיקה האם התהליך קיים לפני הריגה
    if (kill(traveler->subprocess_pid, 0) == 0) {
        kill(traveler->subprocess_pid, SIGTERM);
    }
    traveler->subprocess_pid = 0;
}

// ניקוי זיכרון של נוסע
void traveler_free(struct traveler_t *traveler) {
    // הריגת subprocess אם עדיין חי
    if (traveler->has_subprocess) {
        traveler_destroy_subprocess(traveler);
    }
    // שחרור נתיב ה-dijkstra הזכור
    if (traveler->dijkstra_result) {
        free_dijkstra_result(traveler->dijkstra_result);
        free(traveler->dijkstra_result);
        traveler->dijkstra_result = NULL;
    }
}

// נקודת כניסה ראשית לתהליך-משנה - מחשב נתיב קצר ביותר ואחר כך עובר דרך הגרף
// זה רץ בתהליך הילד בפורק וסינכרוני בכל קודקוד דרך semaphores
int traveler_main(const struct traveler_t *traveler, int write_fd) {
    // חישוב נתיב קצר ביותר מ-src ל-dest בעזרת Dijkstra
    if (!dijkstra_compute(traveler->graph, traveler->traveler_index)) {
        return 1;
    }

    struct dijkstra_result_t *res = traveler->dijkstra_result;
    if (!res || res->path_len == 0) return 0;

    const pid_t my_pid = getpid();
    struct vertex_locks_t *vl = traveler->vertex_locks;

    // חציית כל קודקוד בנתיב המחושב
    for (int i = 0; i < res->path_len; i++) {
        const int node = res->path[i];
        const int next = (i < res->path_len - 1) ? res->path[i + 1] : -1;

        struct ipc_msg_t msg;
        msg.pid = my_pid;
        msg.traveler_index = traveler->traveler_index;
        msg.current_node = node;
        msg.next_node = next;

        ssize_t _wr;

        // קודקוד ראשון: לא לחכות ל-lock, פשוט לצאת מיד
        // (אין זמן עיבוד בהתחלה)
        if (i == 0) {
            if (next != -1) {
                msg.type = MSG_LEAVING;
                _wr = write(write_fd, &msg, sizeof(msg)); (void)_wr;
                // סימולציה של זמן נסיעה - פרופורציונלי למשקל הקשת
                const float weight = (float)traveler->graph->graph[node][next];
                usleep((useconds_t)(weight * JUMP_DURATION_MS * 1000));
            }
            continue;
        }

        // הגעה לקודקוד והמתנה לscheduler שיעניק רשות (קודקוד חייב להיות ריק)
        msg.type = MSG_WAITING;
        _wr = write(write_fd, &msg, sizeof(msg)); (void)_wr;
        // חסימה כאן עד ש-scheduler משחרר את ה-semaphore לקודקוד זה
        vertex_lock_acquire(vl, node, traveler->traveler_index, traveler->burst_time);

        // קיבלנו את ה-lock בהצלחה - כעת בתוך הקודקוד
        msg.type = MSG_ARRIVED;
        _wr = write(write_fd, &msg, sizeof(msg)); (void)_wr;
        // עיבוד בקודקוד למשך burst_time מילי-שניות
        usleep((useconds_t)(VERTEX_WAIT_MS * 1000));
        // שחרור ה-lock כדי שהנוסע הבא יוכל להכנס
        vertex_lock_release(vl, node);

        // יציאה ונסיעה לקודקוד הבא
        if (next != -1) {
            msg.type = MSG_LEAVING;
            _wr = write(write_fd, &msg, sizeof(msg)); (void)_wr;
            // סימולציה של זמן נסיעה על קשת
            const float weight = (float)traveler->graph->graph[node][next];
            usleep((useconds_t)(weight * JUMP_DURATION_MS * 1000));
        }
    }

    // הנסיעה הסתיימה - הודעה לממשק משתמש
    struct ipc_msg_t fin;
    fin.pid = my_pid;
    fin.traveler_index = traveler->traveler_index;
    fin.type = MSG_FINISHED;
    fin.current_node = res->path[res->path_len - 1];
    fin.next_node = -1;
    const ssize_t _wr2 = write(write_fd, &fin, sizeof(fin)); (void)_wr2;

    close(write_fd);
    return 0;
}
