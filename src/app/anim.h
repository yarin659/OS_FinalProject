// Milestone 3: enum anim_phase, struct anim_state, anim_start/stop/update() — אנימציה של נוסע יחיד
// Milestone 4: אותן פונקציות, נקראות בלולאה לכל אחד מ-graph.travelers[]
// אינטרפולציה של אנימציה - מעברים חזותיים חלקים של נוסעים הנעים דרך גרף
#ifndef OSFINALPROJECT_ANIM_H
#define OSFINALPROJECT_ANIM_H

#include "raylib.h"
#include "core/config.h"
#include "core/graph.h"

// מכונת מצבים של אנימציה - מה נוסע עושה חזותית
enum anim_phase {
    ANIM_IDLE,              // עדיין לא התחיל
    ANIM_WAITING_OUTSIDE,   // עומד מחוץ לקודקוד מחכה ל-lock
    ANIM_AT_VERTEX,         // בתוך קודקוד בעיבוד
    ANIM_ON_EDGE,           // נוסע בין שני קודקודים
    ANIM_DONE               // הגיע ליעד
};

// מצב אינטרפולציה לאנימציה חלקה
struct anim_state {
    enum anim_phase phase;    // שלב אנימציה נוכחי
    int current_u;            // קודקוד מקור (לחציית קשת)
    int current_v;            // קודקוד יעד (לחציית קשת)
    int waiting_node;         // קודקוד שאנחנו מחכים לו (כשWAITING_OUTSIDE)
    float phase_timer;        // זמן שחלף בשלב נוכחי (לאינטרפולציה)
    float total_edge_time;    // זמן כולל לחציית קשת נוכחית
    Vector2 entity_pos;       // עמדת מסך נוכחית
};

// הגדרת מצב אנימציה לנוסע (קרא לפני הפעלת subprocess)
void anim_start(struct traveler_t *traveler, Vector2 positions[MAX_VERTICES]);
// ניקוי מצב אנימציה (קרא בעצירה או ניקוי)
void anim_stop(struct traveler_t *traveler);
// עדכון אינטרפולציה של אנימציה בכל frame (dt = זמן דלתא מאז frame האחרון)
void anim_update(struct traveler_t *traveler, Vector2 positions[MAX_VERTICES], float dt);

#endif /* OSFINALPROJECT_ANIM_H */
