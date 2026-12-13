/*
 * Lab 03 (Weeks 4, 13, 14): System V Message Queue & Shared Memory
 * Covers: ftok, msgget, msgsnd, msgrcv, shmget, shmat, shmdt, shmctl
 * CSC-301 Operating Systems Lab - WSL 2 Ubuntu
 */
#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>

struct msg_packet {
    long mtype;
    char mtext[128];
};

static void demo_message_queue(key_t key) {
    int msqid = msgget(key, IPC_CREAT | 0666);
    if (msqid == -1) {
        perror("msgget");
        return;
    }

    struct msg_packet pkt;
    pkt.mtype = 1;
    snprintf(pkt.mtext, sizeof(pkt.mtext), "Message Queue payload from PID=%d", getpid());

    if (msgsnd(msqid, &pkt, strlen(pkt.mtext) + 1, 0) == -1) {
        perror("msgsnd");
    } else {
        struct msg_packet recv_pkt;
        if (msgrcv(msqid, &recv_pkt, sizeof(recv_pkt.mtext), 1, 0) != -1) {
            printf("[MsgQueue] Received mtype=%ld: \"%s\"\n", recv_pkt.mtype, recv_pkt.mtext);
        } else {
            perror("msgrcv");
        }
    }
    msgctl(msqid, IPC_RMID, NULL);
}

static void demo_shared_memory(key_t key) {
    int shmid = shmget(key, 256, IPC_CREAT | 0666);
    if (shmid == -1) {
        perror("shmget");
        return;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        shmctl(shmid, IPC_RMID, NULL);
        return;
    }

    if (pid == 0) {
        char *ptr = (char *)shmat(shmid, NULL, 0);
        if (ptr == (char *)-1) {
            perror("child shmat");
            _exit(1);
        }
        snprintf(ptr, 256, "Shared data written by Child PID=%d", getpid());
        shmdt(ptr);
        _exit(0);
    } else {
        wait(NULL);
        char *ptr = (char *)shmat(shmid, NULL, 0);
        if (ptr == (char *)-1) {
            perror("parent shmat");
        } else {
            printf("[SharedMem] Parent read after shmat(): \"%s\"\n", ptr);
            shmdt(ptr);
        }
        shmctl(shmid, IPC_RMID, NULL);
    }
}

int main(void) {
    printf("=== Lab 03: SysV Message Queues & Shared Memory ===\n");
    key_t msg_key = ftok("/tmp", 'M');
    key_t shm_key = ftok("/tmp", 'S');
    if (msg_key == -1 || shm_key == -1) {
        perror("ftok");
        return EXIT_FAILURE;
    }
    demo_message_queue(msg_key);
    demo_shared_memory(shm_key);
    return EXIT_SUCCESS;
}
