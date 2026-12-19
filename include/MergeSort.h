// File: include/MergeSort.h
// Purpose: Custom MergeSort on int index arrays ordered by (arrival, PID)
// Owner: Muhammad Faheem ul Hassan

#ifndef MERGE_SORT_H
#define MERGE_SORT_H

#include "SimProcess.h"

class MergeSort {
private:
    // Compares two process entries by arrival ascending, then PID ascending.
    // Time: O(1), Space: O(1)
    static bool comesBefore(const SimProcess& a, const SimProcess& b);

    // Merges two sorted halves [left..mid] and [mid+1..right] using temp buffer.
    // Time: O(right - left + 1), Space: O(1) extra (uses caller's temp buffer)
    static void merge(const SimProcess* procs, int* indices, int* temp,
                      int left, int mid, int right);

    // Recursive divide-and-conquer sort on indices[left..right].
    // Time: O(n log n), Space: O(log n) recursion stack
    static void mergeSortRec(const SimProcess* procs, int* indices, int* temp,
                             int left, int right);

public:
    // Sorts indices[0..count-1] by (arrival, PID) ascending.
    // Time: O(n log n), Space: O(n)
    static void sortByArrival(const SimProcess* procs, int* indices, int count);
};

#endif
