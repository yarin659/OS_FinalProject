// Milestone 2: draw_directed_edge(), draw_graph_circle() — ציור סטטי של גרף
// Milestone 3: draw_path_edges(), draw_entity(), draw_button(), draw_text_background() — אנימציה וכפתור Start/Stop
// Milestone 6: draw_entity_waiting() — ויזואל נוסע ממתין מחוץ לקודקוד
// פונקציות rendering לוויזואליזציה - משתמש ב-Raylib לגרפיקה
#ifndef OSFINALPROJECT_DRAW_H
#define OSFINALPROJECT_DRAW_H
#include "raylib.h"
#include "core/config.h"
#include "core/graph.h"

// ציור קשת כוונה יחידה עם תווית משקל
void draw_directed_edge(Vector2 start_pos, Vector2 end_pos, int weight, float node_radius, Color color);

// ציור כל הקשתות והקודקודים של הגרף
void draw_graph_edges(const struct graph_t *graph, Vector2 positions[], float node_radius);
void draw_graph_vertices(const struct graph_t *graph, Vector2 positions[], float node_radius);

// הדגשת נתיב ספציפי (לניפוי בעיות/וויזואליזציה)
void draw_path_edges(const struct graph_t *graph, const int *path, int path_len, Vector2 positions[MAX_VERTICES],float node_radius);

// ציור פריסה גרף עגולה שלמה
void draw_graph_circle(const struct graph_t* graph, Vector2 center, float radius);
// ציור סמל נוסע בעמדה נתונה
void draw_entity(Vector2 pos, int index);
// ציור סמל נוסע מחכה (מצב חזותי שונה)
void draw_entity_waiting(Vector2 pos, int index);

// עוזרי ממשק משתמש
void draw_text_background(const char* text, int x, int y, int font_size, Color color, Color background_color);
// כפתור אינטראקטיבי - מחזיר true אם לחוצים (מטפל בהover/active states)
BOOL draw_button(Vector2 start_pos, Vector2 end_pos, const char* text, Color color, Color hover_color,
    Color active_color, Color text_color);

#endif //OSFINALPROJECT_DRAW_H