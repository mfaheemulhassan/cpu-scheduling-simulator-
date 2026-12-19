// File: include/SimProcess.h
// Purpose: Per-process simulation state used inside SimSnapshot and schedulers
// Owner: Muhammad Faheem ul Hassan

#ifndef SIM_PROCESS_H
#define SIM_PROCESS_H

// Definitions (single source of truth for all schedulers):
//   turnaround = finish - arrival
//   waiting    = turnaround - burst
//   response   = start - arrival   (start = time of first CPU execution)
//   CPU util   = busyTime / (lastFinish - firstArrival) * 100
//   throughput = n / (lastFinish - firstArrival)
//   context switch = CPU moves from one process to a DIFFERENT process (idle gaps are not switches)

struct SimProcess {
    int pid;
    int arrival;
    int burst;
    int priority;           // base priority (lower number = higher priority)
    int effectivePriority;  // adjusted priority used by aging inside MinHeap
    int remaining;
    int start;              // -1 until first dispatched
    int finish;
    int waiting;
    int turnaround;
    int response;
    int level;              // current queue level (used by MLFQ)
    bool started;
};

#endif
