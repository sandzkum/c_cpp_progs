/*
Here is a simple C program implementing a thread-safe concurrent API counter using POSIX threads.
The counter tracks how many times an API is called concurrently by multiple threads, with proper synchronization to avoid race conditions:*/

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct
{
    int count;
    pthread_mutex_t mutex;
} APICounter;

void APICounter_init(APICounter *counter)
{
    counter->count = 0;
    pthread_mutex_init(&counter->mutex, NULL);
}

void APICounter_increment(APICounter *counter)
{
    pthread_mutex_lock(&counter->mutex);
    counter->count++;
    pthread_mutex_unlock(&counter->mutex);
}

void APICounter_decrement(APICounter *counter)
{
    pthread_mutex_lock(&counter->mutex);
    counter->count--;
    pthread_mutex_unlock(&counter->mutex);
}

int APICounter_getCount(APICounter *counter)
{
    pthread_mutex_lock(&counter->mutex);
    int current = counter->count;
    pthread_mutex_unlock(&counter->mutex);
    return current;
}

// Simulate API call
void *api_call(void *arg)
{
    APICounter *counter = (APICounter *)arg;

    APICounter_increment(counter);
    printf("API called, current count: %d\n", APICounter_getCount(counter));

    // Simulate some work in the API
    usleep(100000);

    APICounter_decrement(counter);
    return NULL;
}

int main()
{
    APICounter counter;
    APICounter_init(&counter);

    const int N = 5; // Number of concurrent calls
    pthread_t threads[N];

    for (int i = 0; i < N; i++)
    {
        pthread_create(&threads[i], NULL, api_call, &counter);
    }

    for (int i = 0; i < N; i++)
    {
        pthread_join(threads[i], NULL);
    }

    printf("Final API call count: %d\n", APICounter_getCount(&counter));
    pthread_mutex_destroy(&counter.mutex);

    return 0;
}
