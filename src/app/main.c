/*
 * =============================================================================
 * main.c — מיפוי אבני דרך
 * =============================================================================
 *
 * Milestone 2 — הצגת הגרף ב-GUI
 *   קטע: אתחול חלון raylib, טעינת הגרף, לולאת הציור
 *   חלק בקוד: InitWindow(), SetTargetFPS(), לולאת while(!WindowShouldClose()),
 *              BeginDrawing(), draw_graph_circle(), EndDrawing()
 *
 * Milestone 3 — אנימציית תנועה על הגרף
 *   קטע: כפתור Start/Stop, אינטרפולציה של אנימציה, הודעת "Arrived"
 *   חלק בקוד: draw_button() + toggle is_animation_playing,
 *              anim_update() בתוך לולאת הframeים, display_diagnostic()
 *
 * Milestone 4 — תהליכים מרובים ותהליך אב
 *   קטע: לחיצה על Start יוצרת subprocess לכל נוסע, Stop מרוג אותם
 *   חלק בקוד: traveler_create_subprocess() בלולאה, traveler_destroy_subprocess()
 *
 * Milestone 5 — תקשורת בין תהליכים (IPC)
 *   קטע: יצירת pipe, קריאה לא-blocking בכל frame, עדכון GUI לפי הודעות הילדים
 *   חלק בקוד: pipe(pipe_fds), fcntl(O_NONBLOCK),
 *              switch(msg.type) → MSG_WAITING/ARRIVED/LEAVING/FINISHED,
 *              הדפסות printf() לטרמינל (מהאב בלבד)
 *
 * Milestone 6 — סנכרון גישה לצמתים
 *   קטע: יצירת vertex_locks בעת Start, ציור נוסעים ממתינים
 *   חלק בקוד: vertex_locks_create() / vertex_locks_destroy(),
 *              case MSG_WAITING → draw_entity_waiting() (phase = ANIM_WAITING_OUTSIDE)
 *
 * Milestone 7 — אלגוריתמי תזמון
 *   קטע: פרסור ארגומנט "-schd fcfs/sjf" משורת הפקודה, הצגת השם ב-GUI
 *   חלק בקוד: argv parsing → enum scheduler_type,
 *              snprintf(window_title) עם scheduler_type_to_string(),
 *              DrawText(scheduler_display) בכל frame
 * =============================================================================
 */
// ממשק ראשי וארגון - טיפול בrendering, event loop ו-IPC עם תהליכי הנוסעים
#include <math.h>
#include <stdio.h>
#include <memory.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

#include "anim.h"
#include "raylib.h"
#include "core/common.h"
#include "core/graph.h"
#include "core/vertex_lock.h"
#include "core/scheduler.h"
#include "render/draw.h"
#include "core/traveler.h"

// הצגת הודעת סטטוס בתחתית המרכז (לדוגמא "הגיע לעמק" כשכל נוסעים סיימו)
static void display_diagnostic(const char* msg, const int screen_width, const int screen_height) {
    const int msg_font_size = 22;
    const int msg_w = MeasureText(msg, msg_font_size);
    const int msg_x = screen_width / 2 - msg_w / 2;
    const int msg_y = screen_height - 40;
    draw_text_background(msg, msg_x, msg_y, msg_font_size, (Color){255, 220, 80, 255},
                         (Color){30, 30, 30, 200});
}

