/*
 * Lab 01 (Week 3): fork(), getpid(), getppid(), wait(), sleep()
 * CSC-301 Operating Systems Lab - WSL 2 Ubuntu
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
    printf("=== Lab 01: Process Creation with fork(), wait(), sleep() ===\n");
    printf("[Parent Before Fork] PID=%d, PPID=%d\n", getpid(), getppid());
    fflush(stdout);

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork failed");
        return EXIT_FAILURE;
    }

    if (pid == 0) {
        /* Child process */
        printf("[Child]  PID=%d, PPID=%d (sleeping 1 second...)\n", getpid(), getppid());
        fflush(stdout);
        sleep(1);
        printf("[Child]  Woke up and exiting with status 42.\n");
        fflush(stdout);
        _exit(42);
    } else {
        /* Parent process */
        int status = 0;
        printf("[Parent] Created child PID=%d. Waiting for child...\n", pid);
        pid_t finished = wait(&status);
        if (finished > 0 && WIFEXITED(status)) {
            printf("[Parent] Child %d exited normally with code %d.\n",
                   finished, WEXITSTATUS(status));
        }
    }
    return EXIT_SUCCESS;
}
