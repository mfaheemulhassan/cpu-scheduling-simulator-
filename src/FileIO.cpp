// File: src/FileIO.cpp
// Purpose: Implementation of flexible CSV loader, persistence, config I/O, log, and report export
// Owner: Muhammad Faheem ul Hassan

#include "FileIO.h"
#include <fstream>
#include <ctime>
#include <cstdlib>

// Initializes default simulation configuration. Time: O(1), Space: O(1)
SimConfig::SimConfig()
    : quantum(4), agingInterval(5), agingStep(1), mlfqLevels(3), mlfqBoost(20) {
    mlfqQuanta[0] = 4;
    mlfqQuanta[1] = 8;
    mlfqQuanta[2] = INF;
    mlfqQuanta[3] = INF;
    mlfqQuanta[4] = INF;
}

// Trims spaces, tabs, and CR/LF from both ends. Time: O(len), Space: O(len)
std::string FileIO::trim(const std::string& s) {
    int start = 0;
    int end = static_cast<int>(s.length()) - 1;
    while (start <= end &&
           (s[start] == ' ' || s[start] == '\t' || s[start] == '\r' || s[start] == '\n')) {
        start++;
    }
    while (end >= start &&
           (s[end] == ' ' || s[end] == '\t' || s[end] == '\r' || s[end] == '\n')) {
        end--;
    }
    if (start > end) {
        return "";
    }
    return s.substr(static_cast<std::size_t>(start), static_cast<std::size_t>(end - start + 1));
}

// Converts ASCII uppercase to lowercase. Time: O(len), Space: O(len)
std::string FileIO::toLower(const std::string& s) {
    std::string result = s;
    for (std::size_t i = 0; i < result.length(); i++) {
        if (result[i] >= 'A' && result[i] <= 'Z') {
            result[i] = static_cast<char>(result[i] - 'A' + 'a');
        }
    }
    return result;
}

// Validates optional sign + digits + 32-bit int bounds before converting (never throws).
// Time: O(len), Space: O(1)
bool FileIO::parseIntStrict(const std::string& raw, int& out) {
    std::string s = trim(raw);
    if (s.empty()) {
        return false;
    }
    std::size_t i = 0;
    bool negative = false;
    if (s[0] == '-' || s[0] == '+') {
        negative = (s[0] == '-');
        i = 1;
    }
    if (i >= s.length()) {
        return false;
    }
    long long acc = 0;
    const long long maxVal = 2147483647LL;
    const long long minAbsVal = 2147483648LL;
    for (; i < s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
        int digit = s[i] - '0';
        acc = acc * 10 + digit;
        if (!negative && acc > maxVal) {
            return false;
        }
        if (negative && acc > minAbsVal) {
            return false;
        }
    }
    out = negative ? static_cast<int>(-acc) : static_cast<int>(acc);
    return true;
}

// Helper: detects delimiter used in a line (comma, semicolon, tab, or space).
// Time: O(len), Space: O(1)
static char detectDelimiter(const std::string& line) {
    for (std::size_t i = 0; i < line.length(); i++) {
        if (line[i] == ',') return ',';
        if (line[i] == ';') return ';';
        if (line[i] == '\t') return '\t';
    }
    return ' ';
}

// Helper: splits line into up to maxFields tokens using delim (' ' collapses runs of whitespace).
// Time: O(len), Space: O(len)
static int splitLine(const std::string& line, char delim, std::string fields[], int maxFields) {
    int count = 0;
    std::size_t len = line.length();
    std::size_t i = 0;

    if (delim == ' ') {
        while (i < len && count < maxFields) {
            while (i < len && (line[i] == ' ' || line[i] == '\t' || line[i] == '\r')) {
                i++;
            }
            if (i >= len) break;
            std::size_t start = i;
            while (i < len && line[i] != ' ' && line[i] != '\t' && line[i] != '\r') {
                i++;
            }
            fields[count++] = line.substr(start, i - start);
        }
        return count;
    }

    while (count < maxFields) {
        std::size_t pos = line.find(delim, i);
        if (pos == std::string::npos) {
            fields[count++] = FileIO::trim(line.substr(i));
            break;
        }
        fields[count++] = FileIO::trim(line.substr(i, pos - i));
        i = pos + 1;
    }
    return count;
}

// Helper: maps a lowercased header token to a column role: 0=pid, 1=name, 2=arrival, 3=burst, 4=priority, -1=unknown
static int classifyHeader(const std::string& rawToken) {
    std::string tok = FileIO::toLower(FileIO::trim(rawToken));
    if (tok == "pid" || tok == "id" || tok == "process_id" || tok == "proc_id") return 0;
    if (tok == "name" || tok == "process" || tok == "process_name" || tok == "label") return 1;
    if (tok == "arrival" || tok == "arrival_time" || tok == "at" || tok == "arr") return 2;
    if (tok == "burst" || tok == "burst_time" || tok == "bt" || tok == "duration") return 3;
    if (tok == "priority" || tok == "pri" || tok == "prio") return 4;
    return -1;
}

