// File: src/PriorityScheduler.cpp
// Purpose: Implementation of non-preemptive Priority scheduler with aging
// Owner: Maiz Abbas

#include "PriorityScheduler.h"
#include "MinHeap.h"
#include "Common.h"

// Constructs priority scheduler with aging configuration. Time: O(1), Space: O(1)
PriorityScheduler::PriorityScheduler(bool enableAging, int interval, int step)
    : useAging(enableAging),
      agingInterval((interval < 1) ? 1 : interval),
      agingStep((step < 1) ? 1 : step) {}

// Updates aging parameters. Time: O(1), Space: O(1)
void PriorityScheduler::configure(bool enableAging, int interval, int step) {
    useAging = enableAging;
    agingInterval = (interval < 1) ? 1 : interval;
    agingStep = (step < 1) ? 1 : step;
}

// Returns whether aging is active. Time: O(1), Space: O(1)
bool PriorityScheduler::isAgingEnabled() const {
    return useAging;
}

// Returns aging interval. Time: O(1), Space: O(1)
int PriorityScheduler::getAgingInterval() const {
    return agingInterval;
}

// Returns aging step. Time: O(1), Space: O(1)
int PriorityScheduler::getAgingStep() const {
    return agingStep;
}

// Runs non-preemptive priority scheduling using MinHeap.
// With aging: recalculates effectivePriority for waiting processes and calls heap.rebuild()
// (O(n) bottom-up Floyd heapify at each dispatch decision because keys changed).
// Without aging: keeps base priority and selects in O(log n).
// Time: O(n^2) with aging, O(n log n) without. Space: O(n)
void PriorityScheduler::run(const SimSnapshot& input, GanttChart& chart, Metrics& metrics,
                            SimSnapshot* resultOut) const {
    SimSnapshot work;
    work.copyFrom(input);
    work.resetSimulationFields();
    chart.clear();

    int n = work.size();
    if (n == 0) {
        metrics.compute(work, chart);
        if (resultOut != nullptr) {
            resultOut->copyFrom(work);
        }
        return;
    }

    // Track when each process entered the ready state (equals arrival for non-preemptive)
    int* lastReadyTime = new int[n];
    for (int i = 0; i < n; i++) {
        lastReadyTime[i] = work.get(i).arrival;
        work.get(i).effectivePriority = work.get(i).priority;
    }

    MinHeap readyHeap(work.data(), KEY_EFFECTIVE_PRIORITY, maxInt(16, n));
    int nextArr = 0;
    int completed = 0;
    int clock = 0;

    while (completed < n) {
        // Admit all arrivals up to current clock
        while (nextArr < n && work.get(nextArr).arrival <= clock) {
            readyHeap.insert(nextArr);
            nextArr++;
        }

        // Jump over idle gap if no process is ready
        if (readyHeap.isEmpty()) {
            int nextTime = work.get(nextArr).arrival;
            chart.addSlice(-1, clock, nextTime);
            clock = nextTime;
            while (nextArr < n && work.get(nextArr).arrival <= clock) {
                readyHeap.insert(nextArr);
                nextArr++;
            }
        }

        // Recompute aged priorities and rebuild heap bottom-up in O(n)
        if (useAging) {
            int heapCount = readyHeap.size();
            for (int i = 0; i < heapCount; i++) {
                int pIdx = readyHeap.getAt(i);
                SimProcess& wp = work.get(pIdx);
                int waitSinceLastRun = clock - lastReadyTime[pIdx];
                if (waitSinceLastRun < 0) {
                    waitSinceLastRun = 0;
                }
                int boost = (waitSinceLastRun / agingInterval) * agingStep;
                wp.effectivePriority = maxInt(0, wp.priority - boost);
            }
            readyHeap.rebuild();
        }

        int idx = readyHeap.extractMin();
        SimProcess& p = work.get(idx);

        p.started = true;
        p.start = clock;
        chart.addSlice(p.pid, clock, clock + p.burst);
        clock += p.burst;
        p.remaining = 0;
        p.finish = clock;
        Metrics::finalizeProcess(p);
        completed++;
    }

    delete[] lastReadyTime;

    metrics.compute(work, chart);
    if (resultOut != nullptr) {
        resultOut->copyFrom(work);
    }
}

// Built-in starvation proof scenario:
// P1 (low priority 10, burst 6) competes against 12 high-priority arrivals (priority 1, burst 3).
// Time: O(n log n), Space: O(n)
void PriorityScheduler::buildStarvationScenario(SimSnapshot& out) {
    const int total = 13;
    SimProcess list[total];

    // Victim low-priority process arriving at t = 0
    list[0].pid = 1;
    list[0].arrival = 0;
    list[0].burst = 6;
    list[0].priority = 10;

    // Stream of high-priority processes arriving every 2 time units
    for (int i = 1; i < total; i++) {
        list[i].pid = i + 1;
        list[i].arrival = (i - 1) * 2;
        list[i].burst = 3;
        list[i].priority = 1;
    }

    out.buildFromArray(list, total);
}
