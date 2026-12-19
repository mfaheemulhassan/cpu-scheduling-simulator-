// File: src/main.cpp
// Purpose: Interactive CLI menu for P19 CPU Scheduling Simulator (CS 216L, Air University)
// Owner: Muhammad Faheem ul Hassan

#include <iostream>
#include <string>
#include <ctime>

#include "Common.h"
#include "Process.h"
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
#include "WorkloadGenerator.h"
#include "ComparisonTable.h"
#include "UndoStack.h"

static const std::string PROCESS_FILE = "data/process_table.csv";
static const std::string CONFIG_FILE  = "data/config.txt";
static const std::string LOG_FILE     = "data/results_log.txt";

// Reads one line from stdin safely. Returns false on EOF. Time: O(len), Space: O(len)
static bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    std::cout.flush();
    if (!std::getline(std::cin, out)) {
        return false;
    }
    out = FileIO::trim(out);
    return true;
}

// Re-prompts until the user enters a valid integer in [minVal, maxVal]. Returns false on EOF.
// Time: O(attempts), Space: O(len)
static bool readIntInRange(const std::string& prompt, int minVal, int maxVal, int& out) {
    std::string line;
    while (true) {
        if (!readLine(prompt, line)) {
            return false;
        }
        int val = 0;
        if (FileIO::parseIntStrict(line, val) && val >= minVal && val <= maxVal) {
            out = val;
            return true;
        }
        std::cout << "  Invalid input. Enter an integer between "
                  << minVal << " and " << maxVal << ".\n";
    }
}

// Prints process table (first 40 rows if huge). Time: O(min(n, 40)), Space: O(1)
static void displayProcesses(const ProcessTable& table) {
    int n = table.size();
    if (n == 0) {
        std::cout << "(Process table is empty.)\n";
        return;
    }
    std::cout << "\n===== Process Table (" << n << " process(es)) =====\n";
    std::cout << "  PID   Name           Arr   Bst   Pri\n";
    std::cout << "  ------------------------------------\n";
    ProcessNode* curr = table.getHead();
    int shown = 0;
    while (curr != nullptr && shown < 40) {
        std::cout << "  ";
        printIntWidth(std::cout, curr->data.pid, 4);
        std::cout << "  " << padRight(curr->data.name, 13) << " ";
        printIntWidth(std::cout, curr->data.arrival, 4);
        std::cout << "  ";
        printIntWidth(std::cout, curr->data.burst, 4);
        std::cout << "  ";
        printIntWidth(std::cout, curr->data.priority, 4);
        std::cout << "\n";
        curr = curr->next;
        shown++;
    }
    if (n > 40) {
        std::cout << "  ... (" << (n - 40) << " more processes not shown)\n";
    }
}

// Prints current simulation parameters. Time: O(levels), Space: O(1)
static void printConfig(const SimConfig& cfg) {
    std::cout << "\nCurrent Parameters:\n";
    std::cout << "  RR Quantum      : " << cfg.quantum << "\n";
    std::cout << "  Aging Interval  : " << cfg.agingInterval << "\n";
    std::cout << "  Aging Step      : " << cfg.agingStep << "\n";
    std::cout << "  MLFQ Levels     : " << cfg.mlfqLevels << "\n";
    for (int i = 0; i < cfg.mlfqLevels; i++) {
        std::cout << "    Q" << i << " quantum    : ";
        if (cfg.mlfqQuanta[i] >= INF) std::cout << "FCFS\n";
        else std::cout << cfg.mlfqQuanta[i] << "\n";
    }
    std::cout << "  MLFQ Boost      : " << cfg.mlfqBoost
              << (cfg.mlfqBoost == 0 ? " (disabled)\n" : " ticks\n");
}