// Loads processes from flexible CSV file. Time: O(rows * len), Space: O(rows)
bool FileIO::loadCSV(const std::string& path,
                     ProcessTable& table,
                     HashTable& hash,
                     bool printReport,
                     int* loadedOut,
                     int* skippedOut) {
    std::ifstream file(path.c_str());
    if (!file.is_open()) {
        if (printReport) {
            std::cout << "[Error] Could not open file: " << path << "\n";
        }
        return false;
    }

    const int MAX_FIELDS = 16;
    const int MAX_PRINTED_ERRORS = 20;
    std::string fields[MAX_FIELDS];

    int colPid = -1;
    int colName = -1;
    int colArrival = -1;
    int colBurst = -1;
    int colPriority = -1;
    bool hasHeader = false;
    bool firstNonBlankSeen = false;
    char delim = ',';

    int lineNum = 0;
    int loaded = 0;
    int skipped = 0;
    int duplicates = 0;
    int printedErrors = 0;

    std::string line;
    while (std::getline(file, line)) {
        lineNum++;
        // Strip Windows '\r' and surrounding whitespace
        std::string trimmed = trim(line);
        if (trimmed.empty()) {
            continue;
        }
        // Allow '#' comment lines
        if (trimmed[0] == '#') {
            continue;
        }

        if (!firstNonBlankSeen) {
            firstNonBlankSeen = true;
            delim = detectDelimiter(trimmed);
            int nFields = splitLine(trimmed, delim, fields, MAX_FIELDS);

            // Detect header row by checking if recognized header aliases appear
            int recognized = 0;
            for (int c = 0; c < nFields; c++) {
                int role = classifyHeader(fields[c]);
                if (role != -1) recognized++;
            }

            if (recognized >= 2) {
                hasHeader = true;
                for (int c = 0; c < nFields; c++) {
                    int role = classifyHeader(fields[c]);
                    if (role == 0) colPid = c;
                    else if (role == 1) colName = c;
                    else if (role == 2) colArrival = c;
                    else if (role == 3) colBurst = c;
                    else if (role == 4) colPriority = c;
                }
                if (colPid == -1 || colArrival == -1 || colBurst == -1) {
                    if (printReport) {
                        std::cout << "[Error] Header line " << lineNum
                                  << " is missing required column(s) (pid, arrival, burst).\n";
                    }
                    file.close();
                    return false;
                }
                continue;
            }
        }

        char rowDelim = hasHeader ? delim : detectDelimiter(trimmed);
        int nFields = splitLine(trimmed, rowDelim, fields, MAX_FIELDS);

        int pid = 0;
        int arrival = 0;
        int burst = 0;
        int priority = 0;
        std::string name;

        bool rowValid = true;
        std::string reason;

        if (hasHeader) {
            if (colPid >= nFields || !parseIntStrict(fields[colPid], pid)) {
                rowValid = false;
                reason = "invalid or missing PID";
            } else if (colArrival >= nFields || !parseIntStrict(fields[colArrival], arrival)) {
                rowValid = false;
                reason = "invalid or missing arrival";
            } else if (colBurst >= nFields || !parseIntStrict(fields[colBurst], burst)) {
                rowValid = false;
                reason = "invalid or missing burst";
            }
            if (rowValid && colPriority != -1 && colPriority < nFields && !trim(fields[colPriority]).empty()) {
                if (!parseIntStrict(fields[colPriority], priority)) {
                    rowValid = false;
                    reason = "invalid priority";
                }
            }
            if (rowValid && colName != -1 && colName < nFields && !trim(fields[colName]).empty()) {
                name = trim(fields[colName]);
            }
        } else {
            // Headerless row: support (pid,name,arrival,burst[,priority]) OR (pid,arrival,burst[,priority])
            if (nFields < 3) {
                rowValid = false;
                reason = "too few columns (need at least pid, arrival, burst)";
            } else {
                int testInt = 0;
                bool secondIsInt = parseIntStrict(fields[1], testInt);
                if (!parseIntStrict(fields[0], pid)) {
                    rowValid = false;
                    reason = "invalid PID";
                } else if (!secondIsInt && nFields >= 4) {
                    name = fields[1];
                    if (!parseIntStrict(fields[2], arrival)) {
                        rowValid = false;
                        reason = "invalid arrival";
                    } else if (!parseIntStrict(fields[3], burst)) {
                        rowValid = false;
                        reason = "invalid burst";
                    } else if (nFields >= 5 && !fields[4].empty()) {
                        if (!parseIntStrict(fields[4], priority)) {
                            rowValid = false;
                            reason = "invalid priority";
                        }
                    }
                } else if (secondIsInt) {
                    arrival = testInt;
                    if (!parseIntStrict(fields[2], burst)) {
                        rowValid = false;
                        reason = "invalid burst";
                    } else if (nFields >= 4 && !fields[3].empty()) {
                        if (!parseIntStrict(fields[3], priority)) {
                            rowValid = false;
                            reason = "invalid priority";
                        }
                    }
                } else {
                    rowValid = false;
                    reason = "malformed row";
                }
            }
        }

        if (rowValid && pid <= 0) {
            rowValid = false;
            reason = "PID must be positive";
        }
        if (rowValid && arrival < 0) {
            rowValid = false;
            reason = "negative arrival time";
        }
        if (rowValid && burst <= 0) {
            rowValid = false;
            reason = "burst time must be positive";
        }
        if (rowValid && hash.search(pid) != nullptr) {
            rowValid = false;
            duplicates++;
            reason = "duplicate PID " + intToStr(pid);
        }

        if (!rowValid) {
            skipped++;
            if (printReport && printedErrors < MAX_PRINTED_ERRORS) {
                std::cout << "  [Line " << lineNum << "] skipped: " << reason << "\n";
                printedErrors++;
            }
            continue;
        }

        if (name.empty()) {
            name = "P" + intToStr(pid);
        }

        Process proc;
        proc.pid = pid;
        proc.name = name;
        proc.arrival = arrival;
        proc.burst = burst;
        proc.priority = priority;

        ProcessNode* node = table.insertAtTail(proc);
        hash.insert(proc.pid, node);
        loaded++;
    }

    file.close();
    if (loadedOut != nullptr) *loadedOut = loaded;
    if (skippedOut != nullptr) *skippedOut = skipped;

    if (printReport) {
        if (skipped > MAX_PRINTED_ERRORS) {
            std::cout << "  ... (" << (skipped - MAX_PRINTED_ERRORS) << " additional skipped lines suppressed)\n";
        }
        std::cout << "Loaded " << loaded << " process(es) from " << path;
        if (skipped > 0) {
            std::cout << " (skipped " << skipped << ", duplicates " << duplicates << ")";
        }
        std::cout << ".\n";
    }
    return true;
}

