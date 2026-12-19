// File: src/RoundRobin.cpp
// Purpose: Implementation of Round Robin scheduler using CircularQueue
// Owner: Imman Fatima

#include "RoundRobin.h"
#include "CircularQueue.h"
#include "Common.h"

// Constructs Round Robin with minimum quantum 1. Time: O(1), Space: O(1)
RoundRobin::RoundRobin(int timeQuantum)
    : quantum((timeQuantum < 1) ? 1 : timeQuantum) {}

// Sets quantum (clamped to >= 1). Time: O(1), Space: O(1)
void RoundRobin::setQuantum(int timeQuantum) {
    quantum = (timeQuantum < 1) ? 1 : timeQuantum;
}

// Returns current quantum. Time: O(1), Space: O(1)
int RoundRobin::getQuantum() const {
    return quantum;
}

// Executes Round Robin scheduling with O(1) circular queue operations.
// Tie/ordering rule: A process arriving at the exact moment a quantum expires
// is admitted into the ready queue BEFORE the preempted process is re-enqueued.
// Time: O(totalBurst / quantum + n), Space: O(n)
void RoundRobin::run(const SimSnapshot& input, GanttChart& chart, Metrics& metrics,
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

    CircularQueue readyQueue(maxInt(8, n));
    int nextArr = 0;
    int completed = 0;
    int clock = 0;

    // Admit any processes arriving at time 0 in (arrival, PID) order
    while (nextArr < n && work.get(nextArr).arrival <= clock) {
        readyQueue.enqueue(nextArr);
        nextArr++;
    }

    while (completed < n) {
        // Jump over idle gap if nothing is ready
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

        if (!p.started) {
            p.started = true;
            p.start = clock;
        }

        int runTime = minInt(quantum, p.remaining);
        chart.addSlice(p.pid, clock, clock + runTime);
        clock += runTime;
        p.remaining -= runTime;

        // Admit new arrivals up to and including exact quantum expiry BEFORE re-enqueueing p
        while (nextArr < n && work.get(nextArr).arrival <= clock) {
            readyQueue.enqueue(nextArr);
            nextArr++;
        }

        if (p.remaining == 0) {
            p.finish = clock;
            Metrics::finalizeProcess(p);
            completed++;
        } else {
            readyQueue.enqueue(idx);
        }
    }

    metrics.compute(work, chart);
    if (resultOut != nullptr) {
        resultOut->copyFrom(work);
    }
}
