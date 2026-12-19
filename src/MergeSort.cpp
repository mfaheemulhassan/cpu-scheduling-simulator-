// File: src/MergeSort.cpp
// Purpose: Implementation of custom MergeSort on int index arrays
// Owner: Muhammad Faheem ul Hassan

#include "MergeSort.h"

// Comparator: earlier arrival first; ties broken by lower PID. Time: O(1), Space: O(1)
bool MergeSort::comesBefore(const SimProcess& a, const SimProcess& b) {
    if (a.arrival != b.arrival) {
        return a.arrival < b.arrival;
    }
    return a.pid < b.pid;
}

// Merges sorted subarrays indices[left..mid] and indices[mid+1..right].
// Time: O(n), Space: O(1) extra (writes into pre-allocated temp)
void MergeSort::merge(const SimProcess* procs, int* indices, int* temp,
                      int left, int mid, int right) {
    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        if (comesBefore(procs[indices[i]], procs[indices[j]])) {
            temp[k++] = indices[i++];
        } else {
            temp[k++] = indices[j++];
        }
    }
    while (i <= mid) {
        temp[k++] = indices[i++];
    }
    while (j <= right) {
        temp[k++] = indices[j++];
    }
    for (int idx = left; idx <= right; idx++) {
        indices[idx] = temp[idx];
    }
}

// Recursive merge sort over [left..right]. Time: O(n log n), Space: O(log n) stack
void MergeSort::mergeSortRec(const SimProcess* procs, int* indices, int* temp,
                             int left, int right) {
    if (left >= right) {
        return;
    }
    int mid = left + (right - left) / 2;
    mergeSortRec(procs, indices, temp, left, mid);
    mergeSortRec(procs, indices, temp, mid + 1, right);
    merge(procs, indices, temp, left, mid, right);
}

// Entry point allocating temp buffer once. Time: O(n log n), Space: O(n)
void MergeSort::sortByArrival(const SimProcess* procs, int* indices, int count) {
    if (procs == nullptr || indices == nullptr || count <= 1) {
        return;
    }
    int* temp = new int[count];
    mergeSortRec(procs, indices, temp, 0, count - 1);
    delete[] temp;
}
