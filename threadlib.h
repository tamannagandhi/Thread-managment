#ifndef THREADLIB_H
#define THREADLIB_H

#include <pthread.h>

#define MAX_QUEUE 1000

// Task structure
typedef struct task {
    void (*function)(void *);
    void *arg;
    int priority;
    struct task *next;
} task_t;

// Thread pool structure
typedef struct {
    pthread_t *threads;
    int thread_count;

    task_t *task_queue;

    pthread_mutex_t lock;
    pthread_cond_t notify;

    // NEW (for proper waiting)
    pthread_cond_t finished;
    int tasks_total;
    int tasks_completed;

    int shutdown;
    int queue_size;
} threadpool_t;

// Functions
threadpool_t* threadpool_create(int num_threads);

int threadpool_add_task(threadpool_t *pool,
                        void (*function)(void *),
                        void *arg,
                        int priority);

void threadpool_wait(threadpool_t *pool);

void threadpool_destroy(threadpool_t *pool);

#endif