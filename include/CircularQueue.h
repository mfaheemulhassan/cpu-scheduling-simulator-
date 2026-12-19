// File: include/CircularQueue.h
// Purpose: Growable array-based circular queue with modulo wrap-around (used by Round Robin)
// Owner: Imman Fatima

#ifndef CIRCULAR_QUEUE_H
#define CIRCULAR_QUEUE_H

class CircularQueue {
private:
    int* data;
    int capacity;
    int front;
    int rear;
    int count;

    // Doubles capacity while preserving logical FIFO order even when wrapped.
    // Time: O(n), Space: O(newCapacity)
    void resize(int newCapacity);

public:
    // Constructs a circular queue with the given initial capacity. Time: O(c), Space: O(c)
    explicit CircularQueue(int initialCapacity = 8);
    // Frees the underlying array. Time: O(1), Space: O(1)
    ~CircularQueue();

    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    // Adds an index at the rear, growing if full. Time: O(1) amortized, Space: O(1) amortized
    void enqueue(int value);
    // Removes and returns the front index, or -1 if empty. Time: O(1), Space: O(1)
    int dequeue();
    // Returns the front index without removing it, or -1 if empty. Time: O(1), Space: O(1)
    int peek() const;
    // Returns true if count == 0. Time: O(1), Space: O(1)
    bool isEmpty() const;
    // Returns true if count == capacity. Time: O(1), Space: O(1)
    bool isFull() const;
    // Returns current number of elements. Time: O(1), Space: O(1)
    int size() const;
    // Returns current array capacity. Time: O(1), Space: O(1)
    int getCapacity() const;
    // Resets logical queue contents to empty without freeing the array. Time: O(1), Space: O(1)
    void clear();
};

#endif
