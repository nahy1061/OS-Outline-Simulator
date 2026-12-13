/*
 * Lab 07 (Weeks 11-12): Dynamic Memory Allocation in C
 * Covers: malloc(), calloc(), realloc(), free()
 * CSC-301 Operating Systems Lab - WSL 2 Ubuntu
 */
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    printf("=== Lab 07: Dynamic Memory Allocation (malloc/calloc/realloc/free) ===\n");

    int *a = (int *)malloc(4 * sizeof(int));
    int *b = (int *)calloc(4, sizeof(int));
    if (!a || !b) {
        fprintf(stderr, "Allocation failed\n");
        free(a);
        free(b);
        return EXIT_FAILURE;
    }

    for (int i = 0; i < 4; ++i) {
        a[i] = (i + 1) * 10;
    }
    printf("[malloc] ptr=%p values: %d %d %d %d\n", (void *)a, a[0], a[1], a[2], a[3]);
    printf("[calloc] ptr=%p zero-initialized: %d %d %d %d\n", (void *)b, b[0], b[1], b[2], b[3]);

    int *resized = (int *)realloc(a, 6 * sizeof(int));
    if (!resized) {
        free(a);
        free(b);
        return EXIT_FAILURE;
    }
    a = resized;
    a[4] = 50;
    a[5] = 60;
    printf("[realloc] expanded to 6 ints at ptr=%p: %d %d %d %d %d %d\n",
           (void *)a, a[0], a[1], a[2], a[3], a[4], a[5]);

    free(a);
    free(b);
    printf("[free]   Released all heap allocations cleanly.\n");
    return EXIT_SUCCESS;
}
