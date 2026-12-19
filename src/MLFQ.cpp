// File: src/MLFQ.cpp
// Purpose: Implementation of Multi-Level Feedback Queue using linked-list Queue per level
// Owner: Imman Fatima

#include "MLFQ.h"
#include "Queue.h"
#include "Common.h"

// Default 3-level MLFQ: Q0 (q=4), Q1 (q=8), Q2 (FCFS), boost every 20 ticks.
// Time: O(1), Space: O(1)
MLFQ::MLFQ() : numLevels(3), boostInterval(20) {
    quantums[0] = 4;
    quantums[1] = 8;
    quantums[2] = INF;
    quantums[3] = INF;
    quantums[4] = INF;
}

// Configures level count (clamped 1..5), quantums, and boost interval. Time: O(levels), Space: O(1)
void MLFQ::configure(int levelsCount, const int* levelQuantums, int boostEvery) {
    if (levelsCount < 1) {
        numLevels = 1;
    } else if (levelsCount > MAX_LEVELS) {
        numLevels = MAX_LEVELS;
    } else {
        numLevels = levelsCount;
    }

    for (int i = 0; i < MAX_LEVELS; i++) {
        if (i < numLevels && levelQuantums != nullptr) {
            quantums[i] = (levelQuantums[i] <= 0) ? INF : levelQuantums[i];
        } else {
            quantums[i] = INF;
        }
    }
    // Lowest level is always FCFS by design when only default or explicit INF is given
    boostInterval = (boostEvery < 0) ? 0 : boostEvery;
}

// Returns number of queues. Time: O(1), Space: O(1)
int MLFQ::getNumLevels() const {
    return numLevels;
}

// Returns quantum at level (INF means FCFS). Time: O(1), Space: O(1)
int MLFQ::getQuantum(int level) const {
    if (level < 0 || level >= numLevels) {
        return INF;
    }
    return quantums[level];
}

// Returns boost interval (0 = disabled). Time: O(1), Space: O(1)
int MLFQ::getBoostInterval() const {
    return boostInterval;
}

// Runs tick-accurate MLFQ simulation with one linked-list Queue per level.
// Time: O(totalTime * numLevels), Space: O(n + numLevels)
void MLFQ::run(const SimSnapshot& input, GanttChart& chart, Metrics& metrics,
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

    // Dynamically allocate one linked-list Queue per priority level
    Queue** levels = new Queue*[numLevels];
    for (int i = 0; i < numLevels; i++) {
        levels[i] = new Queue();
    }

    int nextArr = 0;
    int completed = 0;
    int clock = 0;
    int lastBoostTime = 0;
    int runningIdx = -1;
    int runningLevel = -1;
    int sliceUsed = 0;

    while (completed < n) {
        // 1. Admit all arrivals with arrival <= clock into Q0 in (arrival, PID) order.
        //    (Ensures arrivals at exact quantum expiry enter Q0 immediately.)
        while (nextArr < n && work.get(nextArr).arrival <= clock) {
            work.get(nextArr).level = 0;
            levels[0]->enqueue(nextArr);
            nextArr++;
        }

        // 2. Periodic priority boost: move all waiting processes (and any running
        //    lower-level process) back to Q0 to prevent starvation.
        if (boostInterval > 0 && clock > 0 && (clock - lastBoostTime >= boostInterval)) {
            for (int lvl = 1; lvl < numLevels; lvl++) {
                while (!levels[lvl]->isEmpty()) {
                    int moved = levels[lvl]->dequeue();
                    work.get(moved).level = 0;
                    levels[0]->enqueue(moved);
                }
            }
            if (runningIdx != -1 && runningLevel > 0) {
                work.get(runningIdx).level = 0;
                levels[0]->enqueue(runningIdx);
                runningIdx = -1;
                runningLevel = -1;
                sliceUsed = 0;
            }
            lastBoostTime = clock;
        }

        // 3. Preemption: if a higher-level queue has work, preempt running process
        //    and place it at the TAIL of its own level.
        if (runningIdx != -1) {
            bool higherWaiting = false;
            for (int lvl = 0; lvl < runningLevel; lvl++) {
                if (!levels[lvl]->isEmpty()) {
                    higherWaiting = true;
                    break;
                }
            }
            if (higherWaiting) {
                levels[runningLevel]->enqueue(runningIdx);
                runningIdx = -1;
                runningLevel = -1;
                sliceUsed = 0;
            }
        }

        // 4. Dispatch from highest non-empty level if CPU is free.
        if (runningIdx == -1) {
            int chosenLevel = -1;
            for (int lvl = 0; lvl < numLevels; lvl++) {
                if (!levels[lvl]->isEmpty()) {
                    chosenLevel = lvl;
                    break;
                }
            }
            if (chosenLevel == -1) {
                // Jump over idle gap and reset boost timer on idle boundary
                int nextTime = work.get(nextArr).arrival;
                chart.addSlice(-1, clock, nextTime);
                clock = nextTime;
                lastBoostTime = clock;
                continue;
            }
            runningIdx = levels[chosenLevel]->dequeue();
            runningLevel = chosenLevel;
            sliceUsed = 0;
        }

        // 5. Execute 1 time unit
        SimProcess& p = work.get(runningIdx);
        if (!p.started) {
            p.started = true;
            p.start = clock;
        }
        chart.addSlice(p.pid, clock, clock + 1);
        clock++;
        p.remaining--;
        sliceUsed++;

        // 6. Post-tick completion or quantum expiry demotion
        if (p.remaining == 0) {
            p.finish = clock;
            Metrics::finalizeProcess(p);
            completed++;
            runningIdx = -1;
            runningLevel = -1;
            sliceUsed = 0;
        } else if (runningLevel < numLevels - 1 &&
                   quantums[runningLevel] < INF &&
                   sliceUsed >= quantums[runningLevel]) {
            p.level = runningLevel + 1;
            levels[p.level]->enqueue(runningIdx);
            runningIdx = -1;
            runningLevel = -1;
            sliceUsed = 0;
        }
    }

    for (int i = 0; i < numLevels; i++) {
        delete levels[i];
    }
    delete[] levels;

    metrics.compute(work, chart);
    if (resultOut != nullptr) {
        resultOut->copyFrom(work);
    }
}
