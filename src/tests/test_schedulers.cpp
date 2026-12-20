// Scheduler test cases and validation
// Contribution: Project setup and code review
// File: src/tests/test_schedulers.cpp
// Purpose: Hand-worked scheduler tests, idle/tie/expiry checks, aging proof, MLFQ trace, Gantt export
// Owner: Maiz Abbas

#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>
#include <string>

#include "Common.h"
#include "SimSnapshot.h"
#include "GanttChart.h"
#include "Metrics.h"
#include "FCFS.h"
#include "RoundRobin.h"
#include "SJF.h"
#include "PriorityScheduler.h"
#include "MLFQ.h"

// ---- Lightweight leak counter (tests only, no <new> header needed) ----
static long long g_allocCount = 0;
static long long g_freeCount = 0;

void* operator new(size_t size) {
    g_allocCount++;
    void* ptr = std::malloc(size == 0 ? 1 : size);
    if (ptr == nullptr) std::abort();
    return ptr;
}
void* operator new[](size_t size) {
    g_allocCount++;
    void* ptr = std::malloc(size == 0 ? 1 : size);
    if (ptr == nullptr) std::abort();
    return ptr;
}
void operator delete(void* ptr) noexcept {
    if (ptr != nullptr) { g_freeCount++; std::free(ptr); }
}
void operator delete[](void* ptr) noexcept {
    if (ptr != nullptr) { g_freeCount++; std::free(ptr); }
}
void operator delete(void* ptr, size_t) noexcept {
    if (ptr != nullptr) { g_freeCount++; std::free(ptr); }
}
void operator delete[](void* ptr, size_t) noexcept {
    if (ptr != nullptr) { g_freeCount++; std::free(ptr); }
}

static int g_passed = 0;
static int g_failed = 0;

static void check(bool condition, const std::string& label) {
    if (condition) {
        g_passed++;
    } else {
        g_failed++;
        std::cout << "[FAIL] " << label << "\n";
    }
}

static bool approxEqual(double a, double b, double eps = 0.01) {
    return std::fabs(a - b) < eps;
}

static const SimProcess* findByPid(const SimSnapshot& snap, int pid) {
    for (int i = 0; i < snap.size(); i++) {
        if (snap.get(i).pid == pid) {
            return &snap.get(i);
        }
    }
    return nullptr;
}

static void printHandVsActual(const std::string& label, double expWt, double expTat,
                              const Metrics& actual) {
    std::cout << "  [" << label << "] Hand avgWt=";
    printFixed(std::cout, expWt, 2, 0);
    std::cout << ", Program avgWt=";
    printFixed(std::cout, actual.avgWaiting, 2, 0);
    std::cout << " | Hand avgTat=";
    printFixed(std::cout, expTat, 2, 0);
    std::cout << ", Program avgTat=";
    printFixed(std::cout, actual.avgTurnaround, 2, 0);
    std::cout << " | CS=" << actual.contextSwitches << "\n";
}

