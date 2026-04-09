#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

// Kadane's algorithm to get max subarray sum
int kadane(int* arr, int n) {
    int maxSoFar = arr[0];
    int maxEndingHere = arr[0];
    for (int i = 1; i < n; i++) {
        maxEndingHere = (arr[i] > maxEndingHere + arr[i]) ? arr[i] : maxEndingHere + arr[i];
        maxSoFar = (maxSoFar > maxEndingHere) ? maxSoFar : maxEndingHere;
    }
    return maxSoFar;
}

// Function to remove all occurrences of x from the array
// Returns length of filtered array
int removeElement(int* nums, int n, int x, int* filtered) {
    int j = 0;
    for (int i = 0; i < n; i++) {
        if (nums[i] != x) {
            filtered[j++] = nums[i];
        }
    }
    return j;
}

// Function to find max subarray sum after removing all occurrences of one element
int maxSubarraySumAfterRemovingOneElement(int* nums, int n) {
    int maxSum = kadane(nums, n);

    // Using a simple array to track unique elements might be large,
    // so use hashing approach or the nature of input to optimize if needed.
    // Here, we'll scan and store unique elements in an array for simplicity.
    int* unique = (int*)malloc(n * sizeof(int));
    int uniqueCount = 0;

    for (int i = 0; i < n; i++) {
        int found = 0;
        for (int j = 0; j < uniqueCount; j++) {
            if (unique[j] == nums[i]) {
                found = 1;
                break;
            }
        }
        if (!found) {
            unique[uniqueCount++] = nums[i];
        }
    }

    int* filtered = (int*)malloc(n * sizeof(int));

    for (int i = 0; i < uniqueCount; i++) {
        int lenFiltered = removeElement(nums, n, unique[i], filtered);
        if (lenFiltered == 0) continue;
        int currentMax = kadane(filtered, lenFiltered);
        if (currentMax > maxSum) maxSum = currentMax;
    }

    free(unique);
    free(filtered);

    return maxSum;
}

int main() {
    int nums1[] = {-3, 2, -2, -1, 3, -2, 3};
    int n1 = sizeof(nums1) / sizeof(nums1[0]);
    printf("%d\n", maxSubarraySumAfterRemovingOneElement(nums1, n1));  // Output: 7

    int nums2[] = {1, 2, 3, 4};
    int n2 = sizeof(nums2) / sizeof(nums2[0]);
    printf("%d\n", maxSubarraySumAfterRemovingOneElement(nums2, n2));  // Output: 10

    return 0;
}
