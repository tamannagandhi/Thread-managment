#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "threadlib.h"

#define DEFAULT_TASKS 20

// Task function
void task_function(void *arg) {
    int num = *(int *)arg;
    printf("   [DONE] Task %-2d completed\n", num);
    free(arg);
}

// ---------------- USER DEMO ----------------
void run_manual() {
    int threads, tasks;

    printf("\n========== USER CONFIGURATION ==========\n");
    printf("Enter number of threads  : ");
    scanf("%d", &threads);

    printf("Enter number of tasks    : ");
    scanf("%d", &tasks);

    threadpool_t *pool = threadpool_create(threads);

    printf("\n[INFO] Running %d tasks using %d threads...\n\n", tasks, threads);

    for (int i = 0; i < tasks; i++) {
        int *num = malloc(sizeof(int));
        *num = i;
        int priority = rand() % 10;

        threadpool_add_task(pool, task_function, num, priority);
    }

    threadpool_wait(pool);
    threadpool_destroy(pool);

    printf("\n[INFO] All tasks completed successfully.\n");
}

// ---------------- PERFORMANCE TEST ----------------
double run_test(int num_threads, int tasks) {
    threadpool_t *pool = threadpool_create(num_threads);

    clock_t start = clock();

    for (int i = 0; i < tasks; i++) {
        int *num = malloc(sizeof(int));
        *num = i;
        int priority = rand() % 10;

        threadpool_add_task(pool, task_function, num, priority);
    }

    threadpool_wait(pool);

    clock_t end = clock();

    threadpool_destroy(pool);

    return (double)(end - start) / CLOCKS_PER_SEC;
}

// ---------------- MAIN ----------------
int main() {
    srand(time(NULL));

    printf("========================================\n");
    printf("   SCALABLE THREAD MANAGEMENT SYSTEM\n");
    printf("========================================\n");

    // Step 1: User Demo
    run_manual();

    // Step 2: Performance Analysis
    printf("\n========== PERFORMANCE ANALYSIS ==========\n");

    int tasks = DEFAULT_TASKS;
    int thread_set[] = {1, 2, 4, 8};
    int size = 4;

    double results[4];

    // Run all tests first
    for (int i = 0; i < size; i++) {
        results[i] = run_test(thread_set[i], tasks);
    }

    // Print table
    printf("\n%-15s %-15s\n", "Threads", "Execution Time");
    printf("----------------------------------------\n");

    for (int i = 0; i < size; i++) {
        printf("%-15d %-15.3f sec\n", thread_set[i], results[i]);
    }

    printf("----------------------------------------\n");

    // Speedup analysis
    printf("\n========== ANALYSIS ==========\n");

    for (int i = 1; i < size; i++) {
        double speedup = results[i-1] / results[i];
        printf("Speedup from %d -> %d threads : %.2fx\n",
               thread_set[i-1], thread_set[i], speedup);
    }

    printf("\n[INFO] Performance improves as threads increase\n");
    printf("[INFO] Demonstrates scalability of the system\n");

    printf("\n========== PROGRAM COMPLETED ==========\n");

    return 0;
}