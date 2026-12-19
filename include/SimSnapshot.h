// File: include/SimSnapshot.h
// Purpose: Dynamic array snapshot of ProcessTable ordered by (arrival, PID) via MergeSort
// Owner: Muhammad Faheem ul Hassan

#ifndef SIM_SNAPSHOT_H
#define SIM_SNAPSHOT_H

#include "ProcessTable.h"
#include "SimProcess.h"

class SimSnapshot {
private:
    SimProcess* processes;
    int count;

public:
    // Constructs an empty snapshot. Time: O(1), Space: O(1)
    SimSnapshot();
    // Frees dynamic SimProcess array. Time: O(1), Space: O(1)
    ~SimSnapshot();

    SimSnapshot(const SimSnapshot&) = delete;
    SimSnapshot& operator=(const SimSnapshot&) = delete;

    // Copies all entries from ProcessTable and orders them by (arrival, PID) using MergeSort.
    // The source ProcessTable is never modified. Time: O(n log n), Space: O(n)
    void buildFromTable(const ProcessTable& table);

    // Populates snapshot from a raw array of SimProcess and orders by (arrival, PID) via MergeSort.
    // Time: O(n log n), Space: O(n)
    void buildFromArray(const SimProcess* src, int n);

    // Replaces contents with a fresh deep copy of other (safe explicit copy).
    // Time: O(n), Space: O(n)
    void copyFrom(const SimSnapshot& other);

    // Resets runtime simulation fields back to initial values. Time: O(n), Space: O(1)
    void resetSimulationFields();

    // Frees array and sets count to 0. Time: O(1), Space: O(1)
    void clear();

    // Returns number of processes in snapshot. Time: O(1), Space: O(1)
    int size() const;

    // Returns true if snapshot contains zero processes. Time: O(1), Space: O(1)
    bool isEmpty() const;

    // Mutable access to process at index i. Time: O(1), Space: O(1)
    SimProcess& get(int i);

    // Const access to process at index i. Time: O(1), Space: O(1)
    const SimProcess& get(int i) const;

    // Returns raw pointer to underlying array (for MinHeap). Time: O(1), Space: O(1)
    SimProcess* data();
    const SimProcess* data() const;
};

#endif
