// File: include/Metrics.h
// Purpose: Computes and prints scheduling performance metrics from SimSnapshot + GanttChart
// Owner: Imman Fatima

#ifndef METRICS_H
#define METRICS_H

#include "SimSnapshot.h"
#include "GanttChart.h"
#include <iostream>
#include <string>

struct Metrics {
    double avgWaiting;
    double avgTurnaround;
    double avgResponse;
    double cpuUtilization;   // percentage 0..100
    double throughput;       // processes per time unit
    int contextSwitches;
    int maxWaiting;
    int firstArrival;
    int lastFinish;
    int busyTime;
    int totalTime;
    int processCount;

    // Initializes all metrics to zero. Time: O(1), Space: O(1)
    Metrics();

    // Computes per-process turnaround, waiting, response consistently. Time: O(1), Space: O(1)
    static void finalizeProcess(SimProcess& p);

    // Computes aggregate metrics from completed snapshot and Gantt chart.
    // Time: O(n + k), Space: O(1)
    void compute(const SimSnapshot& snap, const GanttChart& chart);

    // Prints summary metrics without <iomanip>. Time: O(1), Space: O(1)
    void print(const std::string& title, std::ostream& out = std::cout) const;

    // Prints per-process results table sorted by PID ascending or snapshot order.
    // Time: O(n), Space: O(1)
    static void printProcessTable(const SimSnapshot& snap, std::ostream& out = std::cout);
};

#endif
