#include <stdio.h>

int rotatedArraySearch(int a[], int l, int r, int x) {
    while (l <= r) {
        int mid = l + (r - l) / 2;

        // Check if mid element is the target
        if (a[mid] == x)
            return mid;

        // Determine which side is sorted
        if (a[l] <= a[mid]) {
            // Left half is sorted
            if (x >= a[l] && x < a[mid])
                r = mid - 1;
            else
                l = mid + 1;
        } else {
            // Right half is sorted
            if (x > a[mid] && x <= a[r])
                l = mid + 1;
            else
                r = mid - 1;
        }
    }
    // Element not found
    return -1;
}

int main() {
    int a[] = { 15, 18, 2, 3, 6, 12 };
    int n = sizeof(a) / sizeof(a[0]);
    int x = 3;
    int result = rotatedArraySearch(a, 0, n - 1, x);
    if (result != -1)
        printf("Element %d found at index %d\n", x, result);
    else
        printf("Element %d not found in the array\n", x);
    return 0;
}
