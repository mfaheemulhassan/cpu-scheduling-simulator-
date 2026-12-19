// File: include/Common.h
// Purpose: Shared constants, basic helpers, and simple print formatting (no banned STL headers)
// Owner: Muhammad Faheem ul Hassan

#ifndef COMMON_H
#define COMMON_H

#include <iostream>
#include <string>

// Infinity sentinel used in place of <climits>
const int INF = 2000000000;

// Returns the smaller of two integers. Time: O(1), Space: O(1)
inline int minInt(int a, int b) {
    return (a < b) ? a : b;
}

// Returns the larger of two integers. Time: O(1), Space: O(1)
inline int maxInt(int a, int b) {
    return (a > b) ? a : b;
}

// Swaps two integers by reference. Time: O(1), Space: O(1)
inline void swapInt(int& a, int& b) {
    int temp = a;
    a = b;
    b = temp;
}

// Prints a double with fixed decimal places without <iomanip>. Time: O(1), Space: O(1)
inline void printFixed(std::ostream& out, double value, int decimals, int width) {
    out.setf(std::ios::fixed);
    std::streamsize oldPrec = out.precision(decimals);
    if (width > 0) {
        out.width(width);
    }
    out << value;
    out.precision(oldPrec);
    out.unsetf(std::ios::fixed);
}

// Prints an integer left-padded to the given width. Time: O(1), Space: O(1)
inline void printIntWidth(std::ostream& out, int value, int width) {
    if (width > 0) {
        out.width(width);
    }
    out << value;
}

// Converts a non-negative integer to string without relying on extra headers.
// Note: std::to_string is in <string> (allowed). Time: O(log10 n), Space: O(log10 n)
inline std::string intToStr(int value) {
    return std::to_string(value);
}

// Right-pads a string with spaces to target width. Time: O(w), Space: O(w)
inline std::string padRight(const std::string& text, int width) {
    if (static_cast<int>(text.length()) >= width) {
        return text;
    }
    return text + std::string(static_cast<std::size_t>(width) - text.length(), ' ');
}

// Repeats a single character count times. Time: O(count), Space: O(count)
inline std::string repeatChar(char ch, int count) {
    if (count <= 0) {
        return "";
    }
    return std::string(static_cast<std::size_t>(count), ch);
}

#endif
