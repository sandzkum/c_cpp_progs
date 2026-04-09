#include <stdio.h>
#include <stdlib.h>

// Compare function for qsort
int cmpfunc(const void *a, const void *b) {
    return (*(int*)a - *(int*)b);
}

// Function to find if any three numbers in array sum to s
int threeSum(int a[], int n, int s) {
    qsort(a, n, sizeof(int), cmpfunc);

    for (int i = 0; i < n - 2; i++) {
        int j = i + 1;
        int k = n - 1;

        while (j < k) {
            int sum = a[i] + a[j] + a[k];
            if (sum == s) {
                return 1;  // Found the triplet
            } else if (sum < s) {
                j++;
            } else {
                k--;
            }
        }
    }

    return 0;  // No triplet found
}

int main() {
    int arr[] = {12, 3, 4, 1, 6, 9};
    int target = 24;
    int n = sizeof(arr) / sizeof(arr[0]);

    if (threeSum(arr, n, target)) {
        printf("Triplet found that sums to %d\n", target);
    } else {
        printf("No triplet found that sums to %d\n", target);
    }
    return 0;
}

int findDuplicate(int a[], int n)
{
    for (size_t i = 0; i < n; i++)
    {
        if(a[abs(a[i])] < 0)
            return abs(a[i]);
        else 
            a[abs(a[i])]*=-1;
    }

    return -1;
    
}

int isBST(struct BinaryNode *root)
{
    return auxBST(root, INT_MIN, INT_MAX);
}

int auxBST(struct BinaryNode *root, int min, int max)
{
    if(!root) return 1;

    return root->element > min &&
    root->element < max &&
    auxBST(root->left, min, root->element) &&
    auxBST(root->right, root->element, max);
}

////////////////////////
struct BSTNode * generateHBTree(int h)
{
    return auxGenerateHBTree(1, (1<<h)-1);
}

struct BSTNode * auxGenerateHBTree(int l, int r)
{
    int m;
    struct BSTNode *temp;
    if(l>r) return NULL;
    m = l + (r-l)/2;
    temp = malloc(sizeof(struct BSTNode));
    temp->elem = m;
    temp->left = auxGenerateHBTree(l, m-1);
    temp->right = auxGenerateHBTree(m+1, r);
    return temp;
} 

///////////////////////

void DFSUtil(Graph* graph, int vertex, int* visited)
{
    visited[vertex] = 1;

    Node * temp = graph->adjLists[vertex];
     while(temp)
     {
        int adVertex = temp->vertex;
        if(!visited[adVertex])
            DFSUtil(graph, adVertex, visited);
        temp = temp->next;
     }

}   


void DFS(Graph* graph, int startVertex)
{
    int* visited = calloc(graph->numVertices, sizeof(int)); 

    DFSUtil(graph, startVertex, visited);
    free(visited);
    return;
}

///////////////////////////////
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
