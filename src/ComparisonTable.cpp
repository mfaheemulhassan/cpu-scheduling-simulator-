// File: src/ComparisonTable.cpp
// Purpose: Implementation of multi-algorithm ComparisonTable and Round Robin quantum sweep
// Owner: Imman Fatima

#include "ComparisonTable.h"
#include "Common.h"
#include "FCFS.h"
#include "RoundRobin.h"
#include "SJF.h"
#include "PriorityScheduler.h"
#include "MLFQ.h"
#include "GanttChart.h"
#include <ctime>

// Helper: prints ASCII horizontal bar chart scaled to maxWidth characters.
// Time: O(numRows), Space: O(1)
static void printWaitingBarChart(const AlgoResult results[], int count, std::ostream& out) {
    double maxWt = 0.0;
    for (int i = 0; i < count; i++) {
        if (results[i].metrics.avgWaiting > maxWt) {
            maxWt = results[i].metrics.avgWaiting;
        }
    }
    const int MAX_BAR = 40;
    out << "\n--- ASCII Bar Chart: Average Waiting Time (lower is better) ---\n";
    for (int i = 0; i < count; i++) {
        int barLen = 0;
        if (maxWt > 0.0) {
            barLen = static_cast<int>((results[i].metrics.avgWaiting / maxWt) * MAX_BAR + 0.5);
        }
        if (barLen < 1 && results[i].metrics.avgWaiting > 0.0) {
            barLen = 1;
        }
        out << "  " << padRight(results[i].name, 16) << " | "
            << repeatChar('#', barLen) << " ";
        printFixed(out, results[i].metrics.avgWaiting, 2, 0);
        out << "\n";
    }
}

// Helper: prints comparison table with '*' marking the best value in each metric column.
// Time: O(count), Space: O(1)
static void printTable(const AlgoResult results[], int count, std::ostream& out) {
    int bestWt = 0, bestTat = 0, bestRsp = 0, bestUtil = 0, bestThr = 0;
    int bestCs = 0, bestMaxWt = 0, bestTime = 0;

    for (int i = 1; i < count; i++) {
        if (results[i].metrics.avgWaiting < results[bestWt].metrics.avgWaiting) bestWt = i;
        if (results[i].metrics.avgTurnaround < results[bestTat].metrics.avgTurnaround) bestTat = i;
        if (results[i].metrics.avgResponse < results[bestRsp].metrics.avgResponse) bestRsp = i;
        if (results[i].metrics.cpuUtilization > results[bestUtil].metrics.cpuUtilization) bestUtil = i;
        if (results[i].metrics.throughput > results[bestThr].metrics.throughput) bestThr = i;
        if (results[i].metrics.contextSwitches < results[bestCs].metrics.contextSwitches) bestCs = i;
        if (results[i].metrics.maxWaiting < results[bestMaxWt].metrics.maxWaiting) bestMaxWt = i;
        if (results[i].elapsedMs < results[bestTime].elapsedMs) bestTime = i;
    }

    out << "\nAlgorithm         AvgWait   AvgTAT   AvgRsp   Util%     Thr    CS  MaxWait  Time(ms)\n";
    out << "-------------------------------------------------------------------------------------\n";
    for (int i = 0; i < count; i++) {
        const Metrics& m = results[i].metrics;
        out << padRight(results[i].name, 16) << " ";

        printFixed(out, m.avgWaiting, 2, 8);
        out << (i == bestWt ? "*" : " ");

        printFixed(out, m.avgTurnaround, 2, 8);
        out << (i == bestTat ? "*" : " ");

        printFixed(out, m.avgResponse, 2, 8);
        out << (i == bestRsp ? "*" : " ");

        printFixed(out, m.cpuUtilization, 2, 7);
        out << (i == bestUtil ? "*" : " ");

        printFixed(out, m.throughput, 4, 7);
        out << (i == bestThr ? "*" : " ");

        printIntWidth(out, m.contextSwitches, 6);
        out << (i == bestCs ? "*" : " ");

        printIntWidth(out, m.maxWaiting, 7);
        out << (i == bestMaxWt ? "*" : " ");

        printFixed(out, results[i].elapsedMs, 2, 8);
        out << (i == bestTime ? "*" : " ") << "\n";
    }
    out << "(* marks best value in each column)\n";
}

