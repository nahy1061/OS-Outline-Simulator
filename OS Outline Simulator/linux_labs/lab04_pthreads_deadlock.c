/*
 * Lab 04 (Weeks 5, 10): POSIX Threads (pthread) & Circular-Wait Deadlock Demo
 * CSC-301 Operating Systems Lab - WSL 2 Ubuntu
 */
#define _POSIX_C_SOURCE 200809L
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

static pthread_mutex_t res_a = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t res_b = PTHREAD_MUTEX_INITIALIZER;

static void sleep_ms(long ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static void *worker_basic(void *arg) {
    int id = *(int *)arg;
    printf("[pthread #%d] Running in thread TID=%lu\n", id, (unsigned long)pthread_self());
    return NULL;
}

static void *thread_1_circular(void *arg) {
    (void)arg;
    pthread_mutex_lock(&res_a);
    printf("[Thread 1] Locked Resource A; now requesting Resource B...\n");
    sleep_ms(100);

    /* Use timedlock so the educational demo reports the deadlock instead of hanging forever */
    struct timespec timeout;
    clock_gettime(CLOCK_REALTIME, &timeout);
    timeout.tv_sec += 1;

    if (pthread_mutex_timedlock(&res_b, &timeout) == 0) {
        printf("[Thread 1] Acquired Resource B!\n");
        pthread_mutex_unlock(&res_b);
    } else {
        printf("[Thread 1] TIMEOUT waiting for Resource B -> Circular Wait detected!\n");
        sleep_ms(150);
    }
    pthread_mutex_unlock(&res_a);
    return NULL;
}

static void *thread_2_circular(void *arg) {
    (void)arg;
    pthread_mutex_lock(&res_b);
    printf("[Thread 2] Locked Resource B; now requesting Resource A...\n");
    sleep_ms(100);

    struct timespec timeout;
    clock_gettime(CLOCK_REALTIME, &timeout);
    timeout.tv_sec += 1;

    if (pthread_mutex_timedlock(&res_a, &timeout) == 0) {
        printf("[Thread 2] Acquired Resource A!\n");
        pthread_mutex_unlock(&res_a);
    } else {
        printf("[Thread 2] TIMEOUT waiting for Resource A -> Circular Wait detected!\n");
    }
    pthread_mutex_unlock(&res_b);
    return NULL;
}

int main(void) {
    printf("=== Lab 04: POSIX Threads (pthreads) & Circular Wait Demo ===\n");

    pthread_t basic[2];
    int ids[2] = {1, 2};
    for (int i = 0; i < 2; ++i) {
        pthread_create(&basic[i], NULL, worker_basic, &ids[i]);
    }
    for (int i = 0; i < 2; ++i) {
        pthread_join(basic[i], NULL);
    }

    printf("\n--- 2-Thread / 2-Resource Circular Wait Simulation ---\n");
    pthread_t t1, t2;
    pthread_create(&t1, NULL, thread_1_circular, NULL);
    pthread_create(&t2, NULL, thread_2_circular, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("Demo finished cleanly (timedlock prevented infinite process hang).\n");
    return EXIT_SUCCESS;
}
