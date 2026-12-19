// File: src/Queue.cpp
// Purpose: Linked-list FIFO queue implementation
// Owner: Imman Fatima

#include "Queue.h"

// Constructs an empty queue. Time: O(1), Space: O(1)
Queue::Queue() : front(nullptr), rear(nullptr), count(0) {}

// Frees all remaining nodes. Time: O(n), Space: O(1)
Queue::~Queue() {
    clear();
}

// Appends value at rear pointer. Time: O(1), Space: O(1)
void Queue::enqueue(int value) {
    QueueNode* node = new QueueNode();
    node->value = value;
    node->next = nullptr;
    if (rear == nullptr) {
        front = node;
        rear = node;
    } else {
        rear->next = node;
        rear = node;
    }
    count++;
}

// Removes and returns front value, or -1 if empty. Time: O(1), Space: O(1)
int Queue::dequeue() {
    if (front == nullptr) {
        return -1;
    }
    QueueNode* temp = front;
    int val = temp->value;
    front = front->next;
    if (front == nullptr) {
        rear = nullptr;
    }
    delete temp;
    count--;
    return val;
}

// Returns front value without removing it, or -1 if empty. Time: O(1), Space: O(1)
int Queue::peek() const {
    if (front == nullptr) {
        return -1;
    }
    return front->value;
}

// Returns true when empty. Time: O(1), Space: O(1)
bool Queue::isEmpty() const {
    return count == 0;
}

// Returns number of stored elements. Time: O(1), Space: O(1)
int Queue::size() const {
    return count;
}

// Deletes all nodes and resets pointers. Time: O(n), Space: O(1)
void Queue::clear() {
    QueueNode* curr = front;
    while (curr != nullptr) {
        QueueNode* nextNode = curr->next;
        delete curr;
        curr = nextNode;
    }
    front = nullptr;
    rear = nullptr;
    count = 0;
}
