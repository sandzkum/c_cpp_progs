//🧩 Data Structures
#define HASH_SIZE 50
#define CAPACITY 100

typedef struct Node {
    int key, value;
    struct Node *prev, *next;   // For LRU list
    struct Node *hnext;         // For hash chaining
} Node;

Node* hashTable[HASH_SIZE];     // Array of linked lists
Node *head = NULL, *tail = NULL;
int size = 0;


//🔧 Hash Function
int hash(int key) {
    return key % HASH_SIZE;
}


//🔄 LRU List Helpers
void removeNode(Node* node) {
    if (node->prev) node->prev->next = node->next;
    else head = node->next;
    if (node->next) node->next->prev = node->prev;
    else tail = node->prev;
}

void insertAtHead(Node* node) {
    node->next = head;
    node->prev = NULL;
    if (head) head->prev = node;
    head = node;
    if (!tail) tail = node;
}


//🔍 Hash Table Helpers
Node* findNode(int key) {
    int idx = hash(key);
    Node* curr = hashTable[idx];
    while (curr) {
        if (curr->key == key) return curr;
        curr = curr->hnext;
    }
    return NULL;
}

void insertToHash(Node* node) {
    int idx = hash(node->key);
    node->hnext = hashTable[idx];
    hashTable[idx] = node;
}

void deleteFromHash(int key) {
    int idx = hash(key);
    Node* curr = hashTable[idx], *prev = NULL;
    while (curr) {
        if (curr->key == key) {
            if (prev) prev->hnext = curr->hnext;
            else hashTable[idx] = curr->hnext;
            return;
        }
        prev = curr;
        curr = curr->hnext;
    }
}

//🧠 Core Operations
//get(key)
int get(int key) {
    Node* node = findNode(key);
    if (!node) return -1;
    removeNode(node);
    insertAtHead(node);
    return node->value;
}

//put(key, value)
void put(int key, int value) {
    Node* node = findNode(key);
    if (node) {
        node->value = value;
        removeNode(node);
        insertAtHead(node);
    } else {
        if (size == CAPACITY) {
            deleteFromHash(tail->key);
            removeNode(tail);
            free(tail);
            size--;
        }
        Node* newNode = (Node*)malloc(sizeof(Node));
        newNode->key = key;
        newNode->value = value;
        newNode->prev = newNode->next = newNode->hnext = NULL;
        insertAtHead(newNode);
        insertToHash(newNode);
        size++;
    }
}
