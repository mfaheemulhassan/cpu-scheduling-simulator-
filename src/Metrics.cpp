// File: src/Metrics.cpp
// Purpose: Implementation of scheduling Metrics calculation and formatting
// Owner: Imman Fatima

#include "Metrics.h"
#include "Common.h"

// Zero-initializes all metric fields. Time: O(1), Space: O(1)
Metrics::Metrics()
    : avgWaiting(0.0), avgTurnaround(0.0), avgResponse(0.0),
      cpuUtilization(0.0), throughput(0.0), contextSwitches(0),
      maxWaiting(0), firstArrival(0), lastFinish(0),
      busyTime(0), totalTime(0), processCount(0) {}

// Single formula definition for per-process derived metrics. Time: O(1), Space: O(1)
void Metrics::finalizeProcess(SimProcess& p) {
    p.turnaround = p.finish - p.arrival;
    p.waiting = p.turnaround - p.burst;
    p.response = p.start - p.arrival;
}

// Aggregates metrics over snapshot and Gantt chart. Time: O(n + k), Space: O(1)
void Metrics::compute(const SimSnapshot& snap, const GanttChart& chart) {
    avgWaiting = 0.0;
    avgTurnaround = 0.0;
    avgResponse = 0.0;
    cpuUtilization = 0.0;
    throughput = 0.0;
    contextSwitches = chart.countContextSwitches();
    maxWaiting = 0;
    firstArrival = 0;
    lastFinish = 0;
    busyTime = chart.totalBusyTime();
    totalTime = 0;
    processCount = snap.size();

    if (processCount <= 0) {
        return;
    }

    double sumWait = 0.0;
    double sumTat = 0.0;
    double sumResp = 0.0;
    int minArr = INF;
    int maxFin = -INF;

    for (int i = 0; i < processCount; i++) {
        const SimProcess& p = snap.get(i);
        sumWait += static_cast<double>(p.waiting);
        sumTat += static_cast<double>(p.turnaround);
        sumResp += static_cast<double>(p.response);
        if (p.waiting > maxWaiting) {
            maxWaiting = p.waiting;
        }
        if (p.arrival < minArr) {
            minArr = p.arrival;
        }
        if (p.finish > maxFin) {
            maxFin = p.finish;
        }
    }

    firstArrival = minArr;
    lastFinish = maxFin;
    totalTime = lastFinish - firstArrival;

    avgWaiting = sumWait / static_cast<double>(processCount);
    avgTurnaround = sumTat / static_cast<double>(processCount);
    avgResponse = sumResp / static_cast<double>(processCount);

    if (totalTime > 0) {
        cpuUtilization = (static_cast<double>(busyTime) / static_cast<double>(totalTime)) * 100.0;
        throughput = static_cast<double>(processCount) / static_cast<double>(totalTime);
    }
}

// Prints summary metrics using ostream precision/width (no <iomanip>). Time: O(1), Space: O(1)
void Metrics::print(const std::string& title, std::ostream& out) const {
    out << "--- " << title << " Metrics ---\n";
    out << "  Processes        : " << processCount << "\n";
    out << "  Avg Waiting      : ";
    printFixed(out, avgWaiting, 2, 0);
    out << "\n";
    out << "  Avg Turnaround   : ";
    printFixed(out, avgTurnaround, 2, 0);
    out << "\n";
    out << "  Avg Response     : ";
    printFixed(out, avgResponse, 2, 0);
    out << "\n";
    out << "  Max Waiting      : " << maxWaiting << "\n";
    out << "  CPU Utilization  : ";
    printFixed(out, cpuUtilization, 2, 0);
    out << "%\n";
    out << "  Throughput       : ";
    printFixed(out, throughput, 4, 0);
    out << " proc/unit\n";
    out << "  Context Switches : " << contextSwitches << "\n";
    out << "  Span [minA..maxF]: [" << firstArrival << ", " << lastFinish
        << "] (busy " << busyTime << " / total " << totalTime << ")\n";
}

// Prints aligned per-process table. Time: O(n), Space: O(1)
void Metrics::printProcessTable(const SimSnapshot& snap, std::ostream& out) {
    out << "  PID  Arr  Bst  Pri  St   Fin  TAT  Wt   Rsp  Lvl\n";
    out << "  ------------------------------------------------\n";
    for (int i = 0; i < snap.size(); i++) {
        const SimProcess& p = snap.get(i);
        out << "  ";
        printIntWidth(out, p.pid, 3);
        out << "  ";
        printIntWidth(out, p.arrival, 3);
        out << "  ";
        printIntWidth(out, p.burst, 3);
        out << "  ";
        printIntWidth(out, p.priority, 3);
        out << "  ";
        printIntWidth(out, p.start, 3);
        out << "  ";
        printIntWidth(out, p.finish, 3);
        out << "  ";
        printIntWidth(out, p.turnaround, 3);
        out << "  ";
        printIntWidth(out, p.waiting, 3);
        out << "  ";
        printIntWidth(out, p.response, 3);
        out << "  ";
        printIntWidth(out, p.level, 3);
        out << "\n";
    }
}