// Prints main menu. Time: O(1), Space: O(1)
static void printMenu(int procCount, int undoCount) {
    std::cout << "\n=============================================\n";
    std::cout << "  P19 CPU Scheduling Simulator (CS 216L)\n";
    std::cout << "  Loaded: " << procCount << " process(es) | Undo stack: " << undoCount << "\n";
    std::cout << "=============================================\n";
    std::cout << "  1. Load CSV file\n";
    std::cout << "  2. Generate synthetic workload\n";
    std::cout << "  3. Add process\n";
    std::cout << "  4. Remove process (by PID)\n";
    std::cout << "  5. Update process (by PID)\n";
    std::cout << "  6. Search process (by PID - O(1) hash)\n";
    std::cout << "  7. Display processes\n";
    std::cout << "  8. Clear all processes\n";
    std::cout << "  9. Run FCFS\n";
    std::cout << " 10. Run Round Robin\n";
    std::cout << " 11. Run SJF (non-preemptive)\n";
    std::cout << " 12. Run Priority (with aging)\n";
    std::cout << " 13. Run MLFQ\n";
    std::cout << " 14. Run ALL & Comparison Table\n";
    std::cout << " 15. Round Robin Quantum Sweep\n";
    std::cout << " 16. Starvation Demo (no aging vs aging)\n";
    std::cout << " 17. Change parameters\n";
    std::cout << " 18. Hash Table statistics\n";
    std::cout << " 19. View results history\n";
    std::cout << " 20. Export last Gantt & results to file\n";
    std::cout << " 21. Undo last add/remove action\n";
    std::cout << "  0. Exit (save & cleanup)\n";
    std::cout << "---------------------------------------------\n";
}

// Helper: prints simulation results for a single run and logs them.
static void finishSingleRun(const std::string& algoName,
                            const GanttChart& chart,
                            const Metrics& metrics,
                            const SimSnapshot& resultSnap,
                            double elapsedMs) {
    std::cout << "\n";
    metrics.print(algoName);
    std::cout << "  Runtime          : ";
    printFixed(std::cout, elapsedMs, 2, 0);
    std::cout << " ms\n\n";
    std::cout << "Gantt Chart:\n";
    chart.print();
    if (resultSnap.size() <= 40) {
        std::cout << "\nPer-Process Breakdown:\n";
        Metrics::printProcessTable(resultSnap);
    } else {
        std::cout << "\n(Per-process table omitted for " << resultSnap.size()
                  << " processes; use option 20 to export full report.)\n";
    }
    FileIO::appendResultsLog(LOG_FILE, algoName, metrics);
}

