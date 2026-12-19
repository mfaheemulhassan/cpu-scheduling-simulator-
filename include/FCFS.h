// File: include/FCFS.h
// Purpose: First-Come First-Served scheduler using linked-list Queue
// Owner: Muhammad Faheem ul Hassan

#ifndef FCFS_H
#define FCFS_H

#include "SimSnapshot.h"
#include "GanttChart.h"
#include "Metrics.h"

class FCFS {
public:
    // Runs FCFS on a fresh copy of input; writes Gantt chart, Metrics, and optionally result snapshot.
    // Time: O(n), Space: O(n)
    void run(const SimSnapshot& input, GanttChart& chart, Metrics& metrics,
             SimSnapshot* resultOut = nullptr) const;
};

#endif
