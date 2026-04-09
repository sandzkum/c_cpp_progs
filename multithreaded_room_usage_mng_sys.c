/*
The scheduling logic for the Multithreaded Room Usage Management System can be summarized as:

Separate Democrats (D) and Republicans (R) into their respective queues.

At each allocation time, pick the group with the longer queue (to prioritize the larger waiting group for fairness).

Allocate up to 3 people from that group to the room.

The room usage duration equals the maximum usage time among the allocated individuals.

Repeat until all people are served.

The sample schedule from the example queue ["D1", "D2", "R1", "R2", "D3", "D4", "R3"] with their usage times is:

Time 0 to 4s: Room used by [D1, D2, D3]

Time 4 to 9s: Room used by [R1, R2, R3]

Time 9 to 15s: Room used by [D4]

Next, I will implement this logic with multithreaded C code using pthreads that obeys the constraints including:

Room capacity 3

Homogeneous group usage at a time

Queue management and fairness

Variable usage time per person (f(N))
*/



#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>

// Maximum room capacity
#define ROOM_CAPACITY 3

// Maximum queue size
#define MAX_QUEUE 100

// Structure to represent a person
typedef struct {
    char name[10];    // e.g. "D1" or "R3"
    int usage_time;   // time in seconds
    char group;       // 'D' or 'R'
} Person;

// Queue structure
typedef struct {
    Person people[MAX_QUEUE];
    int front;
    int rear;
    int size;
} Queue;

// Shared resources
Queue D_queue, R_queue;
int total_people = 0;

// Room state
int room_occupants = 0;
char current_group = 'N'; // 'D', 'R' or 'N' (none)
pthread_mutex_t room_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t room_cond = PTHREAD_COND_INITIALIZER;

// Function to initialize queue
void init_queue(Queue *q) {
    q->front = 0;
    q->rear = -1;
    q->size = 0;
}

// Enqueue person to queue
void enqueue(Queue *q, Person p) {
    if(q->size == MAX_QUEUE) return; // queue full
    q->rear = (q->rear + 1) % MAX_QUEUE;
    q->people[q->rear] = p;
    q->size++;
}

// Dequeue person from queue
Person dequeue(Queue *q) {
    Person p = {"", 0, 'N'};
    if(q->size == 0) return p;
    p = q->people[q->front];
    q->front = (q->front + 1) % MAX_QUEUE;
    q->size--;
    return p;
}

// Peek person at front of queue
Person peek(Queue *q) {
    if(q->size == 0) {
        Person p = {"", 0, 'N'};
        return p;
    }
    return q->people[q->front];
}

// Check if queue empty
int is_empty(Queue *q) {
    return (q->size == 0);
}

// Function f(N) - returns usage time based on person's name
int usage_time_function(char *name) {
    // For demo/example, map hardcoded usage times:
    if(strcmp(name, "D1") == 0) return 3;
    if(strcmp(name, "D2") == 0) return 4;
    if(strcmp(name, "D3") == 0) return 2;
    if(strcmp(name, "D4") == 0) return 6;
    if(strcmp(name, "R1") == 0) return 5;
    if(strcmp(name, "R2") == 0) return 3;
    if(strcmp(name, "R3") == 0) return 4;
    // Default
    return 1;
}

// Thread arg structure for each person
typedef struct {
    Person p;
    int start_time;
} ThreadArg;

int global_time = 0;

// Function for person usage (thread)
void *person_use_room(void *arg) {
    ThreadArg *targ = (ThreadArg *)arg;
    Person p = targ->p;

    pthread_mutex_lock(&room_mutex);

    // Wait until room is free for person's group and enough capacity is available
    while ((current_group != 'N' && current_group != p.group) || room_occupants >= ROOM_CAPACITY) {
        pthread_cond_wait(&room_cond, &room_mutex);
    }

    // Occupy the room
    if (current_group == 'N') {
        current_group = p.group;
    }
    room_occupants++;

    pthread_mutex_unlock(&room_mutex);

    // Simulate usage time
    printf("Time %d: %s enters room\n", global_time, p.name);

    sleep(p.usage_time);

    pthread_mutex_lock(&room_mutex);

    room_occupants--;
    printf("Time %d: %s leaves room\n", global_time + p.usage_time, p.name);

    if (room_occupants == 0) {
        current_group = 'N'; // room empty
    }

    pthread_cond_broadcast(&room_cond);
    pthread_mutex_unlock(&room_mutex);

    free(targ);
    return NULL;
}