// Hand-worked Example 1: 5 processes, no idle gap
static void testExample1() {
    std::cout << "\n=== Example 1: Hand-Worked 5-Process Workload (No Idle Gap) ===\n";
    SimProcess list[5];
    list[0] = {1, 0, 8, 3, 3, 8, -1, 0, 0, 0, 0, 0, false};
    list[1] = {2, 1, 4, 1, 1, 4, -1, 0, 0, 0, 0, 0, false};
    list[2] = {3, 2, 9, 4, 4, 9, -1, 0, 0, 0, 0, 0, false};
    list[3] = {4, 3, 5, 2, 2, 5, -1, 0, 0, 0, 0, 0, false};
    list[4] = {5, 4, 2, 5, 5, 2, -1, 0, 0, 0, 0, 0, false};

    SimSnapshot snap;
    snap.buildFromArray(list, 5);
    GanttChart chart;
    Metrics m;
    SimSnapshot out;

    // 1. FCFS: P1(0-8), P2(8-12), P3(12-21), P4(21-26), P5(26-28)
    FCFS fcfs;
    fcfs.run(snap, chart, m, &out);
    printHandVsActual("FCFS", 11.40, 17.00, m);
    chart.print();
    check(approxEqual(m.avgWaiting, 11.40), "Ex1 FCFS avgWaiting == 11.40");
    check(approxEqual(m.avgTurnaround, 17.00), "Ex1 FCFS avgTurnaround == 17.00");
    check(m.contextSwitches == 4, "Ex1 FCFS contextSwitches == 4");
    check(approxEqual(m.cpuUtilization, 100.0), "Ex1 FCFS CPU util == 100%");

    // 2. SJF: P1(0-8), P5(8-10), P2(10-14), P4(14-19), P3(19-28)
    SJF sjf;
    sjf.run(snap, chart, m, &out);
    printHandVsActual("SJF", 8.20, 13.80, m);
    chart.print();
    check(approxEqual(m.avgWaiting, 8.20), "Ex1 SJF avgWaiting == 8.20");
    check(approxEqual(m.avgTurnaround, 13.80), "Ex1 SJF avgTurnaround == 13.80");
    check(findByPid(out, 5)->finish == 10 && findByPid(out, 2)->finish == 14,
          "Ex1 SJF exact finish times for P5 and P2");

    // 3. Round Robin q=2
    RoundRobin rr(2);
    rr.run(snap, chart, m, &out);
    printHandVsActual("RR q=2", 13.00, 18.60, m);
    chart.print();
    check(approxEqual(m.avgWaiting, 13.00), "Ex1 RR avgWaiting == 13.00");
    check(approxEqual(m.avgTurnaround, 18.60), "Ex1 RR avgTurnaround == 18.60");
    check(approxEqual(m.avgResponse, 2.80), "Ex1 RR avgResponse == 2.80");
    check(m.contextSwitches == 13, "Ex1 RR contextSwitches == 13 (merged P3 tail slice)");

    // 4. Priority (no aging): P1(0-8), P2(8-12), P4(12-17), P3(17-26), P5(26-28)
    PriorityScheduler pri(false, 5, 1);
    pri.run(snap, chart, m, &out);
    printHandVsActual("Priority(no aging)", 10.60, 16.20, m);
    check(approxEqual(m.avgWaiting, 10.60), "Ex1 Priority avgWaiting == 10.60");
    check(approxEqual(m.avgTurnaround, 16.20), "Ex1 Priority avgTurnaround == 16.20");
}

// Hand-worked Example 2: 5 processes with IDLE gap, simultaneous arrivals, and PID tie-breaks
static void testExample2IdleAndTies() {
    std::cout << "\n=== Example 2: 5-Process Workload (Idle Gap + Simultaneous Arrivals + Ties) ===\n";
    SimProcess list[5];
    list[0] = {10, 2,  4, 2, 2, 4, -1, 0, 0, 0, 0, 0, false};
    list[1] = {3,  2,  4, 2, 2, 4, -1, 0, 0, 0, 0, 0, false};
    list[2] = {7,  12, 6, 1, 1, 6, -1, 0, 0, 0, 0, 0, false};
    list[3] = {2,  12, 3, 3, 3, 3, -1, 0, 0, 0, 0, 0, false};
    list[4] = {5,  14, 3, 1, 1, 3, -1, 0, 0, 0, 0, 0, false};

    SimSnapshot snap;
    snap.buildFromArray(list, 5);
    GanttChart chart;
    Metrics m;
    SimSnapshot out;

    // FCFS: IDLE(0-2), P3(2-6), P10(6-10), IDLE(10-12), P2(12-15), P7(15-21), P5(21-24)
    FCFS fcfs;
    fcfs.run(snap, chart, m, &out);
    printHandVsActual("FCFS", 2.80, 6.80, m);
    chart.print();
    check(approxEqual(m.avgWaiting, 2.80), "Ex2 FCFS avgWaiting == 2.80");
    check(approxEqual(m.avgTurnaround, 6.80), "Ex2 FCFS avgTurnaround == 6.80");
    check(approxEqual(m.cpuUtilization, 90.91), "Ex2 FCFS CPU util == 90.91% (20/22)");
    check(m.contextSwitches == 4, "Ex2 FCFS contextSwitches == 4 (idle not counted)");
    check(chart.getSlice(0).pid == -1 && chart.getSlice(3).pid == -1,
          "Ex2 FCFS records both IDLE slices");

    // SJF: IDLE(0-2), P3(2-6), P10(6-10), IDLE(10-12), P2(12-15), P5(15-18), P7(18-24)
    SJF sjf;
    sjf.run(snap, chart, m, &out);
    printHandVsActual("SJF", 2.20, 6.20, m);
    check(approxEqual(m.avgWaiting, 2.20), "Ex2 SJF avgWaiting == 2.20");
    check(findByPid(out, 3)->start == 2 && findByPid(out, 10)->start == 6,
          "Ex2 SJF tie-break: P3 before P10");
}

