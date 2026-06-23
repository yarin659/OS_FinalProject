/*
 * =============================================================================
 * dijkstra.c — מיפוי אבני דרך
 * =============================================================================
 *
 * Milestone 1 — ייצוג גרף מכוון ואלגוריתם Dijkstra
 *   קטע: מימוש האלגוריתם עצמו — מחזיר מסלול מלא ומשקל כולל
 *   פונקציות:
 *     - dijkstra_compute()       → אלגוריתם Dijkstra קלאסי על מטריצת שכנויות;
 *                                  מאחסן path[] ו-total_dist ב-dijkstra_result
 *     - free_dijkstra_result()   → משחרר את מערך המסלול
 *
 * Milestone 5 — תקשורת בין תהליכים (IPC)
 *   קטע: כעת dijkstra_compute() נקרא בתוך תהליך הילד (traveler_main),
 *         לא עוד על ידי האב — כל בן מחשב את מסלולו בעצמו
 *   פונקציות:
 *     - dijkstra_compute()       → אותה פונקציה, נקראת מ-traveler_main() (subprocess)
 * =============================================================================
 */
// חישוב הנתיב הקצר ביותר של Dijkstra - כל נוסע קורא לזה פעם אחת בתוך ה-subprocess שלו
#include "dijkstra.h"

#include <stdlib.h>

#include "traveler.h"

// חישוב הנתיב הקצר ביותר מ-src של הנוסע ל-dest בעזרת אלגוריתם Dijkstra קלאסי
// התוצאה מאוחסנת ב-traveler->dijkstra_result וגם משמשת לניווט
BOOL dijkstra_compute(const struct graph_t *graph, const int traveler_id) {
    graph->travelers[traveler_id].dijkstra_result = malloc(sizeof(struct dijkstra_result_t));
    struct dijkstra_result_t* out_result = graph->travelers[traveler_id].dijkstra_result;

    out_result->path = NULL;
    out_result->path_len = 0;
    out_result->total_dist = 0;

    const int n = graph->vertex_count;
    const int src = graph->travelers[traveler_id].dijkstra_src;
    const int dest = graph->travelers[traveler_id].dijkstra_dest;

    // מקרה קצה: התחלה וסיום זהים
    if (src == dest) {
        out_result->path = malloc(sizeof(int));
        if (!out_result->path) {
            return FALSE;
        }
        out_result->path[0] = src;
        out_result->path_len = 1;
        return TRUE;
    }

    // הקצאה של מערכי עבודה: מרחקים, דגלי ביקורים, ומצביעי הורה
    int *dist = malloc(n * sizeof(int));
    int *visited = malloc(n * sizeof(int));
    int *prev = malloc(n * sizeof(int));

    if (!dist || !visited || !prev) {
        free(dist);
        free(visited);
        free(prev);
        return FALSE;
    }

    // אתחול: כל קודקודים בלתי-ניתנים להשגה (מרחק INF), לא מסומנים, ללא הורה
    for (int i = 0; i < n; i++) {
        dist[i] = INF;
        visited[i] = 0;
        prev[i] = -1;
    }

    // נקודת התחלה במרחק 0
    dist[src] = 0;

    for (int i = 0; i < n; i++) {
        int min_dist = INF, u = -1;
        for (int j = 0; j < n; j++) {
            if (!visited[j] && dist[j] < min_dist) {
                min_dist = dist[j];
                u = j;
            }
        }

        if (u == -1 || u == dest) break;
        visited[u] = 1;

        for (int v = 0; v < n; v++) {
            if (!visited[v] && graph->graph[u][v] != -1 && dist[u] != INF) {
                const int alt = dist[u] + graph->graph[u][v];
                if (alt < dist[v]) {
                    dist[v] = alt;
                    prev[v] = u;
                }
            }
        }
    }

    // no path found
    if (dist[dest] == INF) {
        free(dist);
        free(visited);
        free(prev);
        return TRUE;
    }

    out_result->total_dist = dist[dest];

    int *tmp = malloc(n * sizeof(int));
    if (!tmp) {
        free(dist);
        free(visited);
        free(prev);
        return FALSE;
    }

    int curr = dest, len = 0;
    while (curr != -1) {
        tmp[len++] = curr;
        curr = prev[curr];
    }

    out_result->path = malloc(len * sizeof(int));
    if (!out_result->path) {
        free(tmp);
        free(dist);
        free(visited);
        free(prev);
        return FALSE;
    }

    for (int i = 0; i < len; i++) {
        out_result->path[i] = tmp[len - 1 - i];
    }
    out_result->path_len = len;

    free(tmp);
    free(dist);
    free(visited);
    free(prev);
    return TRUE;
}

void free_dijkstra_result(struct dijkstra_result_t *result) {
    free(result->path);
    result->path = NULL;
    result->path_len = 0;
}

