/*
 * Lab 06 (Weeks 7, 15): Linux File Handling Using System Calls
 * Covers: open(), write(), lseek(), read(), close(), unlink()
 * CSC-301 Operating Systems Lab - WSL 2 Ubuntu
 */
#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void) {
    printf("=== Lab 06: File Handling via POSIX System Calls ===\n");
    const char *path = "/tmp/os_sim_lab06_demo.txt";

    int fd = open(path, O_CREAT | O_RDWR | O_TRUNC, 0644);
    if (fd < 0) {
        perror("open");
        return EXIT_FAILURE;
    }

    const char *text = "CSC-301 Operating Systems: POSIX open/read/write/lseek demo.\n";
    ssize_t written = write(fd, text, strlen(text));
    printf("[write()] Wrote %zd bytes to %s (fd=%d)\n", written, path, fd);

    if (lseek(fd, 0, SEEK_SET) == (off_t)-1) {
        perror("lseek");
        close(fd);
        unlink(path);
        return EXIT_FAILURE;
    }

    char buf[128] = {0};
    ssize_t nread = read(fd, buf, sizeof(buf) - 1);
    printf("[read()]  Read %zd bytes: %s", nread, buf);

    close(fd);
    unlink(path);
    printf("[close()] Closed fd and cleaned up temp file.\n");
    return EXIT_SUCCESS;
}