// Verify exact RR rule: arrival at exact quantum expiry is admitted BEFORE preempted process re-enqueues
static void testRRBoundaryArrival() {
    std::cout << "\n=== Testing Round Robin Exact Quantum-Expiry Arrival Ordering ===\n";
    SimProcess list[2];
    list[0] = {1, 0, 6, 1, 1, 6, -1, 0, 0, 0, 0, 0, false};
    list[1] = {2, 3, 2, 1, 1, 2, -1, 0, 0, 0, 0, 0, false}; // arrives RIGHT when P1's q=3 expires

    SimSnapshot snap;
    snap.buildFromArray(list, 2);
    GanttChart chart;
    Metrics m;
    SimSnapshot out;

    RoundRobin rr(3);
    rr.run(snap, chart, m, &out);
    chart.print();

    // Expected order: P1(0-3), P2(3-5), P1(5-8)
    check(chart.size() == 3, "RR boundary produces 3 slices");
    check(chart.getSlice(0).pid == 1 && chart.getSlice(1).pid == 2 && chart.getSlice(2).pid == 1,
          "RR admits P2 arriving at t=3 BEFORE re-enqueueing preempted P1");
}

// Starvation proof: P1 waits 36 without aging vs 12 with aging (interval=3, step=3)
static void testPriorityAgingProof() {
    std::cout << "\n=== Testing Priority Aging Proof (Starvation Demo) ===\n";
    SimSnapshot scenario;
    PriorityScheduler::buildStarvationScenario(scenario);

    GanttChart chartNoAge, chartAge;
    Metrics mNoAge, mAge;
    SimSnapshot outNoAge, outAge;

    PriorityScheduler noAging(false, 3, 3);
    noAging.run(scenario, chartNoAge, mNoAge, &outNoAge);

    PriorityScheduler withAging(true, 3, 3);
    withAging.run(scenario, chartAge, mAge, &outAge);

    const SimProcess* p1NoAge = findByPid(outNoAge, 1);
    const SimProcess* p1Age = findByPid(outAge, 1);

    std::cout << "  WITHOUT aging -> P1 start=" << p1NoAge->start
              << ", finish=" << p1NoAge->finish
              << ", waiting=" << p1NoAge->waiting << "\n";
    std::cout << "  WITH aging    -> P1 start=" << p1Age->start
              << ", finish=" << p1Age->finish
              << ", waiting=" << p1Age->waiting << "\n";

    check(p1NoAge->waiting == 36 && p1NoAge->finish == 42,
          "Without aging, low-priority P1 starves until end (wait=36)");
    check(p1Age->waiting == 12 && p1Age->finish == 18,
          "With aging (interval=3, step=3), P1 reaches effPri=0 and runs early (wait=12)");
    check(p1Age->waiting < p1NoAge->waiting,
          "Aging strictly reduces P1 waiting time");
}

