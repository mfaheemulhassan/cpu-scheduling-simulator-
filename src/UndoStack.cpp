// File: src/UndoStack.cpp
// Purpose: Implementation of growable array-based UndoStack
// Owner: Muhammad Faheem ul Hassan

#include "UndoStack.h"

// Allocates backing array. Time: O(c), Space: O(c)
UndoStack::UndoStack(int initialCapacity)
    : items(nullptr), capacity((initialCapacity < 4) ? 4 : initialCapacity), top(0) {
    items = new UndoEntry[capacity];
}

// Frees backing array. Time: O(1), Space: O(1)
UndoStack::~UndoStack() {
    delete[] items;
    items = nullptr;
}

// Doubles array capacity. Time: O(n), Space: O(newCapacity)
void UndoStack::resize(int newCapacity) {
    UndoEntry* nextItems = new UndoEntry[newCapacity];
    for (int i = 0; i < top; i++) {
        nextItems[i] = items[i];
    }
    delete[] items;
    items = nextItems;
    capacity = newCapacity;
}

// Pushes action onto top. Time: O(1) amortized, Space: O(1)
void UndoStack::push(UndoActionType type, const Process& proc) {
    if (top == capacity) {
        resize(capacity * 2);
    }
    items[top].type = type;
    items[top].proc = proc;
    top++;
}

// Pops top action into out. Time: O(1), Space: O(1)
bool UndoStack::pop(UndoEntry& out) {
    if (top == 0) {
        return false;
    }
    top--;
    out = items[top];
    return true;
}

// Returns true when empty. Time: O(1), Space: O(1)
bool UndoStack::isEmpty() const {
    return top == 0;
}

// Returns number of stored entries. Time: O(1), Space: O(1)
int UndoStack::size() const {
    return top;
}

// Resets logical stack height. Time: O(1), Space: O(1)
void UndoStack::clear() {
    top = 0;
}
