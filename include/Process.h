// File: include/Process.h
// Purpose: Process record definition (local replica matching existing Phase 1 interface)
// Owner: Muhammad Faheem ul Hassan
// NOTE: Replace with the team's original tested Phase 1 file when merging.

#ifndef PROCESS_H
#define PROCESS_H

#include <string>

struct Process {
    int pid;
    std::string name;
    int arrival;
    int burst;
    int priority;
};

#endif
