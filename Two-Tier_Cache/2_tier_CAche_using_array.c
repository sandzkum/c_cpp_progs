
//https://www.perplexity.ai/search/write-a-c-program-1560-multith-tvUPSC9LTKuJ_ARY7IpRVA#2
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>

// Simulated distributed lock (replace with Redis SETNX/Redlock in real distributed systems)
pthread_mutex_t distributed_lock = PTHREAD_MUTEX_INITIALIZER;

// Local per-key mutexes and condition variables for thread sync
#define CACHE_SIZE 100
pthread_mutex_t local_cache_mutexes[CACHE_SIZE];
pthread_cond_t local_cache_conds[CACHE_SIZE];
int local_refresh_in_progress[CACHE_SIZE];

char *local_cache[CACHE_SIZE];
char *distributed_cache[CACHE_SIZE];

// Simulate fetching data from upstream source (e.g., DB or remote)
char* fetch_from_upstream(int key) {
    char *value = malloc(32);
    snprintf(value, 32, "upstream_data_for_key_%d", key);
    printf("Fetched from upstream for key %d: %s\n", key, value);
    return value;
}

// Simulate writing data to upstream source (e.g., DB or remote)
void write_to_upstream(int key, const char *value) {
    // In real scenario, asynchronously or synchronously write to upstream
    printf("Wrote to upstream for key %d: %s\n", key, value);
}

// Check if local cache has key
bool local_cache_has(int key) {
    pthread_mutex_lock(&local_cache_mutexes[key]);
    bool has = (local_cache[key] != NULL);
    pthread_mutex_unlock(&local_cache_mutexes[key]);
    return has;
}

// Get value from local cache
char* local_cache_get(int key) {
    pthread_mutex_lock(&local_cache_mutexes[key]);
    char *val = local_cache[key] ? strdup(local_cache[key]) : NULL;
    pthread_mutex_unlock(&local_cache_mutexes[key]);
    return val;
}

// Set value to local cache
void local_cache_set(int key, const char *value) {
    pthread_mutex_lock(&local_cache_mutexes[key]);
    if (local_cache[key]) {
        free(local_cache[key]);
    }
    local_cache[key] = strdup(value);
    pthread_mutex_unlock(&local_cache_mutexes[key]);
}

// Check if distributed cache has key
bool distributed_cache_has(int key) {
    bool has = false;
    pthread_mutex_lock(&distributed_lock);
    has = (distributed_cache[key] != NULL);
    pthread_mutex_unlock(&distributed_lock);
    return has;
}

// Get value from distributed cache
char* distributed_cache_get(int key) {
    pthread_mutex_lock(&distributed_lock);
    char *val = distributed_cache[key] ? strdup(distributed_cache[key]) : NULL;
    pthread_mutex_unlock(&distributed_lock);
    return val;
}

// Set value to distributed cache
void distributed_cache_set(int key, const char *value) {
    pthread_mutex_lock(&distributed_lock);
    if (distributed_cache[key]) {
        free(distributed_cache[key]);
    }
    distributed_cache[key] = strdup(value);
    printf("Distributed cache set for key %d: %s\n", key, value);
    pthread_mutex_unlock(&distributed_lock);
}

