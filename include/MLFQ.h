// File: include/MLFQ.h
// Purpose: Multi-Level Feedback Queue scheduler (default 3 levels: Q0 q=4, Q1 q=8, Q2 FCFS)
// Owner: Imman Fatima

#ifndef MLFQ_H
#define MLFQ_H

#include "SimSnapshot.h"
#include "GanttChart.h"
#include "Metrics.h"

class MLFQ {
private:
    static const int MAX_LEVELS = 5;
    int numLevels;
    int quantums[MAX_LEVELS];   // INF means FCFS (no quantum expiry)
    int boostInterval;          // 0 disables periodic priority boost

public:
    // Constructs default 3-level MLFQ: Q0 q=4, Q1 q=8, Q2 FCFS (INF), boost=20.
    // Time: O(1), Space: O(1)
    MLFQ();

    // Configures 1..5 levels, per-level quantums (<= 0 or >= INF treated as FCFS), and boost interval.
    // Time: O(levels), Space: O(1)
    void configure(int levelsCount, const int* levelQuantums, int boostEvery);

    // Accessors. Time: O(1), Space: O(1)
    int getNumLevels() const;
    int getQuantum(int level) const;
    int getBoostInterval() const;

    // Runs MLFQ on a fresh copy of input using one linked-list Queue per level.
    // Rules:
    //   - New arrivals enter Q0 in (arrival, PID) order.
    //   - Full quantum used -> demoted one level (unless already at bottom level).
    //   - Higher-level arrival preempts running lower-level process; preempted process
    //     goes to the TAIL of its own level.
    //   - Every boostInterval time units, all waiting processes (and any running lower-level
    //     process) move back to Q0.
    //   - Arrival at exact moment a quantum expires enters Q0 BEFORE demoted process runs again.
    // Time: O(totalTime * numLevels), Space: O(n + numLevels)
    void run(const SimSnapshot& input, GanttChart& chart, Metrics& metrics,
             SimSnapshot* resultOut = nullptr) const;
};

#endif
