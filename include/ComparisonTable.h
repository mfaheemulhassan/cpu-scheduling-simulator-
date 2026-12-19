// File: include/ComparisonTable.h
// Purpose: Side-by-side comparison of all 5 schedulers + RR quantum sweep with ASCII bar chart
// Owner: Imman Fatima

#ifndef COMPARISON_TABLE_H
#define COMPARISON_TABLE_H

#include <iostream>
#include <string>
#include "SimSnapshot.h"
#include "Metrics.h"
#include "FileIO.h"

struct AlgoResult {
    std::string name;
    Metrics metrics;
    double elapsedMs;
};

class ComparisonTable {
public:
    // Runs FCFS, Round Robin, SJF, Priority (with aging), and MLFQ on the same workload,
    // prints formatted comparison table with '*' marking the best per column, plus ASCII bar chart.
    // Time: sum of all 5 algorithms, Space: O(n)
    static void runAll(const SimSnapshot& input,
                       const SimConfig& cfg,
                       std::ostream& out = std::cout,
                       bool logResults = false,
                       const std::string& logPath = "data/results_log.txt");

    // Runs Round Robin for q = 1, 2, 4, 8, 16, 32, 64 and prints comparison table + bar chart.
    // Time: O(7 * totalBurst), Space: O(n)
    static void runQuantumSweep(const SimSnapshot& input, std::ostream& out = std::cout);
};

#endif
