// File: include/GanttChart.h
// Purpose: Growable timeline of execution slices (pid == -1 for IDLE) with merging, printing, export
// Owner: Imman Fatima

#ifndef GANTT_CHART_H
#define GANTT_CHART_H

#include <iostream>
#include <string>

struct GanttSlice {
    int pid;    // -1 represents IDLE CPU time
    int start;
    int end;
};

class GanttChart {
private:
    GanttSlice* slices;
    int capacity;
    int count;

    // Doubles slice array capacity. Time: O(n), Space: O(newCapacity)
    void resize(int newCapacity);

    // Renders ASCII timeline + slice list into any output stream.
    // When maxSlicesToShow > 0 and count > maxSlicesToShow, prints first maxSlicesToShow plus summary.
    // Time: O(k), Space: O(1)
    void render(std::ostream& out, int maxSlicesToShow) const;

public:
    // Constructs an empty Gantt chart. Time: O(c), Space: O(c)
    explicit GanttChart(int initialCapacity = 32);
    // Frees the slice array. Time: O(1), Space: O(1)
    ~GanttChart();

    GanttChart(const GanttChart&) = delete;
    GanttChart& operator=(const GanttChart&) = delete;

    // Appends slice [start, end), merging with previous if same PID and contiguous.
    // Time: O(1) amortized, Space: O(1)
    void addSlice(int pid, int start, int end);

    // Removes all slices logically without freeing buffer. Time: O(1), Space: O(1)
    void clear();

    // Returns number of merged slices. Time: O(1), Space: O(1)
    int size() const;

    // Returns slice at index i. Time: O(1), Space: O(1)
    const GanttSlice& getSlice(int i) const;

    // Counts context switches (CPU moving from one process to a DIFFERENT process; IDLE ignored).
    // Time: O(k), Space: O(1)
    int countContextSwitches() const;

    // Returns total non-idle busy CPU time. Time: O(k), Space: O(1)
    int totalBusyTime() const;

    // Prints ASCII timeline; shows all slices if <= 40, else first 40 plus summary.
    // Time: O(min(k, 40)), Space: O(1)
    void print(std::ostream& out = std::cout) const;

    // Exports the complete Gantt chart (all slices) to a text file.
    // Time: O(k), Space: O(1)
    bool exportToFile(const std::string& filename) const;
};

#endif
