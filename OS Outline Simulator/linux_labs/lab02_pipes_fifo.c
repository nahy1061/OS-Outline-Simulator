/*
 * Lab 02 (Week 7): Unnamed Pipes (pipe) and Named Pipes / FIFOs (mkfifo)
 * CSC-301 Operating Systems Lab - WSL 2 Ubuntu
 */
#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static void demo_unnamed_pipe(void) {
    int fd[2];
    if (pipe(fd) == -1) {
        perror("pipe");
        return;
    }

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        close(fd[0]);
        close(fd[1]);
        return;
    }

    if (pid == 0) {
        close(fd[1]);
        char buf[128] = {0};
        ssize_t n = read(fd[0], buf, sizeof(buf) - 1);
        if (n > 0) {
            printf("[Unnamed Pipe Child PID=%d] Received: \"%s\"\n", getpid(), buf);
        }
        fflush(stdout);
        close(fd[0]);
        _exit(0);
    } else {
        close(fd[0]);
        const char *msg = "Hello from parent via unnamed pipe()!";
        write(fd[1], msg, strlen(msg));
        close(fd[1]);
        wait(NULL);
    }
}

static void demo_named_fifo(void) {
    const char *fifo_path = "/tmp/os_sim_lab02_fifo";
    unlink(fifo_path);
    if (mkfifo(fifo_path, 0666) == -1) {
        perror("mkfifo");
        return;
    }

    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        unlink(fifo_path);
        return;
    }

    if (pid == 0) {
        int rfd = open(fifo_path, O_RDONLY);
        if (rfd >= 0) {
            char buf[128] = {0};
            ssize_t n = read(rfd, buf, sizeof(buf) - 1);
            if (n > 0) {
                printf("[Named FIFO Reader PID=%d] Received: \"%s\"\n", getpid(), buf);
            }
            close(rfd);
        }
        fflush(stdout);
        _exit(0);
    } else {
        int wfd = open(fifo_path, O_WRONLY);
        if (wfd >= 0) {
            const char *msg = "Hello via named FIFO mkfifo()!";
            write(wfd, msg, strlen(msg));
            close(wfd);
        }
        wait(NULL);
        unlink(fifo_path);
    }
}

int main(void) {
    printf("=== Lab 02: Unnamed Pipe & Named Pipe (FIFO) IPC ===\n");
    demo_unnamed_pipe();
    demo_named_fifo();
    return EXIT_SUCCESS;
}
