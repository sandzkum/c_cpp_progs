//https://leetcode.com/problems/diagonal-traverse/description/

#include <stdio.h>
#include <stdlib.h>

int* findDiagonalOrder(int** mat, int m, int n, int* returnSize) {
    int* result = (int*)malloc(m * n * sizeof(int));
    int index = 0;
    int row = 0, col = 0;
    int direction = 1; // 1: upward-right, -1: downward-left

    while (index < m * n) {
        result[index++] = mat[row][col];
        // Moving upward-right
        if (direction == 1) {
            if (col == n - 1) {
                row++;
                direction = -1;
            } else if (row == 0) {
                col++;
                direction = -1;
            } else {
                row--;
                col++;
            }
        }
        // Moving downward-left
        else {
            if (row == m - 1) {
                col++;
                direction = 1;
            } else if (col == 0) {
                row++;
                direction = 1;
            } else {
                row++;
                col--;
            }
        }
    }

    *returnSize = m * n;
    return result;
}

int main() {
    int m = 3, n = 3;
    int matArr[3][3] = {
        {1, 2, 3},
        {4, 5, 6},
        {7, 8, 9}
    };

    // Allocate memory for matrix pointer array
    int** mat = (int**)malloc(m * sizeof(int*));
    for (int i = 0; i < m; i++) {
        mat[i] = (int*)malloc(n * sizeof(int));
        for (int j = 0; j < n; j++) {
            mat[i][j] = matArr[i][j];
        }
    }

    int returnSize = 0;
    int* diagonal = findDiagonalOrder(mat, m, n, &returnSize);

    printf("Diagonal order traversal: ");
    for (int i = 0; i < returnSize; i++) {
        printf("%d ", diagonal[i]);
    }
    printf("\n");

    // Free allocated memory
    free(diagonal);
    for (int i = 0; i < m; i++) {
        free(mat[i]);
    }
    free(mat);

    return 0;
}
