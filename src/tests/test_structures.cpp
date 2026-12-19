// File: src/tests/test_structures.cpp
// Purpose: Unit tests + leak counter for Queue, CircularQueue, MinHeap, MergeSort, and Phase 1 integration
// Owner: Maiz Abbas

#include <iostream>
#include <cstdlib>
#include <ctime>
#include <string>

#include "Common.h"
#include "Process.h"
#include "ProcessTable.h"
#include "HashTable.h"
#include "Queue.h"
#include "CircularQueue.h"
#include "MinHeap.h"
#include "MergeSort.h"
#include "SimSnapshot.h"

// ---- Lightweight leak counter (tests only, no <new> header needed) ----
static long long g_allocCount = 0;
static long long g_freeCount = 0;

void* operator new(size_t size) {
    g_allocCount++;
    void* ptr = std::malloc(size == 0 ? 1 : size);
    if (ptr == nullptr) {
        std::abort();
    }
    return ptr;
}

void* operator new[](size_t size) {
    g_allocCount++;
    void* ptr = std::malloc(size == 0 ? 1 : size);
    if (ptr == nullptr) {
        std::abort();
    }
    return ptr;
}

void operator delete(void* ptr) noexcept {
    if (ptr != nullptr) {
        g_freeCount++;
        std::free(ptr);
    }
}

void operator delete[](void* ptr) noexcept {
    if (ptr != nullptr) {
        g_freeCount++;
        std::free(ptr);
    }
}

void operator delete(void* ptr, size_t) noexcept {
    if (ptr != nullptr) {
        g_freeCount++;
        std::free(ptr);
    }
}

void operator delete[](void* ptr, size_t) noexcept {
    if (ptr != nullptr) {
        g_freeCount++;
        std::free(ptr);
    }
}

// ---- Minimal assertion tracker (no <cassert>) ----
static int g_passed = 0;
static int g_failed = 0;

static void check(bool condition, const std::string& label) {
    if (condition) {
        g_passed++;
    } else {
        g_failed++;
        std::cout << "[FAIL] " << label << "\n";
    }
}

// Helper: verifies min-heap invariant across all internal nodes. Time: O(n), Space: O(1)
static bool verifyHeapProperty(const MinHeap& heap, const SimProcess* procs, HeapKeyMode mode) {
    int n = heap.size();
    for (int i = 0; i < n; i++) {
        int leftIdx = 2 * i + 1;
        int rightIdx = 2 * i + 2;
        int pIdx = heap.getAt(i);
        int pKey = (mode == KEY_REMAINING) ? procs[pIdx].remaining
                 : (mode == KEY_EFFECTIVE_PRIORITY) ? procs[pIdx].effectivePriority
                 : procs[pIdx].burst;

        if (leftIdx < n) {
            int cIdx = heap.getAt(leftIdx);
            int cKey = (mode == KEY_REMAINING) ? procs[cIdx].remaining
                     : (mode == KEY_EFFECTIVE_PRIORITY) ? procs[cIdx].effectivePriority
                     : procs[cIdx].burst;
            bool ok = (pKey < cKey) || (pKey == cKey && procs[pIdx].pid <= procs[cIdx].pid);
            if (!ok) return false;
        }
        if (rightIdx < n) {
            int cIdx = heap.getAt(rightIdx);
            int cKey = (mode == KEY_REMAINING) ? procs[cIdx].remaining
                     : (mode == KEY_EFFECTIVE_PRIORITY) ? procs[cIdx].effectivePriority
                     : procs[cIdx].burst;
            bool ok = (pKey < cKey) || (pKey == cKey && procs[pIdx].pid <= procs[cIdx].pid);
            if (!ok) return false;
        }
    }
    return true;
}

