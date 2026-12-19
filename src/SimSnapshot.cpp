// File: src/SimSnapshot.cpp
// Purpose: Implementation of SimSnapshot ordered by (arrival, PID) with MergeSort
// Owner: Muhammad Faheem ul Hassan

#include "SimSnapshot.h"
#include "MergeSort.h"

// Constructs empty snapshot. Time: O(1), Space: O(1)
SimSnapshot::SimSnapshot() : processes(nullptr), count(0) {}

// Frees dynamic array. Time: O(1), Space: O(1)
SimSnapshot::~SimSnapshot() {
    clear();
}

// Helper: resets a single process's simulation outputs to starting values.
// Time: O(1), Space: O(1)
static void initSimFields(SimProcess& p) {
    p.effectivePriority = p.priority;
    p.remaining = p.burst;
    p.start = -1;
    p.finish = 0;
    p.waiting = 0;
    p.turnaround = 0;
    p.response = 0;
    p.level = 0;
    p.started = false;
}

// Builds sorted snapshot from ProcessTable without modifying the table.
// Time: O(n log n), Space: O(n)
void SimSnapshot::buildFromTable(const ProcessTable& table) {
    clear();
    int n = table.size();
    if (n <= 0) {
        return;
    }

    SimProcess* raw = new SimProcess[n];
    int* order = new int[n];
    ProcessNode* curr = table.getHead();
    int idx = 0;
    while (curr != nullptr && idx < n) {
        raw[idx].pid = curr->data.pid;
        raw[idx].arrival = curr->data.arrival;
        raw[idx].burst = curr->data.burst;
        raw[idx].priority = curr->data.priority;
        initSimFields(raw[idx]);
        order[idx] = idx;
        idx++;
        curr = curr->next;
    }

    MergeSort::sortByArrival(raw, order, idx);

    processes = new SimProcess[idx];
    for (int i = 0; i < idx; i++) {
        processes[i] = raw[order[i]];
    }
    count = idx;

    delete[] raw;
    delete[] order;
}

// Builds sorted snapshot from raw SimProcess array. Time: O(n log n), Space: O(n)
void SimSnapshot::buildFromArray(const SimProcess* src, int n) {
    clear();
    if (src == nullptr || n <= 0) {
        return;
    }

    SimProcess* raw = new SimProcess[n];
    int* order = new int[n];
    for (int i = 0; i < n; i++) {
        raw[i].pid = src[i].pid;
        raw[i].arrival = src[i].arrival;
        raw[i].burst = src[i].burst;
        raw[i].priority = src[i].priority;
        initSimFields(raw[i]);
        order[i] = i;
    }

    MergeSort::sortByArrival(raw, order, n);

    processes = new SimProcess[n];
    for (int i = 0; i < n; i++) {
        processes[i] = raw[order[i]];
    }
    count = n;

    delete[] raw;
    delete[] order;
}

// Deep-copies another snapshot into this object. Time: O(n), Space: O(n)
void SimSnapshot::copyFrom(const SimSnapshot& other) {
    if (this == &other) {
        return;
    }
    clear();
    if (other.count <= 0) {
        return;
    }
    processes = new SimProcess[other.count];
    for (int i = 0; i < other.count; i++) {
        processes[i] = other.processes[i];
    }
    count = other.count;
}

// Resets all runtime simulation fields to initial defaults. Time: O(n), Space: O(1)
void SimSnapshot::resetSimulationFields() {
    for (int i = 0; i < count; i++) {
        initSimFields(processes[i]);
    }
}

// Frees underlying array. Time: O(1), Space: O(1)
void SimSnapshot::clear() {
    delete[] processes;
    processes = nullptr;
    count = 0;
}

// Returns number of processes. Time: O(1), Space: O(1)
int SimSnapshot::size() const {
    return count;
}

// Returns true when snapshot is empty. Time: O(1), Space: O(1)
bool SimSnapshot::isEmpty() const {
    return count == 0;
}

// Returns mutable process reference at i. Time: O(1), Space: O(1)
SimProcess& SimSnapshot::get(int i) {
    return processes[i];
}

// Returns const process reference at i. Time: O(1), Space: O(1)
const SimProcess& SimSnapshot::get(int i) const {
    return processes[i];
}

// Returns raw pointer to process array. Time: O(1), Space: O(1)
SimProcess* SimSnapshot::data() {
    return processes;
}

// Returns const raw pointer to process array. Time: O(1), Space: O(1)
const SimProcess* SimSnapshot::data() const {
    return processes;
}
