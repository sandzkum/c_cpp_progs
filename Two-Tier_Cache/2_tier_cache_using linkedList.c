
//https://copilot.microsoft.com/chats/o3wDSHhBq8Ks4A4zXRMW9

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define CACHE_SIZE 10
#define KEY_MAX_LEN 32
#define VALUE_MAX_LEN 64
#define TTL_SECONDS 5  // Time-to-live for cache entries

typedef struct {
    char key[KEY_MAX_LEN];
    char value[VALUE_MAX_LEN];
    time_t timestamp;
    int valid;
    int refreshing;
    pthread_mutex_t lock;
    pthread_cond_t cond;
} CacheEntry;

// Simulated local cache (per instance)
CacheEntry local_cache[CACHE_SIZE];

// Simulated distributed cache (shared across instances)
CacheEntry distributed_cache[CACHE_SIZE];
pthread_mutex_t distributed_lock = PTHREAD_MUTEX_INITIALIZER;

// Utility: Find index by key
int find_index(CacheEntry *cache, const char *key) {
    for (int i = 0; i < CACHE_SIZE; i++) {
        if (cache[i].valid && strcmp(cache[i].key, key) == 0)
            return i;
    }
    return -1;
}

// Check if cache entry is expired
int is_expired(CacheEntry *entry) {
    return (time(NULL) - entry->timestamp) > TTL_SECONDS;
}

// Simulated data fetch from source
void fetch_from_source(const char *key, char *value_out) {
    snprintf(value_out, VALUE_MAX_LEN, "Value_for_%s", key);
    sleep(1); // Simulate delay
}

// Refresh distributed cache (only one thread globally)
void refresh_distributed_cache(const char *key, char *value_out) {
    pthread_mutex_lock(&distributed_lock);
    int idx = find_index(distributed_cache, key);
    if (idx == -1 || is_expired(&distributed_cache[idx])) {
        // Insert or update entry
        if (idx == -1) {
            for (int i = 0; i < CACHE_SIZE; i++) {
                if (!distributed_cache[i].valid) {
                    idx = i;
                    strcpy(distributed_cache[i].key, key);
                    distributed_cache[i].valid = 1;
                    break;
                }
            }
        }
        fetch_from_source(key, distributed_cache[idx].value);
        distributed_cache[idx].timestamp = time(NULL);
    }
    strcpy(value_out, distributed_cache[idx].value);
    pthread_mutex_unlock(&distributed_lock);
}

// Refresh local cache (only one thread per instance)
void refresh_local_cache(const char *key) {
    int idx = find_index(local_cache, key);
    if (idx == -1) {
        // Find empty slot
        for (int i = 0; i < CACHE_SIZE; i++) {
            if (!local_cache[i].valid) {
                idx = i;
                strcpy(local_cache[i].key, key);
                local_cache[i].valid = 1;
                pthread_mutex_init(&local_cache[i].lock, NULL);
                pthread_cond_init(&local_cache[i].cond, NULL);
                break;
            }
        }
    }

    CacheEntry *entry = &local_cache[idx];
    pthread_mutex_lock(&entry->lock);

    if (entry->valid && !is_expired(entry)) {
        // Use local cache
        pthread_mutex_unlock(&entry->lock);
        return;
    }

    if (entry->refreshing) {
        // Wait for refresh to complete
        pthread_cond_wait(&entry->cond, &entry->lock);
    } else {
        entry->refreshing = 1;
        char value[VALUE_MAX_LEN];
        refresh_distributed_cache(key, value);
        strcpy(entry->value, value);
        entry->timestamp = time(NULL);
        entry->refreshing = 0;
        pthread_cond_broadcast(&entry->cond);
    }

    pthread_mutex_unlock(&entry->lock);
}

// Thread function
void* thread_func(void *arg) {
    const char *key = (const char *)arg;
    refresh_local_cache(key);
    int idx = find_index(local_cache, key);
    if (idx != -1) {
        printf("Thread %lu got value for key '%s': %s\n",
               pthread_self(), key, local_cache[idx].value);
    }
    return NULL;
}

// Main
int main() {
    const char *keys[] = {"alpha", "beta", "gamma"};
    pthread_t threads[6];

    for (int i = 0; i < 6; i++) {
        pthread_create(&threads[i], NULL, thread_func, (void *)keys[i % 3]);
    }

    for (int i = 0; i < 6; i++) {
        pthread_join(threads[i], NULL);
    }

    return 0;
}
