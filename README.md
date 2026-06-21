# OS_FinalProject
Final Project in OS course.


# Graph Movement Simulation - OS Project
**Authors:** Yarin Cohen, Abigail Weill, Niv Cohen, Itay Ono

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
