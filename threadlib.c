#include <stdio.h>
#include <stdlib.h>
#include "threadlib.h"

// Worker thread
void* worker(void *arg) {
    threadpool_t *pool = (threadpool_t *)arg;

    while (1) {
        pthread_mutex_lock(&pool->lock);

        while (pool->task_queue == NULL && !pool->shutdown) {
            pthread_cond_wait(&pool->notify, &pool->lock);
        }

        if (pool->shutdown && pool->task_queue == NULL) {
            pthread_mutex_unlock(&pool->lock);
            pthread_exit(NULL);
        }

        task_t *task = pool->task_queue;

        if (task != NULL) {
            pool->task_queue = task->next;
            pool->queue_size--;
        }

        pthread_mutex_unlock(&pool->lock);

        if (task) {
            task->function(task->arg);

            pthread_mutex_lock(&pool->lock);
            pool->tasks_completed++;

            if (pool->tasks_completed == pool->tasks_total) {
                pthread_cond_signal(&pool->finished);
            }

            pthread_mutex_unlock(&pool->lock);

            free(task);
        }
    }
}

// Create thread pool
threadpool_t* threadpool_create(int num_threads) {
    threadpool_t *pool = malloc(sizeof(threadpool_t));

    if (!pool) {
        printf("[ERROR] Memory allocation failed\n");
        exit(1);
    }

    pool->thread_count = num_threads;
    pool->shutdown = 0;
    pool->task_queue = NULL;
    pool->queue_size = 0;

    pool->tasks_total = 0;
    pool->tasks_completed = 0;

    pthread_mutex_init(&pool->lock, NULL);
    pthread_cond_init(&pool->notify, NULL);
    pthread_cond_init(&pool->finished, NULL);

    pool->threads = malloc(sizeof(pthread_t) * num_threads);

    for (int i = 0; i < num_threads; i++) {
        if (pthread_create(&pool->threads[i], NULL, worker, pool) != 0) {
            printf("[ERROR] Thread creation failed\n");
            exit(1);
        }
    }

    return pool;
}

// Add task (priority-based)
int threadpool_add_task(threadpool_t *pool,
                        void (*function)(void *),
                        void *arg,
                        int priority) {

    if (pool->queue_size >= MAX_QUEUE) {
        printf("[WARNING] Queue full. Task rejected.\n");
        return -1;
    }

    task_t *task = malloc(sizeof(task_t));
    if (!task) return -1;

    task->function = function;
    task->arg = arg;
    task->priority = priority;
    task->next = NULL;

    pthread_mutex_lock(&pool->lock);

    // Insert by priority
    if (pool->task_queue == NULL || pool->task_queue->priority < priority) {
        task->next = pool->task_queue;
        pool->task_queue = task;
    } else {
        task_t *temp = pool->task_queue;
        while (temp->next && temp->next->priority >= priority) {
            temp = temp->next;
        }
        task->next = temp->next;
        temp->next = task;
    }

    pool->queue_size++;
    pool->tasks_total++;

    pthread_cond_signal(&pool->notify);
    pthread_mutex_unlock(&pool->lock);

    return 0;
}

// Wait until all tasks finish
void threadpool_wait(threadpool_t *pool) {
    pthread_mutex_lock(&pool->lock);

    while (pool->tasks_completed < pool->tasks_total) {
        pthread_cond_wait(&pool->finished, &pool->lock);
    }

    pthread_mutex_unlock(&pool->lock);
}

// Destroy thread pool
void threadpool_destroy(threadpool_t *pool) {
    pthread_mutex_lock(&pool->lock);
    pool->shutdown = 1;

    pthread_cond_broadcast(&pool->notify);
    pthread_mutex_unlock(&pool->lock);

    for (int i = 0; i < pool->thread_count; i++) {
        pthread_join(pool->threads[i], NULL);
    }

    free(pool->threads);

    pthread_mutex_destroy(&pool->lock);
    pthread_cond_destroy(&pool->notify);
    pthread_cond_destroy(&pool->finished);

    free(pool);
}