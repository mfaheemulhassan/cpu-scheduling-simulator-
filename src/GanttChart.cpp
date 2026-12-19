// File: src/GanttChart.cpp
// Purpose: Implementation of growable GanttChart with slice merging and export
// Owner: Imman Fatima

#include "GanttChart.h"
#include "Common.h"
#include <fstream>

// Allocates initial slice buffer. Time: O(c), Space: O(c)
GanttChart::GanttChart(int initialCapacity)
    : slices(nullptr), capacity((initialCapacity < 4) ? 4 : initialCapacity), count(0) {
    slices = new GanttSlice[capacity];
}

// Frees slice buffer. Time: O(1), Space: O(1)
GanttChart::~GanttChart() {
    delete[] slices;
    slices = nullptr;
}

// Doubles buffer capacity. Time: O(n), Space: O(newCapacity)
void GanttChart::resize(int newCapacity) {
    GanttSlice* nextSlices = new GanttSlice[newCapacity];
    for (int i = 0; i < count; i++) {
        nextSlices[i] = slices[i];
    }
    delete[] slices;
    slices = nextSlices;
    capacity = newCapacity;
}

// Appends [start, end) and merges adjacent slices of the same PID.
// Time: O(1) amortized, Space: O(1)
void GanttChart::addSlice(int pid, int start, int end) {
    if (end <= start) {
        return;
    }
    if (count > 0 && slices[count - 1].pid == pid && slices[count - 1].end == start) {
        slices[count - 1].end = end;
        return;
    }
    if (count == capacity) {
        resize(capacity * 2);
    }
    slices[count].pid = pid;
    slices[count].start = start;
    slices[count].end = end;
    count++;
}

// Clears logical slice count. Time: O(1), Space: O(1)
void GanttChart::clear() {
    count = 0;
}

// Returns number of merged slices. Time: O(1), Space: O(1)
int GanttChart::size() const {
    return count;
}

// Returns read-only slice reference. Time: O(1), Space: O(1)
const GanttSlice& GanttChart::getSlice(int i) const {
    return slices[i];
}

// Counts context switches: CPU moves from one process to a DIFFERENT process.
// Idle gaps are NOT counted (P1 -> IDLE -> P1 is 0 switches; IDLE -> P1 is 0;
// P1 -> IDLE -> P2 is 1 switch because CPU switched from P1 to P2).
// Time: O(k), Space: O(1)
int GanttChart::countContextSwitches() const {
    int switches = 0;
    int lastPid = -1;
    for (int i = 0; i < count; i++) {
        if (slices[i].pid == -1) {
            continue;
        }
        if (lastPid != -1 && slices[i].pid != lastPid) {
            switches++;
        }
        lastPid = slices[i].pid;
    }
    return switches;
}

// Sums duration of all non-idle slices. Time: O(k), Space: O(1)
int GanttChart::totalBusyTime() const {
    int busy = 0;
    for (int i = 0; i < count; i++) {
        if (slices[i].pid != -1) {
            busy += (slices[i].end - slices[i].start);
        }
    }
    return busy;
}

// Renders ASCII bar timeline and aligned tick labels. Time: O(shown), Space: O(1)
void GanttChart::render(std::ostream& out, int maxSlicesToShow) const {
    if (count == 0) {
        out << "(Empty Gantt chart)\n";
        return;
    }

    int shown = count;
    bool truncated = false;
    if (maxSlicesToShow > 0 && count > maxSlicesToShow) {
        shown = maxSlicesToShow;
        truncated = true;
    }

    // Build top border, label row, bottom border, and tick row
    std::string border = "+";
    std::string middle = "|";
    std::string ticks = intToStr(slices[0].start);

    for (int i = 0; i < shown; i++) {
        std::string label;
        if (slices[i].pid == -1) {
            label = "IDLE";
        } else {
            label = "P" + intToStr(slices[i].pid);
        }
        int dur = slices[i].end - slices[i].start;
        // Keep box width readable while mildly reflecting slice duration
        int minWidth = static_cast<int>(label.length()) + 2;
        int width = maxInt(minWidth, minInt(12, dur + 2));
        int leftPad = (width - static_cast<int>(label.length())) / 2;
        int rightPad = width - static_cast<int>(label.length()) - leftPad;

        border += repeatChar('-', width) + "+";
        middle += repeatChar(' ', leftPad) + label + repeatChar(' ', rightPad) + "|";

        std::string endStr = intToStr(slices[i].end);
        int cellSpan = width + 1;
        int spacesNeeded = cellSpan - static_cast<int>(endStr.length());
        if (spacesNeeded < 1) {
            spacesNeeded = 1;
        }
        ticks += repeatChar(' ', spacesNeeded) + endStr;
    }

    out << border << "\n";
    out << middle << "\n";
    out << border << "\n";
    out << ticks << "\n";

    if (truncated) {
        int remainingSlices = count - shown;
        out << "... (" << remainingSlices << " more slices omitted; showing first "
            << shown << " of " << count
            << " total slices, total span [" << slices[0].start
            << ", " << slices[count - 1].end << "]. Export to file for full chart.)\n";
    }
}

// Prints chart capped at 40 slices with summary if larger. Time: O(min(k, 40)), Space: O(1)
void GanttChart::print(std::ostream& out) const {
    render(out, 40);
}

// Writes complete Gantt chart (no truncation) and raw slice list to file. Time: O(k), Space: O(1)
bool GanttChart::exportToFile(const std::string& filename) const {
    std::ofstream file(filename.c_str());
    if (!file.is_open()) {
        return false;
    }
    file << "Full Gantt Chart (" << count << " slices)\n";
    render(file, 0);
    file << "\nSlice Details:\n";
    for (int i = 0; i < count; i++) {
        file << "  [";
        if (slices[i].pid == -1) {
            file << "IDLE";
        } else {
            file << "P" << slices[i].pid;
        }
        file << "] " << slices[i].start << " -> " << slices[i].end
             << " (dur " << (slices[i].end - slices[i].start) << ")\n";
    }
    file.close();
    return true;
}