// Saves ProcessTable as clean CSV. Time: O(n), Space: O(1)
bool FileIO::saveProcessTable(const std::string& path, const ProcessTable& table) {
    std::ofstream file(path.c_str());
    if (!file.is_open()) {
        return false;
    }
    file << "pid,name,arrival,burst,priority\n";
    ProcessNode* curr = table.getHead();
    while (curr != nullptr) {
        file << curr->data.pid << ","
             << curr->data.name << ","
             << curr->data.arrival << ","
             << curr->data.burst << ","
             << curr->data.priority << "\n";
        curr = curr->next;
    }
    file.close();
    return true;
}

// Loads key=value config; falls back to defaults with warning if missing or corrupt.
// Time: O(lines), Space: O(1)
bool FileIO::loadConfig(const std::string& path, SimConfig& cfg, std::ostream& out) {
    cfg = SimConfig();
    std::ifstream file(path.c_str());
    if (!file.is_open()) {
        out << "[Config] " << path << " not found; using default parameters.\n";
        return false;
    }

    bool corrupt = false;
    std::string line;
    while (std::getline(file, line)) {
        std::string t = trim(line);
        if (t.empty() || t[0] == '#') continue;
        std::size_t eq = t.find('=');
        if (eq == std::string::npos) {
            corrupt = true;
            continue;
        }
        std::string key = toLower(trim(t.substr(0, eq)));
        std::string valStr = trim(t.substr(eq + 1));
        int val = 0;

        if (key == "quantum") {
            if (!parseIntStrict(valStr, val) || val < 1) corrupt = true;
            else cfg.quantum = val;
        } else if (key == "aging_interval") {
            if (!parseIntStrict(valStr, val) || val < 1) corrupt = true;
            else cfg.agingInterval = val;
        } else if (key == "aging_step") {
            if (!parseIntStrict(valStr, val) || val < 1) corrupt = true;
            else cfg.agingStep = val;
        } else if (key == "mlfq_levels") {
            if (!parseIntStrict(valStr, val) || val < 1 || val > SimConfig::MAX_MLFQ_LEVELS) corrupt = true;
            else cfg.mlfqLevels = val;
        } else if (key == "mlfq_boost") {
            if (!parseIntStrict(valStr, val) || val < 0) corrupt = true;
            else cfg.mlfqBoost = val;
        } else if (key == "mlfq_q0" || key == "mlfq_q1" || key == "mlfq_q2" ||
                   key == "mlfq_q3" || key == "mlfq_q4") {
            int idx = key[6] - '0';
            if (!parseIntStrict(valStr, val) || val < 0) corrupt = true;
            else cfg.mlfqQuanta[idx] = (val == 0 || val >= INF) ? INF : val;
        } else {
            corrupt = true;
        }
    }
    file.close();

    if (corrupt) {
        out << "[Config] " << path << " contained invalid entries; invalid fields reverted to defaults.\n";
    }
    return !corrupt;
}

