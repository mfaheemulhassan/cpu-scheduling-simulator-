// File: src/FCFS.cpp
// Purpose: Implementation of non-preemptive FCFS scheduler using Queue
// Owner: Muhammad Faheem ul Hassan

#include "FCFS.h"
#include "Queue.h"

// Executes FCFS scheduling in (arrival, PID) order. Time: O(n), Space: O(n)
void FCFS::run(const SimSnapshot& input, GanttChart& chart, Metrics& metrics,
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

    Queue readyQueue;
    int nextArr = 0;
    int completed = 0;
    int clock = 0;

    while (completed < n) {
        // Admit all processes arriving at or before current clock
        while (nextArr < n && work.get(nextArr).arrival <= clock) {
            readyQueue.enqueue(nextArr);
            nextArr++;
        }

        // If CPU is idle, jump straight to next arrival and record IDLE slice
        if (readyQueue.isEmpty()) {
            int nextTime = work.get(nextArr).arrival;
            chart.addSlice(-1, clock, nextTime);
            clock = nextTime;
            while (nextArr < n && work.get(nextArr).arrival <= clock) {
                readyQueue.enqueue(nextArr);
                nextArr++;
            }
        }

        int idx = readyQueue.dequeue();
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
