// File: include/WorkloadGenerator.h
// Purpose: Seeded synthetic workload generator for 5 CPU scheduling scenarios
// Owner: Maiz Abbas

#ifndef WORKLOAD_GENERATOR_H
#define WORKLOAD_GENERATOR_H

#include <string>
#include "ProcessTable.h"
#include "HashTable.h"

enum WorkloadScenario {
    SCENARIO_UNIFORM = 1,
    SCENARIO_CPU_BOUND = 2,
    SCENARIO_INTERACTIVE = 3,
    SCENARIO_BURSTY = 4,
    SCENARIO_STARVATION = 5
};

class WorkloadGenerator {
public:
    // Returns human-readable name for a scenario ID. Time: O(1), Space: O(1)
    static std::string scenarioName(int scenario);

    // Generates a single process for the given scenario index (0..count-1).
    // Time: O(1), Space: O(1)
    static Process makeProcess(int index, int scenario);

    // Generates count processes into ProcessTable and HashTable using seed.
    // Time: O(count) avg, Space: O(count)
    static int generate(int count,
                        int scenario,
                        unsigned int seed,
                        ProcessTable& table,
                        HashTable& hash,
                        bool clearFirst = true);

    // Generates count processes directly to a CSV file (shuffled/unsorted friendly optional).
    // Time: O(count), Space: O(1)
    static bool generateToCSV(const std::string& path,
                              int count,
                              int scenario,
                              unsigned int seed);
};

#endif
