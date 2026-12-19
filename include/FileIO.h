// File: include/FileIO.h
// Purpose: Flexible CSV loader, process/config persistence, results log, and report export
// Owner: Muhammad Faheem ul Hassan

#ifndef FILE_IO_H
#define FILE_IO_H

#include <iostream>
#include <string>
#include "Common.h"
#include "ProcessTable.h"
#include "HashTable.h"
#include "SimSnapshot.h"
#include "GanttChart.h"
#include "Metrics.h"

struct SimConfig {
    static const int MAX_MLFQ_LEVELS = 5;
    int quantum;
    int agingInterval;
    int agingStep;
    int mlfqLevels;
    int mlfqQuanta[MAX_MLFQ_LEVELS]; // INF means FCFS
    int mlfqBoost;

    // Initializes defaults: q=4, aging 5/1, MLFQ 3 levels (4, 8, FCFS), boost=20.
    // Time: O(1), Space: O(1)
    SimConfig();
};

class FileIO {
public:
    // Trims leading/trailing whitespace and '\r'. Time: O(len), Space: O(len)
    static std::string trim(const std::string& s);

    // Converts ASCII letters to lowercase. Time: O(len), Space: O(len)
    static std::string toLower(const std::string& s);

    // Strictly parses an integer (no trailing junk, safe range check, never throws).
    // Time: O(len), Space: O(1)
    static bool parseIntStrict(const std::string& s, int& out);

    // Loads processes from a flexible CSV file (optional header, case-insensitive aliases,
    // comma/semicolon/tab/space delimiter, CRLF safe, skips blank/malformed/duplicate lines).
    // Time: O(rows * avgLen), Space: O(rows)
    static bool loadCSV(const std::string& path,
                        ProcessTable& table,
                        HashTable& hash,
                        bool printReport = true,
                        int* loadedOut = nullptr,
                        int* skippedOut = nullptr);

    // Saves current ProcessTable to CSV with header pid,name,arrival,burst,priority.
    // Time: O(n), Space: O(1)
    static bool saveProcessTable(const std::string& path, const ProcessTable& table);

    // Loads simulation config from key=value text file; falls back to defaults on missing/corrupt.
    // Time: O(lines), Space: O(1)
    static bool loadConfig(const std::string& path, SimConfig& cfg, std::ostream& out = std::cout);

    // Saves simulation config to key=value text file. Time: O(levels), Space: O(1)
    static bool saveConfig(const std::string& path, const SimConfig& cfg);

    // Appends a timestamped summary line for a completed simulation run.
    // Time: O(1), Space: O(1)
    static bool appendResultsLog(const std::string& path,
                                 const std::string& algoName,
                                 const Metrics& m);

    // Prints saved results history log to out. Time: O(lines), Space: O(1)
    static bool viewResultsLog(const std::string& path, std::ostream& out = std::cout);

    // Exports Gantt chart, summary metrics, and per-process table to a text file.
    // Time: O(n + k), Space: O(1)
    static bool exportReport(const std::string& path,
                             const std::string& title,
                             const GanttChart& chart,
                             const Metrics& m,
                             const SimSnapshot& snap);
};

#endif
