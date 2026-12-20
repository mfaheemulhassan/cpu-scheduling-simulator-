// Priority scheduling implementation and process priority management.
// File: include/PriorityScheduler.h
// Purpose: Non-preemptive Priority scheduler with configurable aging using MinHeap
// Owner: Maiz Abbas

#ifndef PRIORITY_SCHEDULER_H
#define PRIORITY_SCHEDULER_H

#include "SimSnapshot.h"
#include "GanttChart.h"
#include "Metrics.h"

class PriorityScheduler {
private:
    bool useAging;
    int agingInterval;
    int agingStep;

public:
    // Lower priority number = higher priority.
    // Default: aging enabled, interval=5, step=1. Time: O(1), Space: O(1)
    PriorityScheduler(bool enableAging = true, int interval = 5, int step = 1);

    // Updates aging settings (interval and step clamped to >= 1). Time: O(1), Space: O(1)
    void configure(bool enableAging, int interval, int step);

    // Accessors for current settings. Time: O(1), Space: O(1)
    bool isAgingEnabled() const;
    int getAgingInterval() const;
    int getAgingStep() const;

    // Runs non-preemptive Priority scheduling on a fresh copy of input.
    // Aging formula at each dispatch:
    //   effectivePriority = max(0, basePriority - (timeWaitingSinceLastRun / agingInterval) * agingStep)
    // Because keys change, the heap is rebuilt with bottom-up buildHeap (O(n) per dispatch when aging is on).
    // Without aging, dispatch is O(log n). Time: O(n^2) with aging, O(n log n) without. Space: O(n)
    void run(const SimSnapshot& input, GanttChart& chart, Metrics& metrics,
             SimSnapshot* resultOut = nullptr) const;

    // Builds a built-in starvation demonstration scenario:
    // P1 (low priority 10, burst 6, arrives t=0) + 12 high-priority arrivals (priority 1, burst 3).
    // Without aging P1 finishes dead last (wait = 36); with aging (interval=3, step=3) P1 waits only 12.
    // Time: O(n log n), Space: O(n)
    static void buildStarvationScenario(SimSnapshot& out);
};

#endif
