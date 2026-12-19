// File: src/MinHeap.cpp
// Purpose: Implementation of growable array-based binary MinHeap
// Owner: Maiz Abbas

#include "MinHeap.h"
#include "Common.h"

// Constructs empty heap. Time: O(c), Space: O(c)
MinHeap::MinHeap(const SimProcess* processes, HeapKeyMode mode, int initialCapacity)
    : heap(nullptr), capacity((initialCapacity < 4) ? 4 : initialCapacity),
      count(0), procs(processes), keyMode(mode) {
    heap = new int[capacity];
}

// Frees heap array. Time: O(1), Space: O(1)
MinHeap::~MinHeap() {
    delete[] heap;
    heap = nullptr;
}

// Reads key selected by keyMode. Time: O(1), Space: O(1)
int MinHeap::getKey(int procIdx) const {
    if (keyMode == KEY_REMAINING) {
        return procs[procIdx].remaining;
    }
    if (keyMode == KEY_EFFECTIVE_PRIORITY) {
        return procs[procIdx].effectivePriority;
    }
    return procs[procIdx].burst;
}

// Single comparison function used by siftUp and siftDown.
// Tie-breaker: lower PID wins. Time: O(1), Space: O(1)
bool MinHeap::lessThan(int procIdxA, int procIdxB) const {
    int keyA = getKey(procIdxA);
    int keyB = getKey(procIdxB);
    if (keyA != keyB) {
        return keyA < keyB;
    }
    return procs[procIdxA].pid < procs[procIdxB].pid;
}

// Grows heap array capacity. Time: O(n), Space: O(newCapacity)
void MinHeap::resize(int newCapacity) {
    int* nextHeap = new int[newCapacity];
    for (int i = 0; i < count; i++) {
        nextHeap[i] = heap[i];
    }
    delete[] heap;
    heap = nextHeap;
    capacity = newCapacity;
}

// Restores heap order moving upward. Time: O(log n), Space: O(1)
void MinHeap::siftUp(int pos) {
    while (pos > 0) {
        int p = parent(pos);
        if (lessThan(heap[pos], heap[p])) {
            swapInt(heap[pos], heap[p]);
            pos = p;
        } else {
            break;
        }
    }
}

// Restores heap order moving downward. Time: O(log n), Space: O(1)
void MinHeap::siftDown(int pos) {
    while (true) {
        int l = left(pos);
        int r = right(pos);
        int best = pos;

        if (l < count && lessThan(heap[l], heap[best])) {
            best = l;
        }
        if (r < count && lessThan(heap[r], heap[best])) {
            best = r;
        }
        if (best != pos) {
            swapInt(heap[pos], heap[best]);
            pos = best;
        } else {
            break;
        }
    }
}

// Binds a new SimProcess array and key mode. Time: O(1), Space: O(1)
void MinHeap::setContext(const SimProcess* processes, HeapKeyMode mode) {
    procs = processes;
    keyMode = mode;
    count = 0;
}

// Inserts index at end and sifts up. Time: O(log n) amortized, Space: O(1)
void MinHeap::insert(int procIndex) {
    if (procs == nullptr) {
        return;
    }
    if (count == capacity) {
        resize(capacity * 2);
    }
    heap[count] = procIndex;
    siftUp(count);
    count++;
}

// Removes and returns root (minimum) index, or -1 if empty. Time: O(log n), Space: O(1)
int MinHeap::extractMin() {
    if (count == 0) {
        return -1;
    }
    int minIdx = heap[0];
    count--;
    if (count > 0) {
        heap[0] = heap[count];
        siftDown(0);
    }
    return minIdx;
}

// Returns root index without removal, or -1 if empty. Time: O(1), Space: O(1)
int MinHeap::peek() const {
    if (count == 0) {
        return -1;
    }
    return heap[0];
}

// Copies indices and applies bottom-up heapify. Time: O(n), Space: O(1) extra (resizes if needed)
void MinHeap::buildHeap(const int* indices, int n) {
    if (procs == nullptr || indices == nullptr || n <= 0) {
        count = 0;
        return;
    }
    if (n > capacity) {
        int newCap = capacity;
        while (newCap < n) {
            newCap *= 2;
        }
        delete[] heap;
        heap = new int[newCap];
        capacity = newCap;
    }
    for (int i = 0; i < n; i++) {
        heap[i] = indices[i];
    }
    count = n;
    rebuild();
}

// Bottom-up Floyd heapify over existing elements (used when keys change via aging).
// Time: O(n), Space: O(1)
void MinHeap::rebuild() {
    for (int i = (count / 2) - 1; i >= 0; i--) {
        siftDown(i);
    }
}

// Returns true when heap holds zero elements. Time: O(1), Space: O(1)
bool MinHeap::isEmpty() const {
    return count == 0;
}

// Returns element count. Time: O(1), Space: O(1)
int MinHeap::size() const {
    return count;
}

// Returns current array capacity. Time: O(1), Space: O(1)
int MinHeap::getCapacity() const {
    return capacity;
}

// Clears logical size without deallocating buffer. Time: O(1), Space: O(1)
void MinHeap::clear() {
    count = 0;
}

// Read-only accessor for verifying heap property in tests. Time: O(1), Space: O(1)
int MinHeap::getAt(int pos) const {
    if (pos < 0 || pos >= count) {
        return -1;
    }
    return heap[pos];
}