// Saves config to key=value text file. Time: O(levels), Space: O(1)
bool FileIO::saveConfig(const std::string& path, const SimConfig& cfg) {
    std::ofstream file(path.c_str());
    if (!file.is_open()) {
        return false;
    }
    file << "# P19 CPU Scheduling Simulator Configuration\n";
    file << "quantum=" << cfg.quantum << "\n";
    file << "aging_interval=" << cfg.agingInterval << "\n";
    file << "aging_step=" << cfg.agingStep << "\n";
    file << "mlfq_levels=" << cfg.mlfqLevels << "\n";
    for (int i = 0; i < SimConfig::MAX_MLFQ_LEVELS; i++) {
        int q = (cfg.mlfqQuanta[i] >= INF) ? 0 : cfg.mlfqQuanta[i];
        file << "mlfq_q" << i << "=" << q << "\n";
    }
    file << "mlfq_boost=" << cfg.mlfqBoost << "\n";
    file.close();
    return true;
}

// Appends timestamped summary line to results log. Time: O(1), Space: O(1)
bool FileIO::appendResultsLog(const std::string& path,
                              const std::string& algoName,
                              const Metrics& m) {
    std::ofstream file(path.c_str(), std::ios::app);
    if (!file.is_open()) {
        return false;
    }
    std::time_t now = std::time(nullptr);
    std::tm* lt = std::localtime(&now);
    std::string stamp = "unknown-time";
    if (lt != nullptr) {
        int yr = lt->tm_year + 1900;
        int mo = lt->tm_mon + 1;
        int dy = lt->tm_mday;
        int hr = lt->tm_hour;
        int mn = lt->tm_min;
        int sc = lt->tm_sec;
        stamp = intToStr(yr) + "-" + (mo < 10 ? "0" : "") + intToStr(mo) + "-" +
                (dy < 10 ? "0" : "") + intToStr(dy) + " " +
                (hr < 10 ? "0" : "") + intToStr(hr) + ":" +
                (mn < 10 ? "0" : "") + intToStr(mn) + ":" +
                (sc < 10 ? "0" : "") + intToStr(sc);
    }

    file << "[" << stamp << "] " << algoName
         << " | n=" << m.processCount
         << " | avgWt=";
    printFixed(file, m.avgWaiting, 2, 0);
    file << " | avgTAT=";
    printFixed(file, m.avgTurnaround, 2, 0);
    file << " | avgRsp=";
    printFixed(file, m.avgResponse, 2, 0);
    file << " | util=";
    printFixed(file, m.cpuUtilization, 2, 0);
    file << "% | thr=";
    printFixed(file, m.throughput, 4, 0);
    file << " | CS=" << m.contextSwitches
         << " | maxWt=" << m.maxWaiting << "\n";
    file.close();
    return true;
}

// Prints saved results history log. Time: O(lines), Space: O(1)
bool FileIO::viewResultsLog(const std::string& path, std::ostream& out) {
    std::ifstream file(path.c_str());
    if (!file.is_open()) {
        out << "(No results history found at " << path << " yet.)\n";
        return false;
    }
    out << "\n===== Results History (" << path << ") =====\n";
    std::string line;
    int count = 0;
    while (std::getline(file, line)) {
        out << line << "\n";
        count++;
    }
    if (count == 0) {
        out << "(Log file is empty.)\n";
    }
    file.close();
    return true;
}

// Exports complete Gantt chart, metrics, and per-process table to file. Time: O(n + k), Space: O(1)
bool FileIO::exportReport(const std::string& path,
                          const std::string& title,
                          const GanttChart& chart,
                          const Metrics& m,
                          const SimSnapshot& snap) {
    std::ofstream file(path.c_str());
    if (!file.is_open()) {
        return false;
    }
    file << "===== P19 CPU Scheduling Report: " << title << " =====\n\n";
    m.print(title, file);
    file << "\nPer-Process Breakdown:\n";
    Metrics::printProcessTable(snap, file);
    file << "\nGantt Chart (" << chart.size() << " slices):\n";
    chart.print(file);
    file << "\nAll Slices:\n";
    for (int i = 0; i < chart.size(); i++) {
        const GanttSlice& s = chart.getSlice(i);
        file << "  [" << (s.pid == -1 ? std::string("IDLE") : "P" + intToStr(s.pid))
             << "] " << s.start << " -> " << s.end << "\n";
    }
    file.close();
    return true;
}