// Runs all 5 required schedulers on a fresh copy of input. Time: sum of schedulers, Space: O(n)
void ComparisonTable::runAll(const SimSnapshot& input,
                             const SimConfig& cfg,
                             std::ostream& out,
                             bool logResults,
                             const std::string& logPath) {
    if (input.isEmpty()) {
        out << "(No processes loaded. Add or load processes first.)\n";
        return;
    }

    const int NUM_ALGOS = 5;
    AlgoResult results[NUM_ALGOS];
    GanttChart chart;

    // 1. FCFS
    {
        FCFS fcfs;
        results[0].name = "FCFS";
        clock_t t0 = std::clock();
        fcfs.run(input, chart, results[0].metrics, nullptr);
        clock_t t1 = std::clock();
        results[0].elapsedMs = (static_cast<double>(t1 - t0) / CLOCKS_PER_SEC) * 1000.0;
    }

    // 2. Round Robin
    {
        RoundRobin rr(cfg.quantum);
        results[1].name = "RR (q=" + intToStr(cfg.quantum) + ")";
        clock_t t0 = std::clock();
        rr.run(input, chart, results[1].metrics, nullptr);
        clock_t t1 = std::clock();
        results[1].elapsedMs = (static_cast<double>(t1 - t0) / CLOCKS_PER_SEC) * 1000.0;
    }

    // 3. SJF (non-preemptive)
    {
        SJF sjf;
        results[2].name = "SJF";
        clock_t t0 = std::clock();
        sjf.run(input, chart, results[2].metrics, nullptr);
        clock_t t1 = std::clock();
        results[2].elapsedMs = (static_cast<double>(t1 - t0) / CLOCKS_PER_SEC) * 1000.0;
    }

    // 4. Priority with aging
    {
        PriorityScheduler pri(true, cfg.agingInterval, cfg.agingStep);
        results[3].name = "Priority(Aging)";
        clock_t t0 = std::clock();
        pri.run(input, chart, results[3].metrics, nullptr);
        clock_t t1 = std::clock();
        results[3].elapsedMs = (static_cast<double>(t1 - t0) / CLOCKS_PER_SEC) * 1000.0;
    }

    // 5. MLFQ
    {
        MLFQ mlfq;
        mlfq.configure(cfg.mlfqLevels, cfg.mlfqQuanta, cfg.mlfqBoost);
        results[4].name = "MLFQ (" + intToStr(cfg.mlfqLevels) + " lvls)";
        clock_t t0 = std::clock();
        mlfq.run(input, chart, results[4].metrics, nullptr);
        clock_t t1 = std::clock();
        results[4].elapsedMs = (static_cast<double>(t1 - t0) / CLOCKS_PER_SEC) * 1000.0;
    }

    out << "\n===== Algorithm Comparison (n = " << input.size() << " processes) =====";
    printTable(results, NUM_ALGOS, out);
    printWaitingBarChart(results, NUM_ALGOS, out);

    if (logResults) {
        for (int i = 0; i < NUM_ALGOS; i++) {
            FileIO::appendResultsLog(logPath, "COMPARE:" + results[i].name, results[i].metrics);
        }
    }
}

// Sweeps Round Robin over q = {1, 2, 4, 8, 16, 32, 64}. Time: O(7 * totalBurst), Space: O(n)
void ComparisonTable::runQuantumSweep(const SimSnapshot& input, std::ostream& out) {
    if (input.isEmpty()) {
        out << "(No processes loaded. Add or load processes first.)\n";
        return;
    }

    const int NUM_Q = 7;
    int quanta[NUM_Q] = {1, 2, 4, 8, 16, 32, 64};
    AlgoResult results[NUM_Q];
    GanttChart chart;

    for (int i = 0; i < NUM_Q; i++) {
        RoundRobin rr(quanta[i]);
        results[i].name = "RR q=" + intToStr(quanta[i]);
        clock_t t0 = std::clock();
        rr.run(input, chart, results[i].metrics, nullptr);
        clock_t t1 = std::clock();
        results[i].elapsedMs = (static_cast<double>(t1 - t0) / CLOCKS_PER_SEC) * 1000.0;
    }

    out << "\n===== Round Robin Quantum Sweep (n = " << input.size() << " processes) =====";
    printTable(results, NUM_Q, out);
    printWaitingBarChart(results, NUM_Q, out);
}