static void testQueue() {
    std::cout << "\n=== Testing Queue (linked list) ===\n";
    Queue q;
    check(q.isEmpty(), "Queue starts empty");
    check(q.size() == 0, "Queue initial size 0");
    check(q.dequeue() == -1, "Queue dequeue empty returns -1");
    check(q.peek() == -1, "Queue peek empty returns -1");

    q.enqueue(42);
    check(!q.isEmpty() && q.size() == 1, "Queue single element size");
    check(q.peek() == 42, "Queue peek single element");
    check(q.dequeue() == 42, "Queue dequeue single element");
    check(q.isEmpty(), "Queue empty after single dequeue");

    for (int i = 0; i < 50; i++) {
        q.enqueue(i * 3);
    }
    check(q.size() == 50, "Queue holds 50 items");
    bool fifoOk = true;
    for (int i = 0; i < 50; i++) {
        if (q.dequeue() != i * 3) {
            fifoOk = false;
        }
    }
    check(fifoOk && q.isEmpty(), "Queue FIFO order preserved for 50 items");

    q.enqueue(1);
    q.enqueue(2);
    q.clear();
    check(q.isEmpty() && q.size() == 0 && q.peek() == -1, "Queue clear resets state");
}

static void testCircularQueue() {
    std::cout << "\n=== Testing CircularQueue (array wrap-around + resize) ===\n";
    CircularQueue cq(4);
    check(cq.isEmpty(), "CircularQueue starts empty");
    check(cq.getCapacity() == 4, "CircularQueue initial capacity 4");
    check(cq.dequeue() == -1, "CircularQueue empty dequeue returns -1");
    check(cq.peek() == -1, "CircularQueue empty peek returns -1");

    cq.enqueue(99);
    check(cq.size() == 1 && cq.peek() == 99, "CircularQueue single enqueue/peek");
    check(cq.dequeue() == 99 && cq.isEmpty(), "CircularQueue single dequeue");

    // Force many wrap-around cycles at capacity 4 without growing
    bool cycleOk = true;
    cq.enqueue(0);
    cq.enqueue(1);
    cq.enqueue(2);
    for (int i = 0; i < 60; i++) {
        cq.enqueue(i + 3); // now size == 4 (full)
        int got = cq.dequeue(); // size == 3
        if (got != i) {
            cycleOk = false;
        }
    }
    check(cycleOk && cq.getCapacity() == 4, "CircularQueue 60 wrap-around cycles with no resize");

    // Now trigger resize WHILE wrapped! (front != 0, count == 4)
    cq.enqueue(63); // full while wrapped
    check(cq.isFull(), "CircularQueue reports full while wrapped");
    cq.enqueue(64); // triggers resize 4 -> 8 while wrapped
    check(cq.getCapacity() == 8 && cq.size() == 5, "CircularQueue resized 4->8 while wrapped");

    // Add more to trigger another resize 8 -> 16
    for (int i = 65; i < 75; i++) {
        cq.enqueue(i);
    }
    check(cq.getCapacity() == 16 && cq.size() == 15, "CircularQueue resized 8->16");

    bool orderOk = true;
    for (int expected = 60; expected < 75; expected++) {
        if (cq.dequeue() != expected) {
            orderOk = false;
        }
    }
    check(orderOk && cq.isEmpty(), "CircularQueue logical FIFO order preserved across wrapped resize");

    cq.enqueue(5);
    cq.clear();
    check(cq.isEmpty() && cq.size() == 0, "CircularQueue clear resets state");
}

