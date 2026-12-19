// File: src/WorkloadGenerator.cpp
// Purpose: Implementation of seeded synthetic workload generator
// Owner: Maiz Abbas

#include "WorkloadGenerator.h"
#include "Common.h"
#include <cstdlib>
#include <fstream>

// Returns display label for scenario enum. Time: O(1), Space: O(1)
std::string WorkloadGenerator::scenarioName(int scenario) {
    if (scenario == SCENARIO_UNIFORM) return "Uniform";
    if (scenario == SCENARIO_CPU_BOUND) return "CPU-Bound";
    if (scenario == SCENARIO_INTERACTIVE) return "Short-Burst Interactive";
    if (scenario == SCENARIO_BURSTY) return "Bursty Arrivals";
    if (scenario == SCENARIO_STARVATION) return "Starvation-Prone";
    return "Uniform";
}

// Helper: returns random integer in [low, high]. Time: O(1), Space: O(1)
static int randRange(int low, int high) {
    if (high <= low) return low;
    return low + (std::rand() % (high - low + 1));
}

// Builds one synthetic process according to scenario distribution. Time: O(1), Space: O(1)
Process WorkloadGenerator::makeProcess(int index, int scenario) {
    Process p;
    p.pid = index + 1;
    p.name = "W" + intToStr(p.pid);

    if (scenario == SCENARIO_CPU_BOUND) {
        p.arrival = randRange(0, index * 3 + 10);
        p.burst = randRange(15, 60);
        p.priority = randRange(1, 10);
    } else if (scenario == SCENARIO_INTERACTIVE) {
        p.arrival = randRange(0, index * 2 + 5);
        p.burst = randRange(1, 6);
        p.priority = randRange(0, 5);
    } else if (scenario == SCENARIO_BURSTY) {
        // Clusters arrivals in waves separated by quiet gaps
        int burstGroup = (index / 25) * 80;
        p.arrival = burstGroup + randRange(0, 12);
        p.burst = randRange(2, 18);
        p.priority = randRange(1, 8);
    } else if (scenario == SCENARIO_STARVATION) {
        // ~10% long low-priority jobs mixed with frequent short high-priority arrivals
        if (index % 10 == 0) {
            p.arrival = index;
            p.burst = randRange(20, 40);
            p.priority = randRange(8, 12);
        } else {
            p.arrival = index;
            p.burst = randRange(2, 6);
            p.priority = randRange(0, 2);
        }
    } else {
        // Default: SCENARIO_UNIFORM
        p.arrival = randRange(0, index * 2 + 20);
        p.burst = randRange(1, 20);
        p.priority = randRange(0, 9);
    }
    return p;
}

// Populates ProcessTable and HashTable with generated workload. Time: O(count) avg, Space: O(count)
int WorkloadGenerator::generate(int count,
                                int scenario,
                                unsigned int seed,
                                ProcessTable& table,
                                HashTable& hash,
                                bool clearFirst) {
    if (count <= 0) {
        return 0;
    }
    if (clearFirst) {
        // Rule: clear HashTable BEFORE clearing ProcessTable nodes
        hash.clear();
        table.clear();
    }

    std::srand(seed);
    int basePidOffset = 0;
    if (!clearFirst) {
        // Avoid colliding with existing PIDs
        ProcessNode* curr = table.getHead();
        while (curr != nullptr) {
            if (curr->data.pid >= basePidOffset) {
                basePidOffset = curr->data.pid;
            }
            curr = curr->next;
        }
    }

    int inserted = 0;
    for (int i = 0; i < count; i++) {
        Process p = makeProcess(i, scenario);
        p.pid += basePidOffset;
        p.name = "W" + intToStr(p.pid);
        if (hash.search(p.pid) == nullptr) {
            ProcessNode* node = table.insertAtTail(p);
            hash.insert(p.pid, node);
            inserted++;
        }
    }
    return inserted;
}

// Writes generated workload directly to CSV file. Time: O(count), Space: O(1)
bool WorkloadGenerator::generateToCSV(const std::string& path,
                                      int count,
                                      int scenario,
                                      unsigned int seed) {
    if (count <= 0) {
        return false;
    }
    std::ofstream file(path.c_str());
    if (!file.is_open()) {
        return false;
    }
    std::srand(seed);
    file << "pid,name,arrival,burst,priority\n";
    for (int i = 0; i < count; i++) {
        Process p = makeProcess(i, scenario);
        file << p.pid << "," << p.name << "," << p.arrival << ","
             << p.burst << "," << p.priority << "\n";
    }
    file.close();
    return true;
}
