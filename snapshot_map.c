#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TABLE_SIZE 100
#define MAX_SNAPSHOTS 10

// Node for linked list in each bucket
typedef struct Node {
    int key;
    int value;
    struct Node* next;
} Node;

// Map with an array of buckets
typedef struct Map {
    Node* buckets[TABLE_SIZE];
} Map;

Map snapshots[MAX_SNAPSHOTS];
int snapshot_count = 0;

unsigned int hash(int key) {
    return key % TABLE_SIZE;
}

Node* create_node(int key, int value) {
    Node* new_node = (Node*)malloc(sizeof(Node));
    new_node->key = key;
    new_node->value = value;
    new_node->next = NULL;
    return new_node;
}

void init_map(Map* map) {
    for (int i = 0; i < TABLE_SIZE; i++) {
        map->buckets[i] = NULL;
    }
}

void put(Map* map, int key, int value) {
    unsigned int index = hash(key);
    Node* head = map->buckets[index];
    Node* current = head;
    while (current) {
        if (current->key == key) {
            current->value = value; // update existing
            return;
        }
        current = current->next;
    }
    // insert new node at beginning
    Node* new_node = create_node(key, value);
    new_node->next = head;
    map->buckets[index] = new_node;
}

// Returns 1 if found and sets *value, else 0
int get(Map* map, int key, int* value) {
    unsigned int index = hash(key);
    Node* current = map->buckets[index];
    while (current) {
        if (current->key == key) {
            *value = current->value;
            return 1;
        }
        current = current->next;
    }
    return 0;
}

// Deep copy a map (used for snapshot)
void copy_map(Map* dest, Map* src) {
    init_map(dest);
    for (int i = 0; i < TABLE_SIZE; i++) {
        Node* current = src->buckets[i];
        Node** tail = &(dest->buckets[i]);
        while (current) {
            Node* new_node = create_node(current->key, current->value);
            *tail = new_node;
            tail = &(new_node->next);
            current = current->next;
        }
    }
}

int take_snapshot(Map* current_map) {
    if (snapshot_count >= MAX_SNAPSHOTS) {
        printf("Maximum number of snapshots reached.\n");
        return -1;
    }
    copy_map(&snapshots[snapshot_count], current_map);
    return snapshot_count++;
}

int get_from_snapshot(int snap_id, int key, int* value) {
    if (snap_id < 0 || snap_id >= snapshot_count) {
        printf("Invalid snapshot id %d\n", snap_id);
        return 0;
    }
    return get(&snapshots[snap_id], key, value);
}

void free_map(Map* map) {
    for (int i = 0; i < TABLE_SIZE; i++) {
        Node* current = map->buckets[i];
        while (current) {
            Node* temp = current;
            current = current->next;
            free(temp);
        }
        map->buckets[i] = NULL;
    }
}

// Example usage
int main() {
    Map map;
    init_map(&map);

    put(&map, 1, 100);
    put(&map, 2, 200);
    put(&map, 3, 300);

    int val;
    if (get(&map, 2, &val)) {
        printf("Key 2 has value %d\n", val);
    } else {
        printf("Key 2 not found\n");
    }

    int snap_id = take_snapshot(&map);
    printf("Snapshot taken with id: %d\n", snap_id);

    put(&map, 2, 250);
    if (get(&map, 2, &val)) {
        printf("After update, key 2 has value %d\n", val);
    }

    if (get_from_snapshot(snap_id, 2, &val)) {
        printf("From snapshot %d, key 2 has value %d\n", snap_id, val);
    } else {
        printf("Key 2 not found in snapshot %d\n", snap_id);
    }

    free_map(&map);
    for(int i = 0; i < snapshot_count; i++) {
        free_map(&snapshots[i]);
    }

    return 0;
}

