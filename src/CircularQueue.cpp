// File: src/CircularQueue.cpp
// Purpose: Implementation of growable circular array queue with wrap-around
// Owner: Imman Fatima

#include "CircularQueue.h"

// Allocates circular buffer with at least capacity 2. Time: O(c), Space: O(c)
CircularQueue::CircularQueue(int initialCapacity)
    : data(nullptr), capacity((initialCapacity < 2) ? 2 : initialCapacity),
      front(0), rear(0), count(0) {
    data = new int[capacity];
}

// Frees circular buffer. Time: O(1), Space: O(1)
CircularQueue::~CircularQueue() {
    delete[] data;
    data = nullptr;
}

// Copies items in logical order (front -> rear) into a larger buffer.
// Time: O(n), Space: O(newCapacity)
void CircularQueue::resize(int newCapacity) {
    int* nextData = new int[newCapacity];
    for (int i = 0; i < count; i++) {
        nextData[i] = data[(front + i) % capacity];
    }
    delete[] data;
    data = nextData;
    capacity = newCapacity;
    front = 0;
    rear = count;
}

// Enqueues at rear with modulo wrap-around, resizing when full. Time: O(1) amortized, Space: O(1)
void CircularQueue::enqueue(int value) {
    if (isFull()) {
        resize(capacity * 2);
    }
    data[rear] = value;
    rear = (rear + 1) % capacity;
    count++;
}

// Dequeues from front with modulo wrap-around. Time: O(1), Space: O(1)
int CircularQueue::dequeue() {
    if (isEmpty()) {
        return -1;
    }
    int val = data[front];
    front = (front + 1) % capacity;
    count--;
    return val;
}

// Returns front element without removing it, or -1 if empty. Time: O(1), Space: O(1)
int CircularQueue::peek() const {
    if (isEmpty()) {
        return -1;
    }
    return data[front];
}

// Count-based empty check (avoids ambiguity when front == rear). Time: O(1), Space: O(1)
bool CircularQueue::isEmpty() const {
    return count == 0;
}

// Count-based full check (uses full capacity with no wasted slot). Time: O(1), Space: O(1)
bool CircularQueue::isFull() const {
    return count == capacity;
}

// Returns element count. Time: O(1), Space: O(1)
int CircularQueue::size() const {
    return count;
}

// Returns array capacity. Time: O(1), Space: O(1)
int CircularQueue::getCapacity() const {
    return capacity;
}

// Resets indices and count to empty. Time: O(1), Space: O(1)
void CircularQueue::clear() {
    front = 0;
    rear = 0;
    count = 0;
}
