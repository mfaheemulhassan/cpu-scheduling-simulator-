// File: src/ProcessTable.cpp
// Purpose: Implementation of singly linked list ProcessTable (local replica)
// Owner: Muhammad Faheem ul Hassan
// NOTE: Replace with the team's original tested Phase 1 file when merging.

#include "ProcessTable.h"

// Constructs an empty list. Time: O(1), Space: O(1)
ProcessTable::ProcessTable() : head(nullptr), tail(nullptr), count(0) {}

// Destroys all nodes. Time: O(n), Space: O(1)
ProcessTable::~ProcessTable() {
    clear();
}

// Appends a process node at tail. Time: O(1), Space: O(1)
ProcessNode* ProcessTable::insertAtTail(const Process& proc) {
    ProcessNode* node = new ProcessNode();
    node->data = proc;
    node->next = nullptr;
    if (tail == nullptr) {
        head = node;
        tail = node;
    } else {
        tail->next = node;
        tail = node;
    }
    count++;
    return node;
}

// Removes first node with matching pid. Time: O(n), Space: O(1)
bool ProcessTable::deleteByPid(int pid) {
    ProcessNode* curr = head;
    ProcessNode* prev = nullptr;
    while (curr != nullptr) {
        if (curr->data.pid == pid) {
            if (prev == nullptr) {
                head = curr->next;
            } else {
                prev->next = curr->next;
            }
            if (curr == tail) {
                tail = prev;
            }
            delete curr;
            count--;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

// Returns head pointer. Time: O(1), Space: O(1)
ProcessNode* ProcessTable::getHead() const {
    return head;
}

// Returns node at index or nullptr. Time: O(n), Space: O(1)
ProcessNode* ProcessTable::getAt(int index) const {
    if (index < 0 || index >= count) {
        return nullptr;
    }
    ProcessNode* curr = head;
    int i = 0;
    while (curr != nullptr && i < index) {
        curr = curr->next;
        i++;
    }
    return curr;
}

// Returns process count. Time: O(1), Space: O(1)
int ProcessTable::size() const {
    return count;
}

// Returns true when empty. Time: O(1), Space: O(1)
bool ProcessTable::isEmpty() const {
    return count == 0;
}

// Deletes all nodes. Time: O(n), Space: O(1)
void ProcessTable::clear() {
    ProcessNode* curr = head;
    while (curr != nullptr) {
        ProcessNode* nextNode = curr->next;
        delete curr;
        curr = nextNode;
    }
    head = nullptr;
    tail = nullptr;
    count = 0;
}
