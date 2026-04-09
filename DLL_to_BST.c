#include <stdio.h>
#include <stdlib.h>

// Doubly Linked List Node
typedef struct Node {
    int data;
    struct Node* prev;
    struct Node* next;
} Node;

// BST Node (same structure used)
typedef struct Node BSTNode;

// Helper to create a new DLL node
Node* newNode(int data) {
    Node* node = (Node*)malloc(sizeof(Node));
    node->data = data;
    node->prev = node->next = NULL;
    return node;
}

// Count number of nodes in DLL
int countNodes(Node* head) {
    int count = 0;
    Node* temp = head;
    while (temp) {
        count++;
        temp = temp->next;
    }
    return count;
}

// Recursive function to convert sorted DLL to balanced BST
BSTNode* sortedDLLToBSTRec(Node** headRef, int n) {
    if (n <= 0)
        return NULL;

    // Recursively construct the left subtree
    BSTNode* left = sortedDLLToBSTRec(headRef, n/2);

    // headRef points to the middle node, make it root
    BSTNode* root = *headRef;

    // Set left child
    root->prev = left;

    // Move headRef to the next DLL node
    *headRef = (*headRef)->next;

    // Recursively construct the right subtree with remaining nodes
    root->next = sortedDLLToBSTRec(headRef, n - n/2 - 1);

    return root;
}

// Wrapper function
BSTNode* sortedDLLToBST(Node* head) {
    int n = countNodes(head);
    return sortedDLLToBSTRec(&head, n);
}

// Preorder traversal of BST
void preOrder(BSTNode* root) {
    if (root) {
        printf("%d ", root->data);
        preOrder(root->prev);
        preOrder(root->next);
    }
}

int main() {
    // Create a sorted DLL: 1 <-> 2 <-> 3 <-> 4 <-> 5 <-> 6 <-> 7
    Node* head = newNode(1);
    head->next = newNode(2); head->next->prev = head;
    head->next->next = newNode(3); head->next->next->prev = head->next;
    head->next->next->next = newNode(4); head->next->next->next->prev = head->next->next;
    head->next->next->next->next = newNode(5); head->next->next->next->next->prev = head->next->next->next;
    head->next->next->next->next->next = newNode(6); head->next->next->next->next->next->prev = head->next->next->next->next;
    head->next->next->next->next->next->next = newNode(7); head->next->next->next->next->next->next->prev = head->next->next->next->next->next;

    BSTNode* root = sortedDLLToBST(head);

    printf("Preorder Traversal of constructed BST:\n");
    preOrder(root);
    printf("\n");

    return 0;
}
