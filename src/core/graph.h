// Milestone 1: struct graph_t (מטריצת שכנויות), load_graph_from_file/string(), free_graph()
// Milestone 2: compute_graph_positions() — פריסה עגולה לתצוגת GUI
// Milestone 7: load_graph_from_string() קורא burst_time לכל נוסע (שדה אופציונלי)
// מבנה נתונים של גרף - ייצוג מטריצת סמוך עם הגדרות של נוסעים
#ifndef OSFINALPROJECT_GRAPH_H
#define OSFINALPROJECT_GRAPH_H

#include "common.h"
#include "config.h"
#include "raylib.h"

struct traveler_t;

// ייצוג גרף: מטריצת סמוך עם נתוני נוסעים מובנים
struct graph_t {
    int vertex_count;          // מספר קודקודים בגרף
    int edge_count;            // מספר קשתות
    int** graph;               // מטריצת סמוך (graph[i][j] = משקל קשת מ-i ל-j)

    int traveler_count;        // כמה נוסעים ליצור
    struct traveler_t* travelers;  // מערך של הגדרות נוסעים (src, dest, burst_time)
};

// טעינת גרף ונוסעים מקובץ (פורמט: vertex_count edge_count, ואח"כ קשתות ונוסעים)
BOOL load_graph_from_file(const char* filename, struct graph_t* out_graph);
// ניתוח גרף מטקסט (שימושי לבדיקות)
BOOL load_graph_from_string(const char* graph_string, struct graph_t* out_graph);
// שחרור כל זיכרון הגרף
void free_graph(const struct graph_t* graph);

// חישוב עמדות פריסה עגולה לrendering של קודקודים
void compute_graph_positions(const struct graph_t *graph, Vector2 center, float radius,
                             Vector2 positions[MAX_VERTICES]);

#endif //OSFINALPROJECT_GRAPH_H
