#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

#define MAX_TASKS 100

typedef struct Task {
    char name[50];
    int priority;
} Task;

typedef struct PriorityQueue {
    Task tasks[MAX_TASKS];
    int size;
    pthread_mutex_t mutex;
    pthread_cond_t cond;
} PriorityQueue;

PriorityQueue pq;
int stop_scheduler = 0;

void swap(Task* a, Task* b) {
    Task temp = *a;
    *a = *b;
    *b = temp;
}

void pq_init(PriorityQueue* pq) {
    pq->size = 0;
    pthread_mutex_init(&pq->mutex, NULL);
    pthread_cond_init(&pq->cond, NULL);
}

void pq_push(PriorityQueue* pq, Task task) {
    pthread_mutex_lock(&pq->mutex);
    if (pq->size >= MAX_TASKS) {
        pthread_mutex_unlock(&pq->mutex);
        return;
    }
    pq->tasks[pq->size] = task;
    int idx = pq->size;
    pq->size++;

    // Min-heap bubble up based on priority (lower priority integer is higher priority)
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (pq->tasks[parent].priority <= pq->tasks[idx].priority)
            break;
        swap(&pq->tasks[parent], &pq->tasks[idx]);
        idx = parent;
    }
    pthread_cond_signal(&pq->cond);
    pthread_mutex_unlock(&pq->mutex);
}

int pq_pop(PriorityQueue* pq, Task* task) {
    pthread_mutex_lock(&pq->mutex);

    while (pq->size == 0 && !stop_scheduler) {
        pthread_cond_wait(&pq->cond, &pq->mutex);
    }
    if (stop_scheduler && pq->size == 0) {
        pthread_mutex_unlock(&pq->mutex);
        return 0; // no more tasks
    }
    *task = pq->tasks[0];
    pq->tasks[0] = pq->tasks[pq->size - 1];
    pq->size--;

    // Min-heap bubble down
    int idx = 0;
    while (1) {
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;
        int smallest = idx;
        if (left < pq->size && pq->tasks[left].priority < pq->tasks[smallest].priority) {
            smallest = left;
        }
        if (right < pq->size && pq->tasks[right].priority < pq->tasks[smallest].priority) {
            smallest = right;
        }
        if (smallest == idx)
            break;
        swap(&pq->tasks[idx], &pq->tasks[smallest]);
        idx = smallest;
    }
    pthread_mutex_unlock(&pq->mutex);
    return 1;
}

void* worker_func(void* arg) {
    while (1) {
        Task task;
        int has_task = pq_pop(&pq, &task);
        if (!has_task)
            break; // No more tasks and scheduler stopped
        printf("Executing %s\n", task.name);
        usleep(100000); // Simulate task execution delay
    }
    return NULL;
}

typedef struct TaskScheduler {
    int n_workers;
    pthread_t* workers;
} TaskScheduler;

void TaskScheduler_init(TaskScheduler* scheduler, int n_workers) {
    pq_init(&pq);
    scheduler->n_workers = n_workers;
    scheduler->workers = malloc(sizeof(pthread_t) * n_workers);
    stop_scheduler = 0;
}

void TaskScheduler_addTask(TaskScheduler* scheduler, const char* name, int priority) {
    Task t;
    strncpy(t.name, name, sizeof(t.name));
    t.name[sizeof(t.name) - 1] = '\0';
    t.priority = priority;
    pq_push(&pq, t);
}

void TaskScheduler_start(TaskScheduler* scheduler) {
    for (int i = 0; i < scheduler->n_workers; i++) {
        pthread_create(&scheduler->workers[i], NULL, worker_func, NULL);
    }
    for (int i = 0; i < scheduler->n_workers; i++) {
        pthread_join(scheduler->workers[i], NULL);
    }
}

void TaskScheduler_stop(TaskScheduler* scheduler) {
    pthread_mutex_lock(&pq.mutex);
    stop_scheduler = 1;
    pthread_cond_broadcast(&pq.cond);
    pthread_mutex_unlock(&pq.mutex);
}

void TaskScheduler_destroy(TaskScheduler* scheduler) {
    free(scheduler->workers);
    pthread_mutex_destroy(&pq.mutex);
    pthread_cond_destroy(&pq.cond);
}

int main() {
    TaskScheduler scheduler;
    TaskScheduler_init(&scheduler, 3);

    // TaskScheduler_start(&scheduler);

    TaskScheduler_addTask(&scheduler, "Task A", 2);
    TaskScheduler_addTask(&scheduler, "Task B", 1);
    TaskScheduler_addTask(&scheduler, "Task C", 3);
    TaskScheduler_addTask(&scheduler, "Task D", 2);
    TaskScheduler_addTask(&scheduler, "Task E", 1);

    TaskScheduler_start(&scheduler);
    TaskScheduler_stop(&scheduler);
    TaskScheduler_destroy(&scheduler);

    return 0;
}