int main() {
    ProcessTable table;
    HashTable hash(11);
    UndoStack undoStack;
    SimConfig cfg;

    // Cache of last single-algorithm run for option 20 (Export)
    bool hasLastRun = false;
    std::string lastAlgoName;
    GanttChart lastChart;
    Metrics lastMetrics;
    SimSnapshot lastResultSnap;

    std::cout << "Starting P19 CPU Scheduling Simulator...\n";
    FileIO::loadConfig(CONFIG_FILE, cfg, std::cout);

    // Auto-load persisted process table if present (silent fail if first launch)
    int startupLoaded = 0;
    if (FileIO::loadCSV(PROCESS_FILE, table, hash, false, &startupLoaded, nullptr)) {
        std::cout << "[Persistence] Auto-loaded " << startupLoaded
                  << " process(es) from " << PROCESS_FILE << ".\n";
    }

    while (true) {
        printMenu(table.size(), undoStack.size());
        int choice = -1;
        if (!readIntInRange("Select option (0-21): ", 0, 21, choice)) {
            std::cout << "\nEOF received. Saving state and exiting...\n";
            break;
        }

        if (choice == 0) {
            FileIO::saveProcessTable(PROCESS_FILE, table);
            FileIO::saveConfig(CONFIG_FILE, cfg);
            std::cout << "Saved state to " << PROCESS_FILE << " and " << CONFIG_FILE << ". Goodbye!\n";
            break;
        }

        if (choice == 1) {
            std::string path;
            if (!readLine("CSV file path (e.g. data/processes_1000.csv): ", path)) break;
            if (path.empty()) {
                std::cout << "  Cancelled (empty path).\n";
                continue;
            }
            int mode = 1;
            if (table.size() > 0) {
                if (!readIntInRange("1=Replace current table, 2=Append to current table: ", 1, 2, mode)) break;
            }
            if (mode == 1 && table.size() > 0) {
                hash.clear();
                table.clear();
                undoStack.clear();
            }
            FileIO::loadCSV(path, table, hash, true);
            FileIO::saveProcessTable(PROCESS_FILE, table);
        } else if (choice == 2) {
            int count = 0;
            int scenario = 1;
            int seed = 42;
            if (!readIntInRange("Number of processes (1-50000): ", 1, 50000, count)) break;
            std::cout << "  Scenarios: 1=Uniform, 2=CPU-Bound, 3=Interactive, 4=Bursty, 5=Starvation-Prone\n";
            if (!readIntInRange("Scenario (1-5): ", 1, 5, scenario)) break;
            if (!readIntInRange("Seed (1-1000000): ", 1, 1000000, seed)) break;

            int gen = WorkloadGenerator::generate(count, scenario, static_cast<unsigned int>(seed), table, hash, true);
            undoStack.clear();
            std::cout << "Generated " << gen << " process(es) ("
                      << WorkloadGenerator::scenarioName(scenario)
                      << ", seed=" << seed << ").\n";
            FileIO::saveProcessTable(PROCESS_FILE, table);
        } else if (choice == 3) {
            Process p;
            if (!readIntInRange("PID (1-2000000000): ", 1, 2000000000, p.pid)) break;
            if (hash.search(p.pid) != nullptr) {
                std::cout << "  [Rejected] Duplicate PID " << p.pid << " already exists.\n";
                continue;
            }
            if (!readLine("Name (blank for default P<pid>): ", p.name)) break;
            if (p.name.empty()) {
                p.name = "P" + intToStr(p.pid);
            }
            if (!readIntInRange("Arrival time (>= 0): ", 0, 2000000000, p.arrival)) break;
            if (!readIntInRange("Burst time (>= 1): ", 1, 2000000000, p.burst)) break;
            if (!readIntInRange("Priority (0=highest .. 100): ", 0, 100, p.priority)) break;

            ProcessNode* node = table.insertAtTail(p);
            hash.insert(p.pid, node);
            undoStack.push(UNDO_ADD, p);
            FileIO::saveProcessTable(PROCESS_FILE, table);
            std::cout << "Added PID " << p.pid << " (" << p.name << ").\n";
        } else if (choice == 4) {
            int pid = 0;
            if (!readIntInRange("PID to remove: ", 1, 2000000000, pid)) break;
            ProcessNode* found = hash.search(pid);
            if (found == nullptr) {
                std::cout << "  PID " << pid << " not found.\n";
                continue;
            }
            Process removedCopy = found->data;
            // Mandatory rule: remove PID from HashTable BEFORE deleting its ProcessTable node
            hash.remove(pid);
            table.deleteByPid(pid);
            undoStack.push(UNDO_REMOVE, removedCopy);
            FileIO::saveProcessTable(PROCESS_FILE, table);
            std::cout << "Removed PID " << pid << ".\n";
        } else if (choice == 5) {
            int pid = 0;
            if (!readIntInRange("PID to update: ", 1, 2000000000, pid)) break;
            ProcessNode* found = hash.search(pid);
            if (found == nullptr) {
                std::cout << "  PID " << pid << " not found.\n";
                continue;
            }
            std::cout << "  Current: name=" << found->data.name
                      << ", arrival=" << found->data.arrival
                      << ", burst=" << found->data.burst
                      << ", priority=" << found->data.priority << "\n";
            std::string newName;
            if (!readLine("New name (blank to keep): ", newName)) break;
            if (!newName.empty()) found->data.name = newName;
            if (!readIntInRange("New arrival (>= 0): ", 0, 2000000000, found->data.arrival)) break;
            if (!readIntInRange("New burst (>= 1): ", 1, 2000000000, found->data.burst)) break;
            if (!readIntInRange("New priority (0..100): ", 0, 100, found->data.priority)) break;
            FileIO::saveProcessTable(PROCESS_FILE, table);
            std::cout << "Updated PID " << pid << ".\n";
        } else if (choice == 6) {
            int pid = 0;
            if (!readIntInRange("PID to search: ", 1, 2000000000, pid)) break;
            ProcessNode* found = hash.search(pid);
            if (found == nullptr) {
                std::cout << "  PID " << pid << " not found.\n";
            } else {
                std::cout << "  Found via HashTable: PID=" << found->data.pid
                          << ", Name=" << found->data.name
                          << ", Arrival=" << found->data.arrival
                          << ", Burst=" << found->data.burst
                          << ", Priority=" << found->data.priority << "\n";
            }
        } else if (choice == 7) {
            displayProcesses(table);
        } else if (choice == 8) {
            hash.clear();
            table.clear();
            undoStack.clear();
            FileIO::saveProcessTable(PROCESS_FILE, table);
            std::cout << "Cleared all processes.\n";
        } else if (choice >= 9 && choice <= 13) {
            if (table.isEmpty()) {
                std::cout << "  (Process table is empty. Add or load processes first.)\n";
                continue;
            }
            SimSnapshot snap;
            snap.buildFromTable(table);
            clock_t t0 = std::clock();

            if (choice == 9) {
                FCFS fcfs;
                lastAlgoName = "FCFS";
                fcfs.run(snap, lastChart, lastMetrics, &lastResultSnap);
            } else if (choice == 10) {
                RoundRobin rr(cfg.quantum);
                lastAlgoName = "Round Robin (q=" + intToStr(cfg.quantum) + ")";
                rr.run(snap, lastChart, lastMetrics, &lastResultSnap);
            } else if (choice == 11) {
                SJF sjf;
                lastAlgoName = "SJF (non-preemptive)";
                sjf.run(snap, lastChart, lastMetrics, &lastResultSnap);
            } else if (choice == 12) {
                PriorityScheduler pri(true, cfg.agingInterval, cfg.agingStep);
                lastAlgoName = "Priority (aging " + intToStr(cfg.agingInterval) + "/" + intToStr(cfg.agingStep) + ")";
                pri.run(snap, lastChart, lastMetrics, &lastResultSnap);
            } else {
                MLFQ mlfq;
                mlfq.configure(cfg.mlfqLevels, cfg.mlfqQuanta, cfg.mlfqBoost);
                lastAlgoName = "MLFQ (" + intToStr(cfg.mlfqLevels) + " levels, boost=" + intToStr(cfg.mlfqBoost) + ")";
                mlfq.run(snap, lastChart, lastMetrics, &lastResultSnap);
            }

            clock_t t1 = std::clock();
            double elapsedMs = (static_cast<double>(t1 - t0) / CLOCKS_PER_SEC) * 1000.0;
            hasLastRun = true;
            finishSingleRun(lastAlgoName, lastChart, lastMetrics, lastResultSnap, elapsedMs);
        } else if (choice == 14) {
            if (table.isEmpty()) {
                std::cout << "  (Process table is empty. Add or load processes first.)\n";
                continue;
            }
            SimSnapshot snap;
            snap.buildFromTable(table);
            ComparisonTable::runAll(snap, cfg, std::cout, true, LOG_FILE);
        } else if (choice == 15) {
            if (table.isEmpty()) {
                std::cout << "  (Process table is empty. Add or load processes first.)\n";
                continue;
            }
            SimSnapshot snap;
            snap.buildFromTable(table);
            ComparisonTable::runQuantumSweep(snap, std::cout);
        } else if (choice == 16) {
            std::cout << "\n===== Starvation Demo (P1 low priority=10 vs 12 high-priority arrivals=1) =====\n";
            SimSnapshot demoSnap;
            PriorityScheduler::buildStarvationScenario(demoSnap);
            GanttChart cNoAge, cAge;
            Metrics mNoAge, mAge;
            SimSnapshot outNoAge, outAge;

            PriorityScheduler noAge(false, 3, 3);
            noAge.run(demoSnap, cNoAge, mNoAge, &outNoAge);

            PriorityScheduler withAge(true, 3, 3);
            withAge.run(demoSnap, cAge, mAge, &outAge);

            int waitNoAge = 0, finNoAge = 0, waitAge = 0, finAge = 0;
            for (int i = 0; i < outNoAge.size(); i++) {
                if (outNoAge.get(i).pid == 1) {
                    waitNoAge = outNoAge.get(i).waiting;
                    finNoAge = outNoAge.get(i).finish;
                }
            }
            for (int i = 0; i < outAge.size(); i++) {
                if (outAge.get(i).pid == 1) {
                    waitAge = outAge.get(i).waiting;
                    finAge = outAge.get(i).finish;
                }
            }
            std::cout << "  WITHOUT aging: P1 waited " << waitNoAge << " ticks, finished at t=" << finNoAge << "\n";
            cNoAge.print();
            std::cout << "\n  WITH aging (interval=3, step=3): P1 waited " << waitAge << " ticks, finished at t=" << finAge << "\n";
            cAge.print();
            FileIO::appendResultsLog(LOG_FILE, "StarvationDemo(no-aging)", mNoAge);
            FileIO::appendResultsLog(LOG_FILE, "StarvationDemo(with-aging)", mAge);
        } else if (choice == 17) {
            printConfig(cfg);
            if (!readIntInRange("New RR quantum (>= 1): ", 1, 1000, cfg.quantum)) break;
            if (!readIntInRange("New Aging interval (>= 1): ", 1, 1000, cfg.agingInterval)) break;
            if (!readIntInRange("New Aging step (>= 1): ", 1, 100, cfg.agingStep)) break;
            if (!readIntInRange("New MLFQ levels (1-5): ", 1, 5, cfg.mlfqLevels)) break;
            for (int i = 0; i < cfg.mlfqLevels; i++) {
                int q = 0;
                std::string p = "  Q" + intToStr(i) + " quantum (0 for FCFS): ";
                if (!readIntInRange(p, 0, 1000, q)) {
                    i = cfg.mlfqLevels;
                    break;
                }
                cfg.mlfqQuanta[i] = (q == 0) ? INF : q;
            }
            if (!readIntInRange("New MLFQ boost interval (0 to disable): ", 0, 10000, cfg.mlfqBoost)) break;
            FileIO::saveConfig(CONFIG_FILE, cfg);
            std::cout << "Parameters updated and saved to " << CONFIG_FILE << ".\n";
        } else if (choice == 18) {
            std::cout << "\n===== Hash Table Statistics =====\n";
            std::cout << "  Entries (n)      : " << hash.size() << "\n";
            std::cout << "  Bucket size (m)  : " << hash.getTableSize() << "\n";
            std::cout << "  Load factor      : ";
            printFixed(std::cout, hash.getLoadFactor(), 3, 0);
            std::cout << "\n";
            std::cout << "  Collisions       : " << hash.getCollisionCount() << "\n";
            std::cout << "  Longest chain    : " << hash.getLongestChain() << "\n";
        } else if (choice == 19) {
            FileIO::viewResultsLog(LOG_FILE, std::cout);
        } else if (choice == 20) {
            if (!hasLastRun) {
                std::cout << "  No single-algorithm run cached yet. Run option 9-13 first.\n";
                continue;
            }
            std::string outPath;
            if (!readLine("Export file path (blank for data/last_report.txt): ", outPath)) break;
            if (outPath.empty()) {
                outPath = "data/last_report.txt";
            }
            if (FileIO::exportReport(outPath, lastAlgoName, lastChart, lastMetrics, lastResultSnap)) {
                std::cout << "Exported report to " << outPath << ".\n";
            } else {
                std::cout << "[Error] Could not write to " << outPath << ".\n";
            }
        } else if (choice == 21) {
            UndoEntry entry;
            if (!undoStack.pop(entry)) {
                std::cout << "  Nothing to undo.\n";
                continue;
            }
            if (entry.type == UNDO_ADD) {
                // Rule: remove from HashTable BEFORE deleting ProcessTable node
                if (hash.search(entry.proc.pid) != nullptr) {
                    hash.remove(entry.proc.pid);
                    table.deleteByPid(entry.proc.pid);
                }
                std::cout << "Undid ADD of PID " << entry.proc.pid << ".\n";
            } else {
                if (hash.search(entry.proc.pid) == nullptr) {
                    ProcessNode* node = table.insertAtTail(entry.proc);
                    hash.insert(entry.proc.pid, node);
                }
                std::cout << "Undid REMOVE of PID " << entry.proc.pid << " (restored).\n";
            }
            FileIO::saveProcessTable(PROCESS_FILE, table);
        }
    }

    // Explicit cleanup before exiting (destructors also run automatically)
    hash.clear();
    table.clear();
    undoStack.clear();
    return 0;
}