int main(const int argc, char *argv[]) {
    // ברירת מחדל: FCFS וגרף לדוגמא (אלא אם הוגדר אחרת בשורת הפקודה)
    const char* graph_file_path = "data/sample_graph.dat";
    enum scheduler_type scheduler = SCHEDULER_FCFS;

    // ניתוח ארגומנטים: "-schd <fcfs|sjf>" לבחירת scheduler, אחרת הארגומנט הוא קובץ הגרף
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-schd") == 0 && i + 1 < argc) {
            const char* sched_name = argv[++i];
            if (strcmp(sched_name, "fcfs") == 0) {
                scheduler = SCHEDULER_FCFS;
            } else if (strcmp(sched_name, "sjf") == 0) {
                scheduler = SCHEDULER_SJF;
            } else {
                printf("Unknown scheduler: %s. Using FCFS.\n", sched_name);
            }
        } else {
            graph_file_path = argv[i];
        }
    }

    // טעינת מבנה הגרף (קודקודים, קשתות, נוסעים מקובץ)
    struct graph_t graph = {};
    memset(&graph, 0, sizeof(struct graph_t));

    if (!load_graph_from_file(graph_file_path, &graph)) {
        printf("Error: Could not load graph from file; invalid CMake config?\n");
        return 1;
    }

    // יצירת pipe לא-מושם לתקשורת בין תהליכים (IPC) עם תהליכי הנוסעים
    // התהליך הראשי קורא מ-pipe_fds[0], הנוסעים כותבים ל-pipe_fds[1]
    int pipe_fds[2];
    if (pipe(pipe_fds) == -1) {
        perror("Pipe creation failed");
        return 1;
    }

    // הגדרת קצה הקריאה של ה-pipe ללא-blocking כדי שנוכל לבדוק בלי להמתין
    int flags = fcntl(pipe_fds[0], F_GETFL, 0);
    fcntl(pipe_fds[0], F_SETFL, flags | O_NONBLOCK);

    // הגדרת חלון הrendering
    const int screen_width  = 900;
    const int screen_height = 550;
    SetConfigFlags(FLAG_WINDOW_HIGHDPI);

    char window_title[256];
    snprintf(window_title, sizeof(window_title), "OS Final Project - Milestone 7 - Scheduler: %s",
             scheduler_type_to_string(scheduler));

    InitWindow(screen_width, screen_height, window_title);
    SetTargetFPS(60);

    // חישוב מיקומים לקודקודי הגרף בפריסה מעגלית
    const Vector2 center = { (float)screen_width / 2, (float)screen_height / 2 };
    const float graph_radius = 220.f;

    Vector2 positions[MAX_VERTICES];
    compute_graph_positions(&graph, center, graph_radius, positions);

    // אתחול מצב אנימציה לכל הנוסעים (לפני ש-subprocesses מופעלים)
    for (int i = 0; i < graph.traveler_count; ++i) {
        anim_start(&graph.travelers[i], positions);
    }

    // מבנה הסינכרון המבוסס על semaphores ייווצר כשהסימולציה מתחילה
    struct vertex_locks_t *vertex_locks = NULL;
    char scheduler_display[256];
    snprintf(scheduler_display, sizeof(scheduler_display), "Scheduler: %s",
             scheduler_type_to_string(scheduler));

    // האנימציה לא תתחיל עד שהמשתמש לחץ על כפתור "Start"
    BOOL is_animation_playing = FALSE;

    // לולאת ארוע ראשית - rendering ב-60 FPS + polling של IPC
    while (!WindowShouldClose()) {
        const float dt = GetFrameTime();

        // בדיקת ה-pipe להודעות מ-subprocesses של הנוסעים (לא-blocking)
        // כל הודעה מעדכנת את מצב האנימציה של נוסע
        struct ipc_msg_t msg;
        while (read(pipe_fds[0], &msg, sizeof(struct ipc_msg_t)) > 0) {
            const struct traveler_t *traveler = &graph.travelers[msg.traveler_index];
            struct anim_state *anim = traveler->anim;

            // עיבוד שינויי מצב בהתאם לסוג ההודעה מתהליך העובד
            switch (msg.type) {
                case MSG_WAITING:
                    // הנוסע עומד מחוץ לקודקוד, מחכה לscheduler שיאפשר כניסה
                    printf("[%d] WAITING outside node %d\n", msg.pid, msg.current_node);
                    fflush(stdout);
                    if (anim) {
                        anim->phase = ANIM_WAITING_OUTSIDE;
                        anim->waiting_node = msg.current_node;
                        // מיקום סביב הקודקוד בחלק כדי להראות שהוא מחכה
                        const float angle = (float)msg.traveler_index * (2.f * 3.14159265f / 8.f);
                        const float orbit = NODE_DRAW_RADIUS + 20.f;
                        anim->entity_pos.x = positions[msg.current_node].x + cosf(angle) * orbit;
                        anim->entity_pos.y = positions[msg.current_node].y + sinf(angle) * orbit;
                    }
                    break;

                case MSG_ARRIVED:
                    // הנוסע קיבל את ה-lock של הקודקוד והוא כעת בתוך העיבוד
                    printf("[%d] ENTERED node %d | next: %d\n", msg.pid, msg.current_node, msg.next_node);
                    fflush(stdout);
                    if (anim) {
                        anim->phase = ANIM_AT_VERTEX;
                        anim->entity_pos = positions[msg.current_node];
                    }
                    break;

                case MSG_LEAVING:
                    // הנוסע שחרר את הקודקוד וזז לקודקוד הבא
                    printf("[%d] LEAVING node %d -> node %d\n", msg.pid, msg.current_node, msg.next_node);
                    fflush(stdout);
                    if (anim) {
                        anim->phase = ANIM_ON_EDGE;
                        anim->current_u = msg.current_node;
                        anim->current_v = msg.next_node;
                        anim->phase_timer = 0.f;
                        // זמן חציית קשת פרופורציונלי למשקל הקשת
                        const float weight = (float)graph.graph[msg.current_node][msg.next_node];
                        anim->total_edge_time = (weight * JUMP_DURATION_MS) / 1000.f;
                    }
                    break;

                case MSG_FINISHED:
                    // הנוסע הגיע ליעד
                    printf("[%d] FINISHED\n", msg.pid);
                    fflush(stdout);
                    if (anim) {
                        anim->phase = ANIM_DONE;
                    }
                    break;

                default:
                    break;
            }
        }

        // עדכון אינטרפולציה של אנימציה לכל הנוסעים
        if (is_animation_playing) {
            for (int i = 0; i < graph.traveler_count; ++i) {
                anim_update(&graph.travelers[i], positions, dt);
            }
        }

        // rendering של הכל
        BeginDrawing();
        ClearBackground(RAYWHITE);

        // ציור מבנה הגרף (פריסה עגולה של קודקודים עם קשתות מחברות)
        draw_graph_circle(&graph, center, graph_radius);

        // הצגה איזה scheduler פעיל בחלק העליון-שמאלי
        DrawText(scheduler_display, 10, 10, 20, DARKBLUE);

        // ציור כל הנוסעים עם ויזואלים מתאימים (מחכה מראה סמל שונה)
        for (int i = 0; i < graph.traveler_count; ++i) {
            const struct traveler_t *traveler = &graph.travelers[i];
            if (!traveler->anim) continue;

            if (traveler->anim->phase == ANIM_WAITING_OUTSIDE) {
                draw_entity_waiting(traveler->anim->entity_pos, i);
            } else {
                draw_entity(traveler->anim->entity_pos, i);
            }
        }

        // בדיקה האם כל הנוסעים הגיעו ליעדם
        BOOL all_travelers_done = TRUE;
        for (int i = 0; i < graph.traveler_count; ++i) {
            if (!graph.travelers[i].anim || graph.travelers[i].anim->phase != ANIM_DONE) {
                all_travelers_done = FALSE;
                break;
            }
        }
        if (all_travelers_done && is_animation_playing) {
            display_diagnostic("Arrived at destination", screen_width, screen_height);
        }

        // ציור כפתור התחלה/עצירה בחלק העליון-מרכזי עם משוב צבע
        const Vector2 button_start = { center.x - 50, 5 };
        const Vector2 button_end = { center.x + 50, 35 };
        const char *button_text = is_animation_playing ? "Stop" : "Start";
        const Color btn_col = is_animation_playing ? RED : DARKGREEN;
        const Color btn_hov = is_animation_playing ? VIOLET : GREEN;
        const Color btn_act = is_animation_playing ? PINK : LIME;
        const Color btn_txt = is_animation_playing ? WHITE : BLACK;

        if (draw_button(button_start, button_end, button_text, btn_col, btn_hov, btn_act, btn_txt)) {
            is_animation_playing = !is_animation_playing;

            if (is_animation_playing) {
                // לחץ על "Start" - הפעלת כל תהליכי הנוסעים וביצוע סינכרון
                vertex_locks = vertex_locks_create(graph.vertex_count, scheduler);

                for (int i = 0; i < graph.traveler_count; ++i) {
                    anim_start(&graph.travelers[i], positions);
                    graph.travelers[i].vertex_locks = vertex_locks;
                    // fork של subprocess לנוסע זה - הוא יקרא את הגרף, יריץ dijkstra, ויעבור
                    traveler_create_subprocess(&graph.travelers[i], i, pipe_fds[1]);
                }
            } else {
                // לחץ על "Stop" - הפסקת כל ה-subprocesses וניקוי הסינכרון
                for (int i = 0; i < graph.traveler_count; ++i) {
                    traveler_destroy_subprocess(&graph.travelers[i]);
                    anim_stop(&graph.travelers[i]);
                }
                vertex_locks_destroy(vertex_locks);
                vertex_locks = NULL;
            }
        }

        EndDrawing();
    }

    // ניקוי וויציאה
    CloseWindow();
    close(pipe_fds[0]);
    close(pipe_fds[1]);

    if (vertex_locks) {
        vertex_locks_destroy(vertex_locks);
    }

    free_graph(&graph);
    // הצפיית תהליכי ילדים שנותרו לצאת
    while (wait(NULL) > 0) {}

    return 0;
}
