// File: include/HashTable.h
// Purpose: Chained hash table mapping PID to ProcessNode* (local replica matching Phase 1 interface)
// Owner: Muhammad Faheem ul Hassan
// NOTE: Replace with the team's original tested Phase 1 file when merging.

#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include "ProcessTable.h"

struct HashNode {
    int pid;
    ProcessNode* nodePtr;
    HashNode* next;
};

class HashTable {
private:
    HashNode** buckets;
    int tableSize;
    int count;
    int collisionCount;

    static bool isPrime(int num);
    static int nextPrime(int num);
    int hashFunc(int pid) const;
    void resize(int newSize);

public:
    // Constructs a chained hash table with a prime bucket count. Time: O(m), Space: O(m)
    explicit HashTable(int initialSize = 11);
    // Frees all chain nodes and the bucket array. Time: O(n + m), Space: O(1)
    ~HashTable();

    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Inserts or updates PID -> ProcessNode*, resizing at load factor >= 0.75. Time: O(1) avg, Space: O(1)
    void insert(int pid, ProcessNode* node);
    // Looks up a PID and returns its ProcessNode* or nullptr. Time: O(1) avg, Space: O(1)
    ProcessNode* search(int pid) const;
    // Removes a PID entry from the hash table. Time: O(1) avg, Space: O(1)
    bool remove(int pid);
    // Removes all entries but keeps buckets allocated. Time: O(n + m), Space: O(1)
    void clear();
    // Returns number of stored entries. Time: O(1), Space: O(1)
    int size() const;
    // Returns current bucket array size. Time: O(1), Space: O(1)
    int getTableSize() const;
    // Returns current load factor (count / tableSize). Time: O(1), Space: O(1)
    double getLoadFactor() const;
    // Returns total collisions observed since construction/resize. Time: O(1), Space: O(1)
    int getCollisionCount() const;
    // Returns length of the longest chain. Time: O(n + m), Space: O(1)
    int getLongestChain() const;
};

#endif