// Hand-worked 6-process MLFQ trace (Q0 q=4, Q1 q=8, Q2 FCFS, boost=20)
static void testMLFQHandTrace() {
    std::cout << "\n=== Testing 6-Process MLFQ Hand Trace (Q0=4, Q1=8, Q2=FCFS, boost=20) ===\n";
    SimProcess list[6];
    list[0] = {1, 0,  15, 1, 1, 15, -1, 0, 0, 0, 0, 0, false};
    list[1] = {2, 0,  2,  1, 1, 2,  -1, 0, 0, 0, 0, 0, false};
    list[2] = {3, 3,  6,  1, 1, 6,  -1, 0, 0, 0, 0, 0, false};
    list[3] = {4, 7,  2,  1, 1, 2,  -1, 0, 0, 0, 0, 0, false};
    list[4] = {5, 15, 1,  1, 1, 1,  -1, 0, 0, 0, 0, 0, false};
    list[5] = {6, 20, 3,  1, 1, 3,  -1, 0, 0, 0, 0, 0, false};

    SimSnapshot snap;
    snap.buildFromArray(list, 6);
    GanttChart chart;
    Metrics m;
    SimSnapshot out;

    MLFQ mlfq;
    mlfq.run(snap, chart, m, &out);

    std::cout << "  Hand trace expected finishes: P1=29, P2=6, P3=18, P4=12, P5=16, P6=23\n";
    Metrics::printProcessTable(out);
    printHandVsActual("MLFQ 6-proc", 5.00, 9.83, m);
    chart.print();

    check(findByPid(out, 1)->finish == 29 && findByPid(out, 1)->waiting == 14, "MLFQ P1 fin=29, wt=14");
    check(findByPid(out, 2)->finish == 6  && findByPid(out, 2)->waiting == 4,  "MLFQ P2 fin=6, wt=4");
    check(findByPid(out, 3)->finish == 18 && findByPid(out, 3)->waiting == 9,  "MLFQ P3 fin=18, wt=9");
    check(findByPid(out, 4)->finish == 12 && findByPid(out, 4)->waiting == 3,  "MLFQ P4 fin=12, wt=3");
    check(findByPid(out, 5)->finish == 16 && findByPid(out, 5)->waiting == 0,  "MLFQ P5 fin=16, wt=0");
    check(findByPid(out, 6)->finish == 23 && findByPid(out, 6)->waiting == 0,  "MLFQ P6 fin=23, wt=0");
    check(approxEqual(m.avgWaiting, 5.00), "MLFQ avgWaiting == 5.00");
    check(approxEqual(m.avgResponse, 1.67), "MLFQ avgResponse == 1.67");

    // Verify Q1 -> Q2 demotion with boost disabled
    SimProcess single[1] = {{1, 0, 16, 1, 1, 16, -1, 0, 0, 0, 0, 0, false}};
    SimSnapshot s2;
    s2.buildFromArray(single, 1);
    MLFQ noBoost;
    int qs[3] = {4, 8, INF};
    noBoost.configure(3, qs, 0);
    noBoost.run(s2, chart, m, &out);
    check(findByPid(out, 1)->level == 2 && findByPid(out, 1)->finish == 16,
          "MLFQ demotes long process from Q0 -> Q1 -> Q2 (FCFS)");
}

static void testGanttFeatures() {
    std::cout << "\n=== Testing GanttChart (merge, idle switch rule, >40 truncation, export) ===\n";
    GanttChart gc;
    gc.addSlice(1, 0, 2);
    gc.addSlice(1, 2, 5); // merges with previous -> [0, 5)
    gc.addSlice(-1, 5, 8);
    gc.addSlice(1, 8, 10); // P1 -> IDLE -> P1 is 0 context switches
    check(gc.size() == 3, "Gantt merges contiguous same-PID slices");
    check(gc.countContextSwitches() == 0, "Gantt P1 -> IDLE -> P1 counts 0 switches");
    gc.addSlice(2, 10, 12);
    check(gc.countContextSwitches() == 1, "Gantt P1 -> P2 counts 1 switch");

    // Build 45 alternating slices to verify 40-slice cap + file export
    GanttChart big;
    for (int i = 0; i < 45; i++) {
        big.addSlice((i % 2) + 1, i, i + 1);
    }
    check(big.size() == 45, "Gantt stores 45 distinct alternating slices");
    std::cout << "  Testing truncation at 40 slices:\n";
    big.print();

    std::string exportPath = "gantt_export_test.txt";
    bool exported = big.exportToFile(exportPath);
    check(exported, "Gantt exportToFile succeeds");
    if (exported) {
        std::ifstream fin(exportPath.c_str());
        std::string line;
        int lineCount = 0;
        bool found45 = false;
        while (std::getline(fin, line)) {
            lineCount++;
            if (line.find("44 -> 45") != std::string::npos) {
                found45 = true;
            }
        }
        fin.close();
        check(found45 && lineCount > 45, "Exported Gantt file contains all 45 slices");
    }
}

int main() {
    std::cout << "===== P19 Scheduler Verification Tests =====\n";
    {
        testExample1();
        testExample2IdleAndTies();
        testRRBoundaryArrival();
        testPriorityAgingProof();
        testMLFQHandTrace();
        testGanttFeatures();
    }

    std::cout << "\nSummary: " << g_passed << " passed, " << g_failed << " failed.\n";
    std::cout << "Memory check: allocs=" << g_allocCount
              << ", frees=" << g_freeCount
              << ", leaked=" << (g_allocCount - g_freeCount) << "\n";

    return (g_failed == 0 && g_allocCount == g_freeCount) ? 0 : 1;
}
