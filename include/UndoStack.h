// File: include/UndoStack.h
// Purpose: Growable array-based stack supporting Undo for add/remove process actions
// Owner: Muhammad Faheem ul Hassan

#ifndef UNDO_STACK_H
#define UNDO_STACK_H

#include "Process.h"

enum UndoActionType {
    UNDO_ADD = 0,
    UNDO_REMOVE = 1
};

struct UndoEntry {
    UndoActionType type;
    Process proc;
};

class UndoStack {
private:
    UndoEntry* items;
    int capacity;
    int top; // index of next free slot (also equals size)

    // Doubles array capacity. Time: O(n), Space: O(newCapacity)
    void resize(int newCapacity);

public:
    // Constructs an empty array-based stack. Time: O(c), Space: O(c)
    explicit UndoStack(int initialCapacity = 32);
    // Frees underlying array. Time: O(1), Space: O(1)
    ~UndoStack();

    UndoStack(const UndoStack&) = delete;
    UndoStack& operator=(const UndoStack&) = delete;

    // Pushes an action onto the stack. Time: O(1) amortized, Space: O(1)
    void push(UndoActionType type, const Process& proc);

    // Pops the latest action into out; returns false if empty. Time: O(1), Space: O(1)
    bool pop(UndoEntry& out);

    // Returns true if stack is empty. Time: O(1), Space: O(1)
    bool isEmpty() const;

    // Returns number of stored actions. Time: O(1), Space: O(1)
    int size() const;

    // Clears logical stack contents. Time: O(1), Space: O(1)
    void clear();
};

#endif
