// Milestone 4: struct traveler_t, traveler_create_subprocess() (fork), traveler_destroy_subprocess() (SIGTERM), traveler_free()
// Milestone 5: enum ipc_msg_type + struct ipc_msg_t — פרוטוקול IPC בין ילד לאב; traveler_main() שולח MSG_WAITING/ARRIVED/LEAVING/FINISHED
// Milestone 6: traveler_main() — vertex_lock_acquire() לפני כניסה, vertex_lock_release() ביציאה (קטע קריטי)
// ניהול תהליך-משנה של נוסע - כל נוסע רץ בתהליך ילד בפורק
// שמחשב את הנתיב דרך Dijkstra, ואז עובר דרך הגרף תוך כיבוד locks של קודקודים
#ifndef OSFINALPROJECT_TRAVELER_H
#define OSFINALPROJECT_TRAVELER_H

#include "common.h"
#include <sys/types.h>

struct dijkstra_result_t;
struct anim_state;
struct vertex_locks_t;

// סוגי הודעות שנשלחות מתהליך-משנה של נוסע לתהליך הראשי דרך pipe
enum ipc_msg_type {
    MSG_WAITING,   // הנוסע עומד בחוץ לקודקוד, מחכה לרשות של scheduler
    MSG_ARRIVED,   // הנוסע קיבל את ה-lock של הקודקוד והכנס
    MSG_LEAVING,   // הנוסע שחרר את ה-lock של הקודקוד וזז לקודקוד הבא
    MSG_FINISHED   // הנוסע הגיע ליעד
};

// כל הודעה מתהליך-משנה מעדכנת את ממשק המשתמש על מצב הנוסע
struct ipc_msg_t {
    pid_t pid;           // מזהה התהליך של תהליך-משנה שולח הודעה
    int traveler_index;  // איזה נוסע זה (0..n-1)
    int type;            // אחד מה-ipc_msg_type
    int current_node;    // קודקוד שבו הנוסע נמצא/מחכה
    int next_node;       // קודקוד שלתיו הנוסע יגיע הבא (או -1 אם יעד)
};

// מצב של נוסע יחיד - חי בתהליך ההורה
struct traveler_t {
    int dijkstra_src;              // קודקוד התחלה
    int dijkstra_dest;             // קודקוד יעד
    struct dijkstra_result_t *dijkstra_result;  // נתיב הקצר ביותר זכור
    int burst_time;                // כמה זמן להחזיק קודקוד בביקור (מילי-שניות)

    struct graph_t *graph;         // ייחוס לגרף משותף
    struct vertex_locks_t *vertex_locks;  // מבנים משותפים של semaphore
    struct anim_state *anim;       // מצב אינטרפולציה של אנימציה (לrendering)

    BOOL has_subprocess;           // האם תהליך ילד פעיל כרגע
    pid_t subprocess_pid;          // PID של תהליך-משנה בפורק
    int traveler_index;            // איזה נוסע זה
};

// fork של תהליך ילד לנוסע זה - הילד יריץ traveler_main()
pid_t traveler_create_subprocess(struct traveler_t *traveler, int index, int write_fd);
// סגירת תהליך-משנה של נוסע אם הוא עדיין רץ
void traveler_destroy_subprocess(struct traveler_t *traveler);
// שחרור כל הזיכרון המוקצה לנוסע
void traveler_free(struct traveler_t *traveler);
// נקודת כניסה לתהליך-משנה - מריץ dijkstra, ואז עובר דרך הנתיב עם סינכרון
int traveler_main(const struct traveler_t *traveler, int write_fd);

#endif /* OSFINALPROJECT_TRAVELER_H */
