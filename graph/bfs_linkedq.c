#include <stdio.h>
#include <stdlib.h>

// Node for adjacency list
typedef struct Node {
    int vertex;
    struct Node* next;
} Node;

// Graph with dynamic adjacency list array
typedef struct Graph {
    int numVertices;
    Node** adjLists;
} Graph;

// Queue structure to hold Node pointers for BFS
typedef struct QueueNode {
    Node* data;
    struct QueueNode* next;
} QueueNode;

typedef struct Queue {
    QueueNode *front, *rear;
} Queue;

// Create a new adjacency list node
Node* createNode(int vertex) {
    Node* newNode = malloc(sizeof(Node));
    newNode->vertex = vertex;
    newNode->next = NULL;
    return newNode;
}

// Create graph
Graph* createGraph(int vertices) {
    Graph* graph = malloc(sizeof(Graph));
    graph->numVertices = vertices;
    graph->adjLists = malloc(vertices * sizeof(Node*));
    for (int i = 0; i < vertices; i++)
        graph->adjLists[i] = NULL;
    return graph;
}

// Add undirected edge
void addEdge(Graph* graph, int src, int dest) {
    Node* newNode = createNode(dest);
    newNode->next = graph->adjLists[src];
    graph->adjLists[src] = newNode;

    newNode = createNode(src);
    newNode->next = graph->adjLists[dest];
    graph->adjLists[dest] = newNode;
}

// Initialize empty queue
Queue* createQueue() {
    Queue* q = malloc(sizeof(Queue));
    q->front = q->rear = NULL;
    return q;
}

// Enqueue
void enqueue(Queue* q, Node* node) {
    QueueNode* temp = malloc(sizeof(QueueNode));
    temp->data = node;
    temp->next = NULL;
    if (q->rear == NULL) {
        q->front = q->rear = temp;
        return;
    }
    q->rear->next = temp;
    q->rear = temp;
}

// Dequeue
Node* dequeue(Queue* q) {
    if (q->front == NULL)
        return NULL;
    QueueNode* temp = q->front;
    Node* node = temp->data;
    q->front = q->front->next;
    if (q->front == NULL)
        q->rear = NULL;
    free(temp);
    return node;
}

// Check if queue is empty
int isEmpty(Queue* q) {
    return q->front == NULL;
}

// BFS using Node* queue (visited array by vertex index)
void BFS(Graph* graph, int startVertex) {
    int* visited = calloc(graph->numVertices, sizeof(int));
    Queue* q = createQueue();

    visited[startVertex] = 1;
    enqueue(q, graph->adjLists[startVertex]);  // enqueue adjacency list head node

    printf("BFS traversal: %d ", startVertex);

    while (!isEmpty(q)) {
        Node* temp = dequeue(q);  // current adjacency node (not vertex index)

        while (temp) {
            int adjVertex = temp->vertex;
            if (!visited[adjVertex]) {
                printf("%d ", adjVertex);
                visited[adjVertex] = 1;
                enqueue(q, graph->adjLists[adjVertex]);
            }
            temp = temp->next;
        }
    }
    printf("\n");
    free(visited);
    free(q);
}

int main() {
    int vertices = 5;
    Graph* graph = createGraph(vertices);

    addEdge(graph, 0, 1);
    addEdge(graph, 0, 4);
    addEdge(graph, 1, 2);
    addEdge(graph, 1, 3);
    addEdge(graph, 1, 4);
    addEdge(graph, 2, 3);
    addEdge(graph, 3, 4);

    BFS(graph, 0);

    return 0;
}
