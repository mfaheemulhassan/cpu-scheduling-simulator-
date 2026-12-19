// File: src/SJF.cpp
// Purpose: Implementation of non-preemptive SJF scheduler using MinHeap
// Owner: Maiz Abbas

#include "SJF.h"
#include "MinHeap.h"
#include "Common.h"

// Runs non-preemptive SJF selecting shortest burst via MinHeap in O(log n).
// Time: O(n log n), Space: O(n)
void SJF::run(const SimSnapshot& input, GanttChart& chart, Metrics& metrics,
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

    MinHeap readyHeap(work.data(), KEY_BURST, maxInt(16, n));
    int nextArr = 0;
    int completed = 0;
    int clock = 0;

    while (completed < n) {
        // Admit all processes arriving at or before clock
        while (nextArr < n && work.get(nextArr).arrival <= clock) {
            readyHeap.insert(nextArr);
            nextArr++;
        }

        // Jump over idle gap if heap is empty
        if (readyHeap.isEmpty()) {
            int nextTime = work.get(nextArr).arrival;
            chart.addSlice(-1, clock, nextTime);
            clock = nextTime;
            while (nextArr < n && work.get(nextArr).arrival <= clock) {
                readyHeap.insert(nextArr);
                nextArr++;
            }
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

    metrics.compute(work, chart);
    if (resultOut != nullptr) {
        resultOut->copyFrom(work);
    }
}
