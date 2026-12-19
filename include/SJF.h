// File: include/SJF.h
// Purpose: Non-preemptive Shortest Job First scheduler using MinHeap (KEY_BURST)
// Owner: Maiz Abbas

#ifndef SJF_H
#define SJF_H

#include "SimSnapshot.h"
#include "GanttChart.h"
#include "Metrics.h"

class SJF {
public:
    // Runs non-preemptive SJF on a fresh copy of input using MinHeap (lower PID breaks ties).
    // Time: O(n log n), Space: O(n)
    void run(const SimSnapshot& input, GanttChart& chart, Metrics& metrics,
             SimSnapshot* resultOut = nullptr) const;
};

#endif