static void testMinHeap() {
    std::cout << "\n=== Testing MinHeap (modes, tie-break, buildHeap, 1500 random ops) ===\n";

    // Edge cases: empty & single
    SimProcess tiny[3];
    tiny[0] = {30, 0, 5, 2, 2, 5, -1, 0, 0, 0, 0, 0, false};
    tiny[1] = {10, 0, 5, 2, 2, 5, -1, 0, 0, 0, 0, 0, false};
    tiny[2] = {20, 0, 2, 1, 1, 1, -1, 0, 0, 0, 0, 0, false};

    MinHeap h(tiny, KEY_BURST, 4);
    check(h.isEmpty() && h.extractMin() == -1 && h.peek() == -1, "MinHeap empty ops");
    h.insert(0);
    check(h.size() == 1 && h.peek() == 0 && h.extractMin() == 0, "MinHeap single element");

    // Tie-breaking by lower PID (burst 5 for PID 30 and PID 10)
    h.insert(0); // PID 30, burst 5
    h.insert(1); // PID 10, burst 5
    h.insert(2); // PID 20, burst 2
    check(tiny[h.extractMin()].pid == 20, "MinHeap extracts smallest burst (20)");
    check(tiny[h.extractMin()].pid == 10, "MinHeap breaks burst tie by lower PID (10 before 30)");
    check(tiny[h.extractMin()].pid == 30, "MinHeap extracts remaining tied element (30)");

    // Test KEY_REMAINING and KEY_EFFECTIVE_PRIORITY
    h.setContext(tiny, KEY_REMAINING);
    h.insert(0); // rem=5
    h.insert(2); // rem=1
    check(tiny[h.extractMin()].pid == 20, "MinHeap KEY_REMAINING extracts lowest remaining");

    h.setContext(tiny, KEY_EFFECTIVE_PRIORITY);
    tiny[0].effectivePriority = 0; // PID 30 becomes highest priority via aging
    tiny[1].effectivePriority = 3; // PID 10
    tiny[2].effectivePriority = 1; // PID 20
    int allIdx[3] = {1, 2, 0};
    h.buildHeap(allIdx, 3);
    check(verifyHeapProperty(h, tiny, KEY_EFFECTIVE_PRIORITY), "MinHeap buildHeap satisfies invariant");
    check(tiny[h.extractMin()].pid == 30, "MinHeap KEY_EFFECTIVE_PRIORITY extracts PID 30 (eff 0)");
    check(tiny[h.extractMin()].pid == 20, "MinHeap KEY_EFFECTIVE_PRIORITY extracts PID 20 (eff 1)");
    check(tiny[h.extractMin()].pid == 10, "MinHeap KEY_EFFECTIVE_PRIORITY extracts PID 10 (eff 3)");

    // Stress test: 1,500 random inserts + property check + sorted extraction
    const int N = 1500;
    std::srand(12345);
    SimProcess* big = new SimProcess[N];
    for (int i = 0; i < N; i++) {
        big[i].pid = (i * 37) % 10000 + 1;
        big[i].arrival = 0;
        big[i].burst = std::rand() % 100; // heavy duplicates to exercise tie-breaking
        big[i].priority = std::rand() % 20;
        big[i].effectivePriority = big[i].priority;
        big[i].remaining = big[i].burst;
        big[i].start = -1;
        big[i].finish = 0;
        big[i].waiting = 0;
        big[i].turnaround = 0;
        big[i].response = 0;
        big[i].level = 0;
        big[i].started = false;
    }

    MinHeap bigHeap(big, KEY_BURST, 8);
    for (int i = 0; i < N; i++) {
        bigHeap.insert(i);
    }
    check(bigHeap.size() == N, "MinHeap holds 1500 random items");
    check(verifyHeapProperty(bigHeap, big, KEY_BURST), "MinHeap invariant holds after 1500 inserts");

    int prevIdx = bigHeap.extractMin();
    bool sortedOk = true;
    for (int i = 1; i < N; i++) {
        int curIdx = bigHeap.extractMin();
        bool ok = (big[prevIdx].burst < big[curIdx].burst) ||
                  (big[prevIdx].burst == big[curIdx].burst && big[prevIdx].pid <= big[curIdx].pid);
        if (!ok) {
            sortedOk = false;
            break;
        }
        prevIdx = curIdx;
    }
    check(sortedOk && bigHeap.isEmpty(), "MinHeap 1500 extracts strictly ordered by (burst, PID)");

    // Bottom-up buildHeap on 1500 random items
    int* idxs = new int[N];
    for (int i = 0; i < N; i++) {
        idxs[i] = i;
    }
    bigHeap.buildHeap(idxs, N);
    check(verifyHeapProperty(bigHeap, big, KEY_BURST), "MinHeap buildHeap invariant holds for N=1500");

    delete[] idxs;
    delete[] big;
}

