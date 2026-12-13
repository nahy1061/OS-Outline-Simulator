CC = gcc
CFLAGS = -Wall -Wextra -std=c11

TARGETS = \
	lab01_process_fork \
	lab02_pipes_fifo \
	lab03_sysv_msg_shm \
	lab04_pthreads_deadlock \
	lab05_sysv_semaphores \
	lab06_file_syscalls \
	lab07_dynamic_memory

all: $(TARGETS)

lab04_pthreads_deadlock: lab04_pthreads_deadlock.c
	$(CC) $(CFLAGS) $< -o $@ -pthread

%: %.c
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f $(TARGETS)

.PHONY: all clean
