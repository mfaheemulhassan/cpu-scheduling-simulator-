// Dataset generation supports reproducible workloads.
// File: data/generate_dataset.cpp
// Purpose: Standalone CLI dataset generator (produces 1,000+ row CSV workloads with seed)
// Owner: Maiz Abbas
//
// Contributed to CPU Scheduling Simulator
// Compile standalone:
//   g++ -std=c++17 -Wall -Wextra data/generate_dataset.cpp -o generate_dataset
// Usage:
//   ./generate_dataset [count] [seed] [scenario] [outputPath]
//   scenario: uniform | cpu | interactive | bursty | starvation
//   defaults: 1000 42 uniform data/processes_1000.csv

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>

// Safe integer parser (no exceptions). Time: O(len), Space: O(1)
static bool parsePositiveInt(const std::string& s, int& out) {
    if (s.empty()) return false;
    long long acc = 0;
    for (std::size_t i = 0; i < s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        acc = acc * 10 + (s[i] - '0');
        if (acc > 2000000000LL) return false;
    }
    if (acc <= 0) return false;
    out = static_cast<int>(acc);
    return true;
}

static int randRange(int low, int high) {
    if (high <= low) return low;
    return low + (std::rand() % (high - low + 1));
}

int main(int argc, char* argv[]) {
    int count = 1000;
    int seed = 42;
    std::string scenario = "uniform";
    std::string outPath = "data/processes_1000.csv";

    if (argc >= 2 && !parsePositiveInt(argv[1], count)) {
        std::cout << "Invalid count argument; using default 1000.\n";
        count = 1000;
    }
    if (argc >= 3) {
        int parsedSeed = 42;
        if (parsePositiveInt(argv[2], parsedSeed)) {
            seed = parsedSeed;
        } else {
            std::cout << "Invalid seed argument; using default 42.\n";
        }
    }
    if (argc >= 4) {
        scenario = argv[3];
    }
    if (argc >= 5) {
        outPath = argv[4];
    }

    std::ofstream file(outPath.c_str());
    if (!file.is_open()) {
        std::cout << "[Error] Failed to open output file: " << outPath << "\n";
        return 1;
    }

    std::srand(static_cast<unsigned int>(seed));
    file << "pid,name,arrival,burst,priority\n";

    for (int i = 0; i < count; i++) {
        int pid = i + 1;
        int arrival = 0;
        int burst = 1;
        int priority = 0;

        if (scenario == "cpu") {
            arrival = randRange(0, i * 3 + 10);
            burst = randRange(15, 60);
            priority = randRange(1, 10);
        } else if (scenario == "interactive") {
            arrival = randRange(0, i * 2 + 5);
            burst = randRange(1, 6);
            priority = randRange(0, 5);
        } else if (scenario == "bursty") {
            int group = (i / 25) * 80;
            arrival = group + randRange(0, 12);
            burst = randRange(2, 18);
            priority = randRange(1, 8);
        } else if (scenario == "starvation") {
            if (i % 10 == 0) {
                arrival = i;
                burst = randRange(20, 40);
                priority = randRange(8, 12);
            } else {
                arrival = i;
                burst = randRange(2, 6);
                priority = randRange(0, 2);
            }
        } else {
            arrival = randRange(0, i * 2 + 20);
            burst = randRange(1, 20);
            priority = randRange(0, 9);
        }

        file << pid << ",W" << pid << "," << arrival << "," << burst << "," << priority << "\n";
    }

    file.close();
    std::cout << "Generated " << count << " records (seed=" << seed
              << ", scenario=" << scenario << ") -> " << outPath << "\n";
    return 0;
}
