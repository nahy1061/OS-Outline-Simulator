/*
 * Lab 05 (Week 8): System V Semaphores (semget, semctl, semop)
 * Includes Bounded-Buffer synchronization across forked producer/consumer processes.
 * CSC-301 Operating Systems Lab - WSL 2 Ubuntu
 */
#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>

#define BUF_SIZE 3
#define NUM_ITEMS 5

enum { SEM_MUTEX = 0, SEM_EMPTY = 1, SEM_FULL = 2 };

union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

struct shared_ring {
    int items[BUF_SIZE];
    int in;
    int out;
};

static void sem_wait_op(int semid, int idx) {
    struct sembuf op = {(unsigned short)idx, -1, 0};
    if (semop(semid, &op, 1) == -1) {
        perror("semop wait");
        exit(EXIT_FAILURE);
    }
}

static void sem_signal_op(int semid, int idx) {
    struct sembuf op = {(unsigned short)idx, +1, 0};
    if (semop(semid, &op, 1) == -1) {
        perror("semop signal");
        exit(EXIT_FAILURE);
    }
}

int main(void) {
    printf("=== Lab 05: SysV Semaphores (semget/semctl/semop) Bounded Buffer ===\n");
    key_t key = ftok("/tmp", 'B');
    int semid = semget(key, 3, IPC_CREAT | 0666);
    int shmid = shmget(key, sizeof(struct shared_ring), IPC_CREAT | 0666);
    if (semid == -1 || shmid == -1) {
        perror("semget/shmget");
        return EXIT_FAILURE;
    }

    union semun arg;
    arg.val = 1;
    semctl(semid, SEM_MUTEX, SETVAL, arg);
    arg.val = BUF_SIZE;
    semctl(semid, SEM_EMPTY, SETVAL, arg);
    arg.val = 0;
    semctl(semid, SEM_FULL, SETVAL, arg);

    struct shared_ring *ring = (struct shared_ring *)shmat(shmid, NULL, 0);
    ring->in = 0;
    ring->out = 0;
    fflush(stdout);

    pid_t pid = fork();
    if (pid == 0) {
        /* Consumer child */
        for (int i = 0; i < NUM_ITEMS; ++i) {
            sem_wait_op(semid, SEM_FULL);
            sem_wait_op(semid, SEM_MUTEX);
            int val = ring->items[ring->out];
            printf("[Consumer] Consumed %d from slot %d\n", val, ring->out);
            fflush(stdout);
            ring->out = (ring->out + 1) % BUF_SIZE;
            sem_signal_op(semid, SEM_MUTEX);
            sem_signal_op(semid, SEM_EMPTY);
        }
        shmdt(ring);
        _exit(0);
    } else {
        /* Producer parent */
        for (int i = 1; i <= NUM_ITEMS; ++i) {
            sem_wait_op(semid, SEM_EMPTY);
            sem_wait_op(semid, SEM_MUTEX);
            ring->items[ring->in] = i * 10;
            printf("[Producer] Produced %d into slot %d\n", i * 10, ring->in);
            fflush(stdout);
            ring->in = (ring->in + 1) % BUF_SIZE;
            sem_signal_op(semid, SEM_MUTEX);
            sem_signal_op(semid, SEM_FULL);
        }
        wait(NULL);
        shmdt(ring);
        shmctl(shmid, IPC_RMID, NULL);
        semctl(semid, 0, IPC_RMID);
    }
    return EXIT_SUCCESS;
}
