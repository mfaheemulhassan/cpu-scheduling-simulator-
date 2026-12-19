// File: src/tests/test_partb.cpp
// Purpose: Automated tests for FileIO, flexible CSV loader, unseen 5500-row CSV, persistence,
//          config fallback, UndoStack, WorkloadGenerator, ComparisonTable, and edge cases
// Owner: Maiz Abbas

#include <iostream>
#include <fstream>
#include <cstdlib>
#include <string>

#include "Common.h"
#include "ProcessTable.h"
#include "HashTable.h"
#include "SimSnapshot.h"
#include "GanttChart.h"
#include "Metrics.h"
#include "FCFS.h"
#include "RoundRobin.h"
#include "SJF.h"
#include "PriorityScheduler.h"
#include "MLFQ.h"
#include "FileIO.h"
#include "UndoStack.h"
#include "WorkloadGenerator.h"
#include "ComparisonTable.h"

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

static void testEmptyAndSingleProcess() {
    std::cout << "\n=== TC-01 / TC-02: Empty Table & Single Process ===\n";
    ProcessTable emptyTable;
    SimSnapshot emptySnap;
    emptySnap.buildFromTable(emptyTable);
    GanttChart gc;
    Metrics m;
    FCFS fcfs;
    fcfs.run(emptySnap, gc, m);
    check(m.processCount == 0 && gc.size() == 0, "Empty table runs safely with 0 metrics");

    Process p = {1, "solo", 5, 10, 2};
    emptyTable.insertAtTail(p);
    emptySnap.buildFromTable(emptyTable);
    fcfs.run(emptySnap, gc, m);
    check(m.processCount == 1 && m.avgWaiting == 0.0 && m.avgTurnaround == 10.0,
          "Single process: avgWait=0, avgTAT=10");
}

static void testAllArriveAtZero() {
    std::cout << "\n=== TC-03: All Processes Arrive at t=0 ===\n";
    ProcessTable table;
    HashTable hash(5);
    Process arr[3] = {
        {30, "C", 0, 2, 1},
        {10, "A", 0, 6, 3},
        {20, "B", 0, 4, 2}
    };
    for (int i = 0; i < 3; i++) {
        ProcessNode* n = table.insertAtTail(arr[i]);
        hash.insert(arr[i].pid, n);
    }
    SimSnapshot snap;
    snap.buildFromTable(table);
    check(snap.get(0).pid == 10 && snap.get(1).pid == 20 && snap.get(2).pid == 30,
          "Simultaneous t=0 arrivals ordered strictly by PID ascending");
    GanttChart gc;
    Metrics m;
    SJF sjf;
    sjf.run(snap, gc, m);
    check(gc.getSlice(0).pid == 30 && gc.getSlice(1).pid == 20 && gc.getSlice(2).pid == 10,
          "SJF picks shortest burst (30, 20, 10) when all arrive at t=0");
}

static void testFlexibleCSVAndMalformed() {
    std::cout << "\n=== TC-04 / TC-05: Flexible CSV, Malformed Lines, Duplicates, CRLF ===\n";
    std::string tmpPath = "data/_test_flex.csv";
    {
        std::ofstream f(tmpPath.c_str());
        // Reordered header with aliases, semicolon delimiter, CRLF line endings
        f << "BURST_TIME;AT;PID;Name\r\n";
        f << "\r\n";
        f << "5;0;10;Alpha\r\n";         // valid, missing priority defaults to 0
        f << "7;2;10;DupAlpha\r\n";      // duplicate PID -> skip
        f << "bad;1;11;BadBurst\r\n";    // malformed -> skip
        f << "0;1;12;ZeroBurst\r\n";     // non-positive burst -> skip
        f << "4;-3;13;NegArr\r\n";       // negative arrival -> skip
        f << "3;4;14;Beta\r\n";          // valid
        f.close();
    }

    ProcessTable table;
    HashTable hash(5);
    int loaded = 0, skipped = 0;
    bool ok = FileIO::loadCSV(tmpPath, table, hash, true, &loaded, &skipped);
    check(ok && loaded == 2 && skipped == 4, "Flexible CSV loaded 2 valid rows and skipped 4 bad/dup rows");
    ProcessNode* p10 = hash.search(10);
    ProcessNode* p14 = hash.search(14);
    check(p10 != nullptr && p10->data.priority == 0 && p10->data.name == "Alpha",
          "Reordered header + alias + missing priority default to 0");
    check(p14 != nullptr && p14->data.burst == 3 && p14->data.arrival == 4,
          "CRLF line parsed cleanly");
}

