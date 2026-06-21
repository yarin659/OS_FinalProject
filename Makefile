CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Isrc -D_POSIX_C_SOURCE=200809L
LDFLAGS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

TARGET_SIM = sim

CORE_SRCS = src/core/graph.c src/core/dijkstra.c src/core/traveler.c src/core/vertex_lock.c src/core/scheduler.c
RENDER_SRCS = src/render/draw.c
ANIM_SRCS = src/app/anim.c
SOURCES = src/app/main.c $(CORE_SRCS) $(RENDER_SRCS) $(ANIM_SRCS)

milestone6:
	$(CC) $(CFLAGS) -O3 $(SOURCES) -o $(TARGET_SIM) $(LDFLAGS)

milestone7: clean
	$(CC) $(CFLAGS) -O3 $(SOURCES) -o $(TARGET_SIM) $(LDFLAGS)

clean:
	rm -f $(TARGET_SIM) *.o src/core/*.o src/render/*.o src/app/*.o

.PHONY: milestone6 milestone7 clean
