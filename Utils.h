#pragma once
#include <iostream>
#include <string>
#include <cstdlib>
#include <cerrno>
#include <climits>
#include <cctype>
// Small input/string helpers (no STL containers).

namespace util {

inline bool& eofFlag() {
    static bool f = false;
    return f;
}

inline std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

inline std::string toLower(std::string s) {
    for (size_t i = 0; i < s.size(); ++i) s[i] = (char)std::tolower((unsigned char)s[i]);
    return s;
}

// Truncate to fit a column of width w (leaves one space of padding).
inline std::string fit(const std::string& s, size_t w) {
    return s.size() < w ? s : s.substr(0, w - 1);
}

inline bool parseInt(const std::string& s, int& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    errno = 0;
    long v = std::strtol(s.c_str(), &end, 10);
    if (*end != '\0' || errno == ERANGE || v < INT_MIN || v > INT_MAX) return false;
    out = (int)v;
    return true;
}

inline bool parseDouble(const std::string& s, double& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    errno = 0;
    double v = std::strtod(s.c_str(), &end);
    if (*end != '\0' || errno == ERANGE) return false;
    out = v;
    return true;
}

inline std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        eofFlag() = true;
        return "";
    }
    return trim(line);
}

inline std::string readNonEmpty(const std::string& prompt) {
    for (;;) {
        std::string s = readLine(prompt);
        if (eofFlag() || !s.empty()) return s;
        std::cout << "  This field cannot be empty.\n";
    }
}

inline int readInt(const std::string& prompt, int lo, int hi) {
    for (;;) {
        std::string s = readLine(prompt);
        if (eofFlag()) return lo;
        int v;
        if (parseInt(s, v) && v >= lo && v <= hi) return v;
        std::cout << "  Invalid input. Enter a whole number between " << lo << " and " << hi << ".\n";
    }
}

inline double readDouble(const std::string& prompt, double lo, double hi) {
    for (;;) {
        std::string s = readLine(prompt);
        if (eofFlag()) return lo;
        double v;
        if (parseDouble(s, v) && v >= lo && v <= hi) return v;
        std::cout << "  Invalid input. Enter a number between " << lo << " and " << hi << ".\n";
    }
}

// Splits line on '|' into out[0..maxFields-1]. Returns the number of fields found.
inline int splitFields(const std::string& line, std::string* out, int maxFields) {
    int n = 0;
    size_t start = 0;
    for (;;) {
        size_t pos = line.find('|', start);
        std::string f = (pos == std::string::npos) ? line.substr(start) : line.substr(start, pos - start);
        if (n < maxFields) out[n] = trim(f);
        ++n;
        if (pos == std::string::npos) break;
        start = pos + 1;
    }
    return n > maxFields ? maxFields : n;
}

}  // namespace util