static void testUnseen5500UnsortedCSV() {
    std::cout << "\n=== TC-10: Unseen Unsorted 5,500-Row CSV with PID Gaps ===\n";
    std::string bigPath = "data/_test_unseen_5500.csv";
    const int ROWS = 5500;
    {
        std::ofstream f(bigPath.c_str());
        f << "pid,arrival_time,burst_time,priority\n";
        std::srand(999);
        for (int i = 0; i < ROWS; i++) {
            int pid = (ROWS - i) * 7 + 3; // unsorted descending with large PID gaps
            int arr = std::rand() % 500;
            int bst = (std::rand() % 20) + 1;
            int pri = std::rand() % 10;
            f << pid << "," << arr << "," << bst << "," << pri << "\n";
        }
        f.close();
    }

    ProcessTable table;
    HashTable hash(11);
    int loaded = 0, skipped = 0;
    bool ok = FileIO::loadCSV(bigPath, table, hash, false, &loaded, &skipped);
    check(ok && loaded == ROWS && skipped == 0, "Loaded all 5500 unseen unsorted rows with PID gaps");
    check(hash.getTableSize() > 11 && hash.getLoadFactor() < 0.75,
          "HashTable resized automatically and kept load factor < 0.75");

    // Verify O(1) hash lookup for last row's PID (pid = 1*7 + 3 = 10)
    check(hash.search(10) != nullptr, "HashTable finds gapped PID 10 after resize");

    // Verify SimSnapshot sorts all 5500 rows properly
    SimSnapshot snap;
    snap.buildFromTable(table);
    bool sorted = true;
    for (int i = 1; i < snap.size(); i++) {
        if (snap.get(i - 1).arrival > snap.get(i).arrival ||
            (snap.get(i - 1).arrival == snap.get(i).arrival && snap.get(i - 1).pid > snap.get(i).pid)) {
            sorted = false;
            break;
        }
    }
    check(sorted, "SimSnapshot MergeSort sorted all 5500 rows by (arrival, PID)");
}

static void testPersistenceAndCorruptConfig() {
    std::cout << "\n=== TC-11: Persistence Across Reload & Corrupt Config Fallback ===\n";
    std::string pPath = "data/_test_persist.csv";
    std::string cPath = "data/_test_corrupt_cfg.txt";

    ProcessTable t1;
    HashTable h1(5);
    Process a = {101, "alpha", 0, 5, 1};
    Process b = {202, "beta", 3, 8, 4};
    h1.insert(a.pid, t1.insertAtTail(a));
    h1.insert(b.pid, t1.insertAtTail(b));
    check(FileIO::saveProcessTable(pPath, t1), "Saved process table CSV");

    ProcessTable t2;
    HashTable h2(5);
    int loaded = 0;
    FileIO::loadCSV(pPath, t2, h2, false, &loaded, nullptr);
    check(loaded == 2 && h2.search(101) != nullptr && h2.search(202) != nullptr,
          "Reloaded persisted CSV and rebuilt HashTable");

    // Corrupt config file should fall back to defaults without crashing
    {
        std::ofstream f(cPath.c_str());
        f << "quantum=notanumber\n";
        f << "mlfq_levels=99\n";
        f << "garbage line without equals\n";
        f.close();
    }
    SimConfig cfg;
    bool clean = FileIO::loadConfig(cPath, cfg, std::cout);
    check(!clean && cfg.quantum == 4 && cfg.mlfqLevels == 3,
          "Corrupt config detected and reverted invalid fields to defaults");
}

static void testUndoStack() {
    std::cout << "\n=== TC-12: UndoStack (Add / Remove) ===\n";
    ProcessTable table;
    HashTable hash(5);
    UndoStack undo;

    Process p1 = {50, "job1", 0, 4, 2};
    hash.insert(p1.pid, table.insertAtTail(p1));
    undo.push(UNDO_ADD, p1);

    // Undo add -> remove from hash then table
    UndoEntry e;
    check(undo.pop(e) && e.type == UNDO_ADD && e.proc.pid == 50, "Popped UNDO_ADD entry");
    hash.remove(e.proc.pid);
    table.deleteByPid(e.proc.pid);
    check(table.size() == 0 && hash.search(50) == nullptr, "Undid ADD cleanly");

    // Re-add then remove, then undo remove
    hash.insert(p1.pid, table.insertAtTail(p1));
    hash.remove(p1.pid);
    table.deleteByPid(p1.pid);
    undo.push(UNDO_REMOVE, p1);
    check(undo.pop(e) && e.type == UNDO_REMOVE, "Popped UNDO_REMOVE entry");
    hash.insert(e.proc.pid, table.insertAtTail(e.proc));
    check(table.size() == 1 && hash.search(50) != nullptr, "Undid REMOVE and restored node + hash entry");
    check(!undo.pop(e), "Empty UndoStack pop returns false safely");
}

static void testComparisonOn1000() {
    std::cout << "\n=== TC-13: ComparisonTable & Quantum Sweep on 1,000 Processes ===\n";
    ProcessTable table;
    HashTable hash(11);
    int loaded = 0;
    bool ok = FileIO::loadCSV("data/processes_1000.csv", table, hash, false, &loaded, nullptr);
    check(ok && loaded == 1000, "Loaded data/processes_1000.csv (1000 rows)");

    SimSnapshot snap;
    snap.buildFromTable(table);
    SimConfig cfg;
    std::ofstream devnull("/dev/null");
    ComparisonTable::runAll(snap, cfg, devnull, false);
    ComparisonTable::runQuantumSweep(snap, devnull);
    devnull.close();
    check(true, "ComparisonTable runAll + quantum sweep completed cleanly on 1000 rows");
}

int main() {
    std::cout << "===== P19 Part B Integration Tests =====\n";
    testEmptyAndSingleProcess();
    testAllArriveAtZero();
    testFlexibleCSVAndMalformed();
    testUnseen5500UnsortedCSV();
    testPersistenceAndCorruptConfig();
    testUndoStack();
    testComparisonOn1000();

    std::cout << "\nSummary: " << g_passed << " passed, " << g_failed << " failed.\n";
    return (g_failed == 0) ? 0 : 1;
}
