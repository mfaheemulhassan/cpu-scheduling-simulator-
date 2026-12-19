// File: include/ProcessTable.h
// Purpose: Singly linked list storing all processes (local replica matching existing Phase 1 interface)
// Owner: Muhammad Faheem ul Hassan
// NOTE: Replace with the team's original tested Phase 1 file when merging.

#ifndef PROCESS_TABLE_H
#define PROCESS_TABLE_H

#include "Process.h"

struct ProcessNode {
    Process data;
    ProcessNode* next;
};

class ProcessTable {
private:
    ProcessNode* head;
    ProcessNode* tail;
    int count;

public:
    // Constructs an empty process list. Time: O(1), Space: O(1)
    ProcessTable();
    // Frees all linked-list nodes. Time: O(n), Space: O(1)
    ~ProcessTable();

    ProcessTable(const ProcessTable&) = delete;
    ProcessTable& operator=(const ProcessTable&) = delete;

    // Appends a process to the tail and returns the new node pointer. Time: O(1), Space: O(1)
    ProcessNode* insertAtTail(const Process& proc);
    // Deletes the node matching pid and returns true if found. Time: O(n), Space: O(1)
    bool deleteByPid(int pid);
    // Returns head pointer for traversal. Time: O(1), Space: O(1)
    ProcessNode* getHead() const;
    // Returns node pointer at index or nullptr if out of range. Time: O(n), Space: O(1)
    ProcessNode* getAt(int index) const;
    // Returns number of stored processes. Time: O(1), Space: O(1)
    int size() const;
    // Returns true if the list has no nodes. Time: O(1), Space: O(1)
    bool isEmpty() const;
    // Deletes all nodes and resets the list. Time: O(n), Space: O(1)
    void clear();
};

#endif