// Refresh local cache with synchronization: only one thread per instance refreshes local cache
// Also synchronize the distributed cache refresh globally
void refresh_local_cache(int key) {
    pthread_mutex_lock(&local_cache_mutexes[key]);
    if (!local_refresh_in_progress[key]) {
        local_refresh_in_progress[key] = 1;
        pthread_mutex_unlock(&local_cache_mutexes[key]);

        // Refresh distributed cache globally (one thread only)
        pthread_mutex_lock(&distributed_lock);
        char *distributed_val = distributed_cache[key];
        if (distributed_val == NULL) {
            // Distributed cache miss: fetch from upstream and update distributed cache
            pthread_mutex_unlock(&distributed_lock);
            char *upstream_val = fetch_from_upstream(key);

            pthread_mutex_lock(&distributed_lock);
            if (distributed_cache[key]) free(distributed_cache[key]);
            distributed_cache[key] = strdup(upstream_val);
            printf("Distributed cache refreshed for key %d: %s\n", key, upstream_val);
            pthread_mutex_unlock(&distributed_lock);

            free(upstream_val);
        } else {
            pthread_mutex_unlock(&distributed_lock);
        }

        // Now copy from distributed cache to local cache
        char *dist_val_copy = distributed_cache_get(key);
        local_cache_set(key, dist_val_copy);
        free(dist_val_copy);

        pthread_mutex_lock(&local_cache_mutexes[key]);
        local_refresh_in_progress[key] = 0;
        pthread_cond_broadcast(&local_cache_conds[key]);
        pthread_mutex_unlock(&local_cache_mutexes[key]);
    } else {
        // Another thread is refreshing local cache for this key; wait
        while (local_refresh_in_progress[key]) {
            pthread_cond_wait(&local_cache_conds[key], &local_cache_mutexes[key]);
        }
        pthread_mutex_unlock(&local_cache_mutexes[key]);
    }
}

// Read flow with two-tier cache check and upstream fallback
char* cache_read(int key) {
    if (local_cache_has(key)) {
        // Return from local cache
        char *val = local_cache_get(key);
        printf("Read returned from local cache for key %d: %s\n", key, val);
        return val;
    } 
    else if (distributed_cache_has(key)) {
        // Read from distributed cache and update local cache
        char *val = distributed_cache_get(key);
        local_cache_set(key, val);
        printf("Read returned from distributed cache for key %d: %s\n", key, val);
        return val;
    } 
    else {
        // Miss in both caches: fetch from upstream, update caches
        char *val = fetch_from_upstream(key);
        distributed_cache_set(key, val);
        local_cache_set(key, val);
        return val;
    }
}

// Write flow with propagation to local, distributed cache and upstream
void cache_write(int key, const char *value) {
    // Write locally
    local_cache_set(key, value);
    // Write to distributed cache
    distributed_cache_set(key, value);
    // Write to upstream
    write_to_upstream(key, value);
}

// Worker function for testing read
void* read_worker(void *arg) {
    int key = *((int*)arg);
    char *val = cache_read(key);
    if (val){
        free(val);
    }
    return NULL;
}

// Worker function for testing write
void* write_worker(void *arg) {
    int key = *((int*)arg);
    char val[64];
    snprintf(val, sizeof(val), "new_value_for_key_%d_from_thread_%lu", key, pthread_self());
    cache_write(key, val);
    return NULL;
}

int main() {
    // Init mutexes and cond vars
    for (int i=0; i<CACHE_SIZE; ++i) {
        pthread_mutex_init(&local_cache_mutexes[i], NULL);
        pthread_cond_init(&local_cache_conds[i], NULL);
        local_refresh_in_progress[i] = 0;
        local_cache[i] = NULL;
        distributed_cache[i] = NULL;
    }

    pthread_t readers[5], writers[2];
    int test_key = 7;

    // Spawn writers to test write flow one after another
    for (int i = 0; i < 2; i++) {
        pthread_create(&writers[i], NULL, write_worker, &test_key);
        sleep(1); // simulate some delay between writes
    }

    // Join writers
    for (int i = 0; i < 2; i++) {
        pthread_join(writers[i], NULL);
    }

    // Spawn readers to test read flow
    for (int i=0; i<5; i++) {
        pthread_create(&readers[i], NULL, read_worker, &test_key);
    }

    // Join readers
    for (int i=0; i<5; i++) {
        pthread_join(readers[i], NULL);
    }

    // Cleanup caches
    for (int i=0; i<CACHE_SIZE; ++i) {
        if (local_cache[i]) free(local_cache[i]);
        if (distributed_cache[i]) free(distributed_cache[i]);
    }

    return 0;
}