// Scheduler thread: manages queuing and starts person threads fairly and efficiently
void *scheduler(void *arg) {
    pthread_t threads[MAX_QUEUE];
    int thread_idx = 0;

    while (!is_empty(&D_queue) || !is_empty(&R_queue)) {
        pthread_mutex_lock(&room_mutex);

        // Choose group with longer queue or alternate fairly
        int d_size = D_queue.size;
        int r_size = R_queue.size;
        char chosen_group = 'N';

        if (d_size > r_size) chosen_group = 'D';
        else if (r_size > d_size) chosen_group = 'R';
        else if (d_size > 0) chosen_group = 'D';  // tie-breaker to D

        if (chosen_group == 'N') {
            pthread_mutex_unlock(&room_mutex);
            break; // queues empty
        }

        // Allocate up to ROOM_CAPACITY people from chosen group
        Person allocated[ROOM_CAPACITY];
        int allocated_count = 0;
        int max_usage_time = 0;

        Queue *q = (chosen_group == 'D') ? &D_queue : &R_queue;

        while (allocated_count < ROOM_CAPACITY && !is_empty(q)) {
            Person p = dequeue(q);
            allocated[allocated_count++] = p;
            if (p.usage_time > max_usage_time) max_usage_time = p.usage_time;
        }

        // Set current_group before releasing mutex so threads can enter
        current_group = chosen_group;
        room_occupants = 0;

        pthread_mutex_unlock(&room_mutex);

        // Create threads for allocated people
        printf("Time %d - %d: Room used by [%c", global_time, global_time + max_usage_time, chosen_group);
        for (int i = 0; i < allocated_count; i++) {
            printf("%s%s", (i > 0) ? ", " : "", allocated[i].name);
        }
        printf("]\n");

        // Launch threads
        for (int i = 0; i < allocated_count; i++) {
            ThreadArg *targ = malloc(sizeof(ThreadArg));
            targ->p = allocated[i];
            targ->start_time = global_time;

            pthread_create(&threads[thread_idx++], NULL, person_use_room, targ);
        }

        // Wait for max usage time (simulate room usage time)
        sleep(max_usage_time);
        global_time += max_usage_time;

        // Wait for all threads just created (allocated_count) to finish usage
        for (int i = thread_idx - allocated_count; i < thread_idx; i++) {
            pthread_join(threads[i], NULL);
        }

        // Clear current group after usage done
        pthread_mutex_lock(&room_mutex);
        current_group = 'N';
        pthread_mutex_unlock(&room_mutex);
    }

    return NULL;
}

int main() {
    // Initialize queues
    init_queue(&D_queue);
    init_queue(&R_queue);

    // Input queue - demo example 1:
    // Queue = ["D1", "D2", "R1", "R2", "D3", "D4", "R3"]
    const char *input_names[] = {"D1", "D2", "R1", "R2", "D3", "D4", "R3"};
    int n = sizeof(input_names)/sizeof(input_names[0]);

    // Populate queues with usage times
    for (int i = 0; i < n; i++) {
        Person p;
        strcpy(p.name, input_names[i]);
        p.group = (p.name[0] == 'D') ? 'D' : 'R';
        p.usage_time = usage_time_function(p.name);
        if (p.group == 'D')
            enqueue(&D_queue, p);
        else
            enqueue(&R_queue, p);
    }

    // Start scheduler thread
    pthread_t sched_thread;
    pthread_create(&sched_thread, NULL, scheduler, NULL);

    // Wait for scheduler to finish
    pthread_join(sched_thread, NULL);

    printf("All people served.\n");

    return 0;
}
