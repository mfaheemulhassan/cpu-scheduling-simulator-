// File: src/HashTable.cpp
// Purpose: Chained hash table PID -> ProcessNode* implementation (local replica)
// Owner: Muhammad Faheem ul Hassan
// NOTE: Replace with the team's original tested Phase 1 file when merging.

#include "HashTable.h"

// Checks whether num is prime. Time: O(sqrt(n)), Space: O(1)
bool HashTable::isPrime(int num) {
    if (num <= 1) return false;
    if (num <= 3) return true;
    if (num % 2 == 0 || num % 3 == 0) return false;
    for (int i = 5; i * i <= num; i += 6) {
        if (num % i == 0 || num % (i + 2) == 0) return false;
    }
    return true;
}

// Finds smallest prime >= num. Time: O(n sqrt(n)), Space: O(1)
int HashTable::nextPrime(int num) {
    int candidate = (num < 2) ? 2 : num;
    while (!isPrime(candidate)) {
        candidate++;
    }
    return candidate;
}

// Maps PID to bucket index. Time: O(1), Space: O(1)
int HashTable::hashFunc(int pid) const {
    int h = pid % tableSize;
    if (h < 0) h += tableSize;
    return h;
}

// Constructs hash table with prime size. Time: O(m), Space: O(m)
HashTable::HashTable(int initialSize)
    : buckets(nullptr), tableSize(nextPrime(initialSize)), count(0), collisionCount(0) {
    buckets = new HashNode*[tableSize];
    for (int i = 0; i < tableSize; i++) {
        buckets[i] = nullptr;
    }
}

// Frees all nodes and bucket array. Time: O(n + m), Space: O(1)
HashTable::~HashTable() {
    clear();
    delete[] buckets;
    buckets = nullptr;
}

// Rehashes all entries into a larger prime-sized table. Time: O(n + m), Space: O(m)
void HashTable::resize(int newSize) {
    int oldSize = tableSize;
    HashNode** oldBuckets = buckets;

    tableSize = nextPrime(newSize);
    buckets = new HashNode*[tableSize];
    for (int i = 0; i < tableSize; i++) {
        buckets[i] = nullptr;
    }
    collisionCount = 0;

    for (int i = 0; i < oldSize; i++) {
        HashNode* curr = oldBuckets[i];
        while (curr != nullptr) {
            HashNode* nextNode = curr->next;
            int idx = hashFunc(curr->pid);
            if (buckets[idx] != nullptr) {
                collisionCount++;
            }
            curr->next = buckets[idx];
            buckets[idx] = curr;
            curr = nextNode;
        }
    }
    delete[] oldBuckets;
}

// Inserts or updates PID entry. Time: O(1) avg, O(n) worst on resize, Space: O(1)
void HashTable::insert(int pid, ProcessNode* node) {
    if (getLoadFactor() >= 0.75) {
        resize(tableSize * 2);
    }
    int idx = hashFunc(pid);
    HashNode* curr = buckets[idx];
    while (curr != nullptr) {
        if (curr->pid == pid) {
            curr->nodePtr = node;
            return;
        }
        curr = curr->next;
    }
    if (buckets[idx] != nullptr) {
        collisionCount++;
    }
    HashNode* entry = new HashNode();
    entry->pid = pid;
    entry->nodePtr = node;
    entry->next = buckets[idx];
    buckets[idx] = entry;
    count++;
}

// Searches for PID and returns its ProcessNode* or nullptr. Time: O(1) avg, Space: O(1)
ProcessNode* HashTable::search(int pid) const {
    int idx = hashFunc(pid);
    HashNode* curr = buckets[idx];
    while (curr != nullptr) {
        if (curr->pid == pid) {
            return curr->nodePtr;
        }
        curr = curr->next;
    }
    return nullptr;
}

// Removes PID entry if present. Time: O(1) avg, Space: O(1)
bool HashTable::remove(int pid) {
    int idx = hashFunc(pid);
    HashNode* curr = buckets[idx];
    HashNode* prev = nullptr;
    while (curr != nullptr) {
        if (curr->pid == pid) {
            if (prev == nullptr) {
                buckets[idx] = curr->next;
            } else {
                prev->next = curr->next;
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

// Deletes all chain entries while keeping buckets. Time: O(n + m), Space: O(1)
void HashTable::clear() {
    for (int i = 0; i < tableSize; i++) {
        HashNode* curr = buckets[i];
        while (curr != nullptr) {
            HashNode* nextNode = curr->next;
            delete curr;
            curr = nextNode;
        }
        buckets[i] = nullptr;
    }
    count = 0;
    collisionCount = 0;
}

// Returns number of entries. Time: O(1), Space: O(1)
int HashTable::size() const {
    return count;
}

// Returns bucket array size. Time: O(1), Space: O(1)
int HashTable::getTableSize() const {
    return tableSize;
}

// Returns current load factor. Time: O(1), Space: O(1)
double HashTable::getLoadFactor() const {
    if (tableSize == 0) return 0.0;
    return static_cast<double>(count) / static_cast<double>(tableSize);
}

// Returns collision count. Time: O(1), Space: O(1)
int HashTable::getCollisionCount() const {
    return collisionCount;
}

// Returns maximum chain length across buckets. Time: O(n + m), Space: O(1)
int HashTable::getLongestChain() const {
    int longest = 0;
    for (int i = 0; i < tableSize; i++) {
        int len = 0;
        HashNode* curr = buckets[i];
        while (curr != nullptr) {
            len++;
            curr = curr->next;
        }
        if (len > longest) {
            longest = len;
        }
    }
    return longest;
}
