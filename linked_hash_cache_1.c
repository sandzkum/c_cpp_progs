#include <stdio.h>
#include <stdlib.h>

#define CAPACITY 3
#define HASH_SIZE 10

typedef struct Node {
    int key, value;
    struct Node *prev, *next;
} Node;

typedef struct {
    Node *head, *tail;
    Node *hash[HASH_SIZE];
} LRUCache;

// Hash function
int hash(int key) {
    return key % HASH_SIZE;
}

// Create a new node
Node* createNode(int key, int value) {
    Node *node = (Node*)malloc(sizeof(Node));
    node->key = key;
    node->value = value;
    node->prev = node->next = NULL;
    return node;
}

// Initialize cache
LRUCache* createCache() {
    LRUCache *cache = (LRUCache*)malloc(sizeof(LRUCache));
    cache->head = cache->tail = NULL;
    for (int i = 0; i < HASH_SIZE; i++)
        cache->hash[i] = NULL;
    return cache;
}

// Move node to front
void moveToFront(LRUCache *cache, Node *node) {
    if (node == cache->head) return;

    // Remove node
    if (node->prev) node->prev->next = node->next;
    if (node->next) node->next->prev = node->prev;
    if (node == cache->tail) cache->tail = node->prev;

    // Insert at front
    node->prev = NULL;
    node->next = cache->head;
    if (cache->head) cache->head->prev = node;
    cache->head = node;
    if (!cache->tail) cache->tail = node;
}

// Remove tail node
void removeTail(LRUCache *cache) {
    if (!cache->tail) return;
    int idx = hash(cache->tail->key);
    cache->hash[idx] = NULL;

    Node *prev = cache->tail->prev;
    free(cache->tail);
    if (prev) prev->next = NULL;
    cache->tail = prev;
    if (!cache->tail) cache->head = NULL;
}

// Get value
int get(LRUCache *cache, int key) {
    int idx = hash(key);
    Node *node = cache->hash[idx];
    if (node && node->key == key) {
        moveToFront(cache, node);
        return node->value;
    }
    return -1; // Not found
}

// Put key-value
void put(LRUCache *cache, int key, int value) {
    int idx = hash(key);
    Node *node = cache->hash[idx];

    if (node && node->key == key) {
        node->value = value;
        moveToFront(cache, node);
        return;
    }

    Node *newNode = createNode(key, value);
    newNode->next = cache->head;
    if (cache->head) cache->head->prev = newNode;
    cache->head = newNode;
    if (!cache->tail) cache->tail = newNode;

    cache->hash[idx] = newNode;

    // Count current size
    int count = 0;
    Node *temp = cache->head;
    while (temp) {
        count++;
        temp = temp->next;
    }

    if (count > CAPACITY)
        removeTail(cache);
}

/////////////////////////////

int main() {
    LRUCache *cache = createCache();

    put(cache, 1, 10);
    put(cache, 2, 20);
    put(cache, 3, 30);
    printf("Get 2: %d\n", get(cache, 2)); // Should print 20
    put(cache, 4, 40); // Evicts key 1
    printf("Get 1: %d\n", get(cache, 1)); // Should print -1

    return 0;
}
