// Min-heap data structure used for priority-based operations.
// File: include/MinHeap.h
// Purpose: Growable binary min-heap storing int indices into a SimProcess array
// Owner: Maiz Abbas

#ifndef MIN_HEAP_H
#define MIN_HEAP_H

#include "SimProcess.h"

enum HeapKeyMode {
    KEY_BURST = 0,
    KEY_REMAINING = 1,
    KEY_EFFECTIVE_PRIORITY = 2
};

class MinHeap {
private:
    int* heap;
    int capacity;
    int count;
    const SimProcess* procs;
    HeapKeyMode keyMode;

    // Parent/child index helpers for 0-based binary heap. Time: O(1), Space: O(1)
    int parent(int i) const { return (i - 1) / 2; }
    int left(int i) const { return 2 * i + 1; }
    int right(int i) const { return 2 * i + 2; }

    // Single comparison point for the whole heap.
    // Change '<' to '>' here to convert this MinHeap into a MaxHeap in one line.
    // Time: O(1), Space: O(1)
    bool lessThan(int procIdxA, int procIdxB) const;

    // Extracts the active key value for a process based on keyMode. Time: O(1), Space: O(1)
    int getKey(int procIdx) const;

    // Moves node at pos upward until heap property holds. Time: O(log n), Space: O(1)
    void siftUp(int pos);

    // Moves node at pos downward until heap property holds. Time: O(log n), Space: O(1)
    void siftDown(int pos);

    // Doubles underlying array capacity. Time: O(n), Space: O(newCapacity)
    void resize(int newCapacity);

public:
    // Constructs an empty heap bound to a SimProcess array and key mode. Time: O(c), Space: O(c)
    explicit MinHeap(const SimProcess* processes = nullptr,
                     HeapKeyMode mode = KEY_BURST,
                     int initialCapacity = 16);
    // Frees heap storage array. Time: O(1), Space: O(1)
    ~MinHeap();

    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;

    // Updates process array pointer and key mode, clearing current heap contents. Time: O(1), Space: O(1)
    void setContext(const SimProcess* processes, HeapKeyMode mode);
    // Inserts a process index into the heap. Time: O(log n) amortized, Space: O(1)
    void insert(int procIndex);
    // Removes and returns the minimum process index, or -1 if empty. Time: O(log n), Space: O(1)
    int extractMin();
    // Returns the minimum process index without removing it, or -1 if empty. Time: O(1), Space: O(1)
    int peek() const;
    // Builds heap bottom-up from an array of process indices. Time: O(n), Space: O(1) extra
    void buildHeap(const int* indices, int n);
    // Re-heapifies existing elements bottom-up after keys change (e.g., aging). Time: O(n), Space: O(1)
    void rebuild();
    // Returns true if heap is empty. Time: O(1), Space: O(1)
    bool isEmpty() const;
    // Returns number of elements in heap. Time: O(1), Space: O(1)
    int size() const;
    // Returns current array capacity. Time: O(1), Space: O(1)
    int getCapacity() const;
    // Empties the heap without freeing memory. Time: O(1), Space: O(1)
    void clear();
    // Returns the process index stored at heap array slot pos (for tests/inspection). Time: O(1), Space: O(1)
    int getAt(int pos) const;
};

#endif
