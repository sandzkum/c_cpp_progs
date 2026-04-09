#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>

#define HASHSIZE 1024

typedef struct Node {
    char* key;
    int value;
    struct Node* next;
} Node;

typedef struct Bucket {
    Node* head;
    pthread_mutex_t lock;
} Bucket;

typedef struct Hashtable {
    Bucket buckets[HASHSIZE];
} Hashtable;

// Hash function for strings
unsigned int hash(const char* key) {
    unsigned int h = 0;
    while (*key) h = h * 31 + *key++;
    return h % HASHSIZE;
}

void hashtable_init(Hashtable* ht) {
    for (int i = 0; i < HASHSIZE; i++) {
        ht->buckets[i].head = NULL;
        pthread_mutex_init(&ht->buckets[i].lock, NULL);
    }
}

void hashtable_insert(Hashtable* ht, const char* key, int value) {
    unsigned int idx = hash(key);
    Bucket* bucket = &ht->buckets[idx];

    pthread_mutex_lock(&bucket->lock);
    Node* node = bucket->head;
    while (node) {
        if (strcmp(node->key, key) == 0) {
            node->value = value;
            pthread_mutex_unlock(&bucket->lock);
            return;
        }
        node = node->next;
    }
    node = malloc(sizeof(Node));
    node->key = strdup(key);
    node->value = value;
    node->next = bucket->head;
    bucket->head = node;
    pthread_mutex_unlock(&bucket->lock);
}

int hashtable_find(Hashtable* ht, const char* key, int* out_value) {
    unsigned int idx = hash(key);
    Bucket* bucket = &ht->buckets[idx];

    pthread_mutex_lock(&bucket->lock);
    Node* node = bucket->head;
    while (node) {
        if (strcmp(node->key, key) == 0) {
            *out_value = node->value;
            pthread_mutex_unlock(&bucket->lock);
            return 1;
        }
        node = node->next;
    }
    pthread_mutex_unlock(&bucket->lock);
    return 0;
}

void hashtable_remove(Hashtable* ht, const char* key) {
    unsigned int idx = hash(key);
    Bucket* bucket = &ht->buckets[idx];
    pthread_mutex_lock(&bucket->lock);

    Node** nodep = &bucket->head;
    while (*nodep) {
        if (strcmp((*nodep)->key, key) == 0) {
            Node* tmp = *nodep;
            *nodep = tmp->next;
            free(tmp->key);
            free(tmp);
            break;
        }
        nodep = &(*nodep)->next;
    }
    pthread_mutex_unlock(&bucket->lock);
}
