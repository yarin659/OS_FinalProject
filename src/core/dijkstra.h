// Milestone 1: struct dijkstra_result_t, dijkstra_compute(), free_dijkstra_result()
// Milestone 5: dijkstra_compute() נקרא עכשיו מתוך תהליך הילד (לא האב)
// אלגוריתם Dijkstra של הנתיב הקצר ביותר - כל נוסע מחשב את הנתיב שלו דרך זה
#ifndef OSFINALPROJECT_DIJKSTRA_H
#define OSFINALPROJECT_DIJKSTRA_H

#include "common.h"
#include "graph.h"

// תוצאה מ-Dijkstra - הנתיב הקצר ביותר מ-src ל-dest
struct dijkstra_result_t {
    int* path;        // מערך של מזהי קודקודים מ-src ל-dest (כולל)
    int path_len;     // מספר קודקודים בנתיב (0 אם אין נתיב)
    int total_dist;   // סכום משקלי קשתות לאורך הנתיב
};

// חישוב הנתיב הקצר ביותר לנוסע ספציפי (משתמש ב-src/dest של הנוסע מהגרף)
BOOL dijkstra_compute(const struct graph_t* graph, int traveler_id);
// שחרור מערך הנתיב המוקצה
void free_dijkstra_result(struct dijkstra_result_t* result);

#endif //OSFINALPROJECT_DIJKSTRA_H
