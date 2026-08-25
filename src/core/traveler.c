#define _DEFAULT_SOURCE
#include "traveler.h"

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "dijkstra.h"
#include "graph.h"

// quick helper so it retries etc on interrupted or partial reads
static BOOL read_full(const int fd, void *buffer, const size_t size) {
    char *cursor = buffer;
    size_t remaining = size;

    while (remaining > 0) {
        const ssize_t received = read(fd, cursor, remaining);
        if (received > 0) {
            cursor += received;
            remaining -= (size_t)received;
            continue;
        }
        if (received == 0) {
            return FALSE; // parent closed the pipe
        }
        if (errno == EINTR) {
            continue;
        }
        return FALSE;
    }

    return TRUE;
}

// Fork shares file descriptors, so we just drop them :)
static void close_inherited_ack_fds(const struct traveler_t *self) {
    const struct graph_t *graph = self->graph;
    if (graph == NULL) {
        return;
    }

    for (int i = 0; i < graph->traveler_count; ++i) {
        struct traveler_t *other = &graph->travelers[i];
        if (other == self || other->ack_write_fd < 0) {
            continue;
        }
        close(other->ack_write_fd);
        other->ack_write_fd = -1;
    }
}

pid_t traveler_create_subprocess(struct traveler_t *traveler, int index, int write_fd) {
    traveler->traveler_index = index;

    int ack_fds[2];
    if (pipe(ack_fds) == -1) {
        printf("traveler_create_subprocess: ack pipe creation failed.\n");
        return -1;
    }

    const pid_t pid = fork();

    if (pid < 0) {
        printf("traveler_create_subprocess: fork failed.\n");
        close(ack_fds[0]);
        close(ack_fds[1]);
        return pid;
    }

    if (pid == 0) {
        // The child only ever reads acknowledgements, so it drops every write end.
        close(ack_fds[1]);
        close_inherited_ack_fds(traveler);
        const int return_value = traveler_main(traveler, write_fd, ack_fds[0]);
        close(ack_fds[0]);
        exit(return_value);
    }

    close(ack_fds[0]);
    traveler->ack_write_fd = ack_fds[1];
    traveler->subprocess_pid = pid;
    traveler->has_subprocess = TRUE;
    return pid;
}

void traveler_send_ack(const struct traveler_t *traveler, const int node) {
    if (traveler->ack_write_fd < 0) {
        return;
    }

    struct ipc_ack_t ack;
    ack.type = ACK_PROCEED;
    ack.node = node;

    // return value ignored
    write(traveler->ack_write_fd, &ack, sizeof(struct ipc_ack_t));
}

void traveler_destroy_subprocess(struct traveler_t *traveler) {
    // because we return from the traveler if the pipe fails to read then closing
    // the pipe here will clean up any travelers waiting on us anyways.
    if (traveler->ack_write_fd >= 0) {
        close(traveler->ack_write_fd);
        traveler->ack_write_fd = -1;
    }

    if (!traveler->has_subprocess) {
        return;
    }

    traveler->has_subprocess = FALSE;

    if (traveler->subprocess_pid == 0) {
        return;
    }

    errno = 0;
    if (kill(traveler->subprocess_pid, 0) == 0) {
        kill(traveler->subprocess_pid, SIGTERM);
    }
    traveler->subprocess_pid = 0;
}

void traveler_free(struct traveler_t *traveler) {
    traveler_destroy_subprocess(traveler);
    if (traveler->dijkstra_result) {
        free_dijkstra_result(traveler->dijkstra_result);
        free(traveler->dijkstra_result);
        traveler->dijkstra_result = NULL;
    }
}

int traveler_main(struct traveler_t *traveler, int write_fd, int ack_read_fd) {
    if (!dijkstra_compute(traveler->graph, traveler->traveler_index)) {
        return 1;
    }

    struct dijkstra_result_t* res = traveler->dijkstra_result;
    if (!res || res->path_len == 0) {
        return 0;
    }

    const pid_t my_pid = getpid();

    for (int i = 0; i < res->path_len; i++) {
        struct ipc_msg_t msg;
        msg.pid = my_pid;
        msg.traveler_index = traveler->traveler_index;
        msg.type = MSG_ARRIVED;
        msg.current_node = res->path[i];
        msg.next_node = (i < res->path_len - 1) ? res->path[i + 1] : -1;

        // Checking write return value to suppress compiler warnings
        if (write(write_fd, &msg, sizeof(struct ipc_msg_t)) < 0) {
            // Silently ignore or handle write error if needed
        }

        // block until we have permission and just return if the read fails because
        // that can only happen if the pipe is closed (so we need to get cleaned up
        // anyways)
        struct ipc_ack_t ack;
        if (!read_full(ack_read_fd, &ack, sizeof(struct ipc_ack_t))) {
            return 1;
        }

        if (msg.next_node != -1) {
            const int weight = traveler->graph->graph[msg.current_node][msg.next_node];
            usleep(weight * JUMP_DURATION_MS * 1000);
            if (i < res->path_len - 2) {
                usleep(VERTEX_WAIT_MS * 1000);
            }
        }
    }

    struct ipc_msg_t fin_msg;
    fin_msg.pid = my_pid;
    fin_msg.traveler_index = traveler->traveler_index;
    fin_msg.type = MSG_FINISHED;
    fin_msg.current_node = res->path[res->path_len - 1];
    fin_msg.next_node = -1;
    
    if (write(write_fd, &fin_msg, sizeof(struct ipc_msg_t)) < 0) {
        // Silently ignore or handle write error if needed
    }

    close(write_fd);
    return 0;
}
