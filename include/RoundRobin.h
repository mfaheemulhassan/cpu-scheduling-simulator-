// File: include/RoundRobin.h
// Purpose: Round Robin scheduler using growable CircularQueue with configurable quantum
// Owner: Imman Fatima

#ifndef ROUND_ROBIN_H
#define ROUND_ROBIN_H

#include "SimSnapshot.h"
#include "GanttChart.h"
#include "Metrics.h"

class RoundRobin {
private:
    int quantum;

public:
    // Constructs Round Robin scheduler with quantum >= 1 (default 4). Time: O(1), Space: O(1)
    explicit RoundRobin(int timeQuantum = 4);

    // Updates time quantum (values < 1 are clamped to 1). Time: O(1), Space: O(1)
    void setQuantum(int timeQuantum);

    // Returns configured time quantum. Time: O(1), Space: O(1)
    int getQuantum() const;

    // Runs Round Robin on a fresh copy of input.
    // Rule: arrivals at the exact moment a quantum expires are admitted BEFORE the
    // preempted process is re-enqueued.
    // Time: O(totalBurst / quantum + n), Space: O(n)
    void run(const SimSnapshot& input, GanttChart& chart, Metrics& metrics,
             SimSnapshot* resultOut = nullptr) const;
};

#endif