static void testMergeSort() {
    std::cout << "\n=== Testing MergeSort (duplicates, reverse, random 500) ===\n";

    // Empty / single
    SimProcess single[1] = {{5, 3, 2, 1, 1, 2, -1, 0, 0, 0, 0, 0, false}};
    int idx1[1] = {0};
    MergeSort::sortByArrival(single, idx1, 0);
    MergeSort::sortByArrival(single, idx1, 1);
    check(idx1[0] == 0, "MergeSort empty and single element safe");

    // Duplicates in arrival time broken by PID
    SimProcess dup[6];
    dup[0] = {12, 5, 1, 1, 1, 1, -1, 0, 0, 0, 0, 0, false};
    dup[1] = {3,  2, 1, 1, 1, 1, -1, 0, 0, 0, 0, 0, false};
    dup[2] = {7,  5, 1, 1, 1, 1, -1, 0, 0, 0, 0, 0, false};
    dup[3] = {1,  5, 1, 1, 1, 1, -1, 0, 0, 0, 0, 0, false};
    dup[4] = {9,  0, 1, 1, 1, 1, -1, 0, 0, 0, 0, 0, false};
    dup[5] = {2,  2, 1, 1, 1, 1, -1, 0, 0, 0, 0, 0, false};
    int dIdx[6] = {0, 1, 2, 3, 4, 5};
    MergeSort::sortByArrival(dup, dIdx, 6);

    int expectedPids[6] = {9, 2, 3, 1, 7, 12};
    bool dupOk = true;
    for (int i = 0; i < 6; i++) {
        if (dup[dIdx[i]].pid != expectedPids[i]) {
            dupOk = false;
        }
    }
    check(dupOk, "MergeSort orders by (arrival, PID) with duplicate arrivals");

    // 500 random processes
    const int M = 500;
    SimProcess* arr = new SimProcess[M];
    int* ord = new int[M];
    for (int i = 0; i < M; i++) {
        arr[i] = {i + 1, std::rand() % 50, 5, 1, 1, 5, -1, 0, 0, 0, 0, 0, false};
        ord[i] = i;
    }
    MergeSort::sortByArrival(arr, ord, M);
    bool randSortOk = true;
    for (int i = 1; i < M; i++) {
        const SimProcess& a = arr[ord[i - 1]];
        const SimProcess& b = arr[ord[i]];
        if (a.arrival > b.arrival || (a.arrival == b.arrival && a.pid > b.pid)) {
            randSortOk = false;
            break;
        }
    }
    check(randSortOk, "MergeSort 500 random processes sorted correctly");

    delete[] ord;
    delete[] arr;
}

static void testPhase1Integration() {
    std::cout << "\n=== Testing Phase 1 ProcessTable + HashTable + SimSnapshot ===\n";
    ProcessTable table;
    HashTable hash(5);

    Process p1 = {105, "net",  4, 6, 2};
    Process p2 = {101, "init", 0, 3, 1};
    Process p3 = {103, "io",   4, 5, 3};

    ProcessNode* n1 = table.insertAtTail(p1);
    hash.insert(p1.pid, n1);
    ProcessNode* n2 = table.insertAtTail(p2);
    hash.insert(p2.pid, n2);
    ProcessNode* n3 = table.insertAtTail(p3);
    hash.insert(p3.pid, n3);

    check(hash.search(103) == n3, "HashTable lookup finds PID 103 in O(1) avg");

    SimSnapshot snap;
    snap.buildFromTable(table);
    check(snap.size() == 3, "SimSnapshot built 3 processes");
    check(snap.get(0).pid == 101 && snap.get(1).pid == 103 && snap.get(2).pid == 105,
          "SimSnapshot ordered by (arrival, PID) without changing ProcessTable");
    check(table.getHead()->data.pid == 105, "Source ProcessTable order untouched");

    // Rule: remove PID from HashTable BEFORE deleting node from ProcessTable
    hash.remove(103);
    table.deleteByPid(103);
    check(hash.search(103) == nullptr && table.size() == 2,
          "Safe removal: HashTable remove before ProcessTable deleteByPid");
}

int main() {
    std::cout << "===== P19 Data Structure Unit Tests =====\n";
    {
        testQueue();
        testCircularQueue();
        testMinHeap();
        testMergeSort();
        testPhase1Integration();
    }

    std::cout << "\nSummary: " << g_passed << " passed, " << g_failed << " failed.\n";
    std::cout << "Memory check: allocs=" << g_allocCount
              << ", frees=" << g_freeCount
              << ", leaked=" << (g_allocCount - g_freeCount) << "\n";

    return (g_failed == 0 && g_allocCount == g_freeCount) ? 0 : 1;
}
