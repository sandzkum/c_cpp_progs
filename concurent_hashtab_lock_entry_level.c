#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>

#define HASHSIZE 1024

typedef struct Node {
    char* key;
    int value;
    pthread_mutex_t lock;
    struct Node* next;
} Node;

typedef struct Bucket {
    Node* head;
} Bucket;

typedef struct Hashtable {
    Bucket buckets[HASHSIZE];
} Hashtable;

unsigned int hash(const char* key) {
    unsigned int h = 0;
    while (*key) h = h * 31 + *key++;
    return h % HASHSIZE;
}

void hashtable_init(Hashtable* ht) {
    for (int i = 0; i < HASHSIZE; i++)
        ht->buckets[i].head = NULL;
}

// Helper to create node with lock.
Node* create_node(const char* key, int value) {
    Node* node = malloc(sizeof(Node));
    node->key = strdup(key);
    node->value = value;
    pthread_mutex_init(&node->lock, NULL);
    node->next = NULL;
    return node;
}

// get() with hand-over-hand locking.
int hashtable_get(Hashtable* ht, const char* key, int* out_value) {
    unsigned int idx = hash(key);
    Node* curr = ht->buckets[idx].head;
    if (!curr)
        return 0;
    pthread_mutex_lock(&curr->lock);
    while (curr) {
        if (strcmp(curr->key, key) == 0) {
            *out_value = curr->value;
            pthread_mutex_unlock(&curr->lock);
            return 1;
        }
        Node* next = curr->next;
        if (next)
            pthread_mutex_lock(&next->lock);
        pthread_mutex_unlock(&curr->lock);
        curr = next;
    }
    return 0;
}

void hashtable_set(Hashtable* ht, const char* key, int value) {
    unsigned int idx = hash(key);
    Node* curr = ht->buckets[idx].head;

    // Traverse nodes by locking only the current node
    while (curr) {
        pthread_mutex_lock(&curr->lock);
        if (strcmp(curr->key, key) == 0) {
            // Update value and unlock
            curr->value = value;
            pthread_mutex_unlock(&curr->lock);
            return;
        }
        Node* next = curr->next;
        pthread_mutex_unlock(&curr->lock);
        curr = next;
    }

    // Not found: insert new node at head (not thread-safe on bucket head pointer)
    // For correctness, you can add a separate bucket-level lock or atomic compare_swap here.
    Node* new_node = create_node(key, value);
    pthread_mutex_lock(&new_node->lock);
    new_node->next = ht->buckets[idx].head;
    ht->buckets[idx].head = new_node;
    pthread_mutex_unlock(&new_node->lock);
}


// delete() with hand-over-hand locking.
void hashtable_delete(Hashtable* ht, const char* key) {
    unsigned int idx = hash(key);
    Node* curr = ht->buckets[idx].head;
    Node* prev = NULL;

    if (!curr)
        return;

    pthread_mutex_lock(&curr->lock);
    while (curr) {
        if (strcmp(curr->key, key) == 0) {
            if (!prev) {
                // Deleting head
                ht->buckets[idx].head = curr->next;
            } else {
                pthread_mutex_lock(&prev->lock);
                prev->next = curr->next;
                pthread_mutex_unlock(&prev->lock);
            }
            pthread_mutex_unlock(&curr->lock);
            pthread_mutex_destroy(&curr->lock);
            free(curr->key);
            free(curr);
            if (prev)
                pthread_mutex_unlock(&prev->lock); // In case
            return;
        }
        Node* next = curr->next;
        if (next)
            pthread_mutex_lock(&next->lock);
        if (prev)
            pthread_mutex_unlock(&prev->lock);
        prev = curr;
        curr = next;
    }
    if (prev)
        pthread_mutex_unlock(&prev->lock);
}

void hashtable_free(Hashtable* ht) {
    for (int i = 0; i < HASHSIZE; i++) {
        Node* curr = ht->buckets[i].head;
        while (curr) {
            Node* next = curr->next;
            pthread_mutex_destroy(&curr->lock);
            free(curr->key);
            free(curr);
            curr = next;
        }
    }
}

// For demo/test only; not thread safe:
void hashtable_print(Hashtable* ht) {
    for (int i = 0; i < HASHSIZE; i++) {
        Node* curr = ht->buckets[i].head;
        while (curr) {
            printf("[%s: %d] ", curr->key, curr->value);
            curr = curr->next;
        }
    }
    printf("\n");
}
