// File: include/Queue.h
// Purpose: Linked-list FIFO queue storing int process indices (used by FCFS and MLFQ)
// Owner: Imman Fatima

#ifndef QUEUE_H
#define QUEUE_H

struct QueueNode {
    int value;
    QueueNode* next;
};

class Queue {
private:
    QueueNode* front;
    QueueNode* rear;
    int count;

public:
    // Constructs an empty linked-list queue. Time: O(1), Space: O(1)
    Queue();
    // Frees all queued nodes. Time: O(n), Space: O(1)
    ~Queue();

    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    // Adds an index at the back of the queue. Time: O(1), Space: O(1)
    void enqueue(int value);
    // Removes and returns the front index, or -1 if empty. Time: O(1), Space: O(1)
    int dequeue();
    // Returns the front index without removing it, or -1 if empty. Time: O(1), Space: O(1)
    int peek() const;
    // Returns true if the queue has no elements. Time: O(1), Space: O(1)
    bool isEmpty() const;
    // Returns current number of elements. Time: O(1), Space: O(1)
    int size() const;
    // Removes all elements and frees their memory. Time: O(n), Space: O(1)
    void clear();
};

#endif
