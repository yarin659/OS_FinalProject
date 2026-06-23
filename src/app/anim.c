/*
 * =============================================================================
 * anim.c — מיפוי אבני דרך
 * =============================================================================
 *
 * Milestone 3 — אנימציית תנועה על הגרף
 *   קטע: מצב אנימציה ואינטרפולציה של מיקום הנוסע בין קודקודים
 *   פונקציות:
 *     - anim_start()  → מאתחל anim_state לנוסע (phase=IDLE, מיקום ראשוני בsrc)
 *     - anim_stop()   → משחרר את anim_state
 *     - anim_update() → מחשב Vector2Lerp בין שני קודקודים לפי dt ו-total_edge_time
 *                       (רץ רק כש-phase == ANIM_ON_EDGE)
 *
 * Milestone 4 — תהליכים מרובים ותהליך אב
 *   קטע: אותן פונקציות, אך כעת נקראות עבור כל נוסע בנפרד (מערך travelers)
 *   פונקציות:
 *     - anim_start() / anim_stop() / anim_update() → נקראות בלולאה על graph.travelers[]
 * =============================================================================
 */
// אנימציה - אינטרפולציה של עמדת הנוסע בחלקות כשהם עוברים דרך הגרף
#include "anim.h"
#include <stdlib.h>
#include <string.h>
#include "raymath.h"
#include "core/traveler.h"

// אתחול מצב אנימציה לנוסע (קרא לפני ש-subprocess מתחיל)
void anim_start(struct traveler_t* traveler, Vector2 positions[MAX_VERTICES]) {
    if (traveler->anim != NULL) {
        anim_stop(traveler);
    }

    struct anim_state* anim = malloc(sizeof(struct anim_state));
    memset(anim, 0, sizeof(struct anim_state));
    anim->phase = ANIM_IDLE;

    // התחל בקודקוד המקור של הנוסע
    anim->entity_pos = positions[traveler->dijkstra_src];
    traveler->anim = anim;
}

// ניקוי מצב אנימציה
void anim_stop(struct traveler_t* traveler) {
    if (traveler->anim) {
        free(traveler->anim);
        traveler->anim = NULL;
    }
}

// עדכון אינטרפולציה של אנימציה בכל frame
// אינטרפולציה של עמדה כשהנוסע נע בין קודקודים
void anim_update(struct traveler_t *traveler, Vector2 positions[MAX_VERTICES], const float dt) {
    struct anim_state* anim = traveler->anim;
    // אינטרפוליטה רק כשעל קשת, אחרת האנימציה סטטית
    if (!anim || anim->phase != ANIM_ON_EDGE) {
        return;
    }

    anim->phase_timer += dt;
    float t = anim->phase_timer / anim->total_edge_time;
    if (t > 1.f) t = 1.f;

    anim->entity_pos = Vector2Lerp(positions[anim->current_u], positions[anim->current_v], t);
}
