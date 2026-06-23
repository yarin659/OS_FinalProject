# OS_FinalProject
Final Project in OS course.


# Graph Movement Simulation - OS Project
**Authors:** Yarin Cohen, Abigail Weill, Niv Cohen, Itay Ono

---

## מיפוי Milestone → קבצים ופונקציות

### Milestone 1 — ייצוג גרף ואלגוריתם Dijkstra
| קובץ | חלק רלוונטי |
|------|-------------|
| `src/core/graph.c` | `load_graph_from_file()`, `load_graph_from_string()`, `free_graph()` |
| `src/core/graph.h` | `struct graph_t` — מטריצת שכנויות |
| `src/core/dijkstra.c` | `dijkstra_compute()`, `free_dijkstra_result()` |
| `src/core/dijkstra.h` | `struct dijkstra_result_t` |
| `src/core/common.h` | `BOOL`, `INF` |

### Milestone 2 — הצגת הגרף ב-GUI (raylib)
| קובץ | חלק רלוונטי |
|------|-------------|
| `src/core/graph.c` | `compute_graph_positions()` — פריסה עגולה |
| `src/render/draw.c` | `draw_directed_edge()`, `draw_graph_circle()`, `internal_draw_graph_edges/vertices()` |
| `src/render/draw.h` | הצהרות הפונקציות |
| `src/app/main.c` | `InitWindow()`, לולאת `while(!WindowShouldClose())`, `BeginDrawing()` |
| `src/core/config.h` | `MAX_VERTICES`, `NODE_DRAW_RADIUS` |

### Milestone 3 — אנימציית תנועה על הגרף
| קובץ | חלק רלוונטי |
|------|-------------|
| `src/app/anim.c` | `anim_start()`, `anim_stop()`, `anim_update()` — Vector2Lerp בין קודקודים |
| `src/app/anim.h` | `enum anim_phase`, `struct anim_state` |
| `src/render/draw.c` | `draw_entity()`, `draw_path_edges()`, `draw_button()`, `draw_text_background()` |
| `src/app/main.c` | כפתור Start/Stop, `is_animation_playing`, `anim_update()` בלולאה, `display_diagnostic()` |
| `src/core/config.h` | `JUMP_DURATION_MS` (300ms), `VERTEX_WAIT_MS` (1000ms) |

### Milestone 4 — תהליכים מרובים ותהליך אב
| קובץ | חלק רלוונטי |
|------|-------------|
| `src/core/traveler.c` | `traveler_create_subprocess()` (fork), `traveler_destroy_subprocess()` (SIGTERM), `traveler_free()` |
| `src/core/traveler.h` | `struct traveler_t` — שדות `subprocess_pid`, `has_subprocess` |
| `src/app/anim.c` | אותן פונקציות, כעת בלולאה על כל הנוסעים |
| `src/app/main.c` | `traveler_create_subprocess()` בלולאה ב-Start, `traveler_destroy_subprocess()` ב-Stop |

### Milestone 5 — תקשורת בין תהליכים (IPC — pipe)
| קובץ | חלק רלוונטי |
|------|-------------|
| `src/core/traveler.c` | `traveler_main()` — הילד מחשב Dijkstra ושולח `MSG_WAITING/ARRIVED/LEAVING/FINISHED` |
| `src/core/traveler.h` | `enum ipc_msg_type`, `struct ipc_msg_t` |
| `src/app/main.c` | `pipe(pipe_fds)`, `fcntl(O_NONBLOCK)`, `switch(msg.type)` לקריאת ה-pipe בכל frame, `printf()` מהאב |

### Milestone 6 — סנכרון גישה לצמתים (semaphores)
| קובץ | חלק רלוונטי |
|------|-------------|
| `src/core/vertex_lock.c` | `vertex_locks_create()` (mmap shared), `vertex_locks_destroy()`, `vertex_lock_acquire()`, `vertex_lock_release()` |
| `src/core/vertex_lock.h` | `struct vertex_locks_t` |
| `src/core/scheduler.c` | `scheduler_create()` (sem_init pshared=1), `scheduler_acquire()` (sem_wait), `scheduler_release()` |
| `src/core/traveler.c` | `traveler_main()` — `vertex_lock_acquire()` לפני כניסה לקודקוד, `vertex_lock_release()` ביציאה |
| `src/render/draw.c` | `draw_entity_waiting()` — ויזואל נוסע ממתין (טבעת + "W") |
| `src/app/main.c` | `vertex_locks_create/destroy()`, `case MSG_WAITING` → `ANIM_WAITING_OUTSIDE` |

### Milestone 7 — אלגוריתמי תזמון (FCFS / SJF)
| קובץ | חלק רלוונטי |
|------|-------------|
| `src/core/scheduler.c` | `find_next_traveler_fcfs()`, `find_next_traveler_sjf()`, `scheduler_type_to_string()` |
| `src/core/scheduler.h` | `enum scheduler_type { SCHEDULER_FCFS, SCHEDULER_SJF }` |
| `src/core/graph.c` | `load_graph_from_string()` — קריאת `burst_time` לכל נוסע |
| `src/core/vertex_lock.c` | `vertex_locks_create()` מקבל `enum scheduler_type` ומעביר לscheduler |
| `src/app/main.c` | argv parsing של `-schd fcfs/sjf`, `snprintf(window_title)`, `DrawText(scheduler_display)` |

---

## IPC Mechanism
We use unnamed pipes and interprocess semaphores.
Communication relies on the ipc_msg_t struct.

Semaphores are stored in a shared memory region so all forked
subprocesses share the same memory for them.

## Compilation and Execution
To compile and run the project, use the following commands:
(If using the makefile, you must have Raylib 5.5 or another
compatible version installed).

### Milestones 1, 2, 3, 4, 5
As per the relevant post on the course's forum we are no longer
required to host the relevant milestones in a uniform makefile.
As a result of that, to switch to a previous milestone, please
utilize the relevant git tag.

This is important - do **not** attempt to build previous milestones
without switching to the relevant git tag first.

### Milestone 6
```bash
make milestone6
./sim [file]
```

### Milestone 7 (Final - Scheduling Algorithms)
```bash
make milestone7
./sim -schd fcfs <file_name>    # Run with FCFS scheduler
./sim -schd sjf <file_name>     # Run with SJF scheduler
```

**Scheduling Algorithms:**
- **FCFS (First Come First Served)**: Travelers enter intersections in the order they arrive. This ensures fairness but may result in longer wait times for travelers with shorter processing times.
- **SJF (Shortest Job First)**: Travelers with shorter processing times (burst times) get priority at intersections. This minimizes average wait time but may starve long-processing travelers.

**Input File Format (Milestone 7):**
- Line 1: `vertex_count edge_count`
- Lines 2 to edge_count+1: `src dst weight` (edges)
- Line edge_count+2: `traveler_count`
- Lines edge_count+3 onward: `src dst [burst_time]` (traveler source, destination, and optional burst time in ms)

If burst_time is not specified, defaults to 1000ms.

**Example:**
```
7 6
1 0 2
2 0 2
3 0 2
0 4 2
0 5 2
0 6 2
3
1 4 500
2 5 1000
3 6 800
```

**Performance Comparison:**
Run both schedulers on the same input file to observe the difference:
- **FCFS** provides consistent ordering but may have longer average wait times
- **SJF** optimizes for shorter average wait time by prioritizing fast travelers
- The GUI displays the active scheduler in the top-left corner
- Visual difference is apparent when travelers have varying burst times
