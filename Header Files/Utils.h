#pragma once
#include <iostream>
#include <string>
#include <ctime>
#include <cstdio>
#include "UI.h"

inline bool gEof = false;   // becomes true if input stream ends (Ctrl+Z / Ctrl+D)

inline bool isSpaceCh(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

inline std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && isSpaceCh(s[a])) a++;
    while (b > a && isSpaceCh(s[b - 1])) b--;
    return s.substr(a, b - a);
}

// Shows a styled prompt ("  > text: ") and reads one line.
inline std::string readLine(const std::string& prompt) {
    std::cout << "  " << ui::paint2(">", ui::C_BOLD, ui::C_CYAN) << " " << prompt << ": ";
    std::string s;
    if (!std::getline(std::cin, s)) { gEof = true; return "0"; }
    return s;
}

// Waits for Enter so the user can read a result screen.
inline void waitEnter() {
    if (gEof) return;
    std::cout << "\n  " << ui::paint("Press Enter to continue...", ui::C_DIM);
    std::string s;
    if (!std::getline(std::cin, s)) gEof = true;
}

// Safely converts text to a number (no exceptions). Returns false for bad input.
inline bool parseLL(const std::string& s, long long& out) {
    if (s.empty() || s.size() > 18) return false;
    size_t i = 0;
    bool neg = false;
    if (s[0] == '-') { neg = true; i = 1; if (s.size() == 1) return false; }
    long long v = 0;
    for (; i < s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
        v = v * 10 + (s[i] - '0');
    }
    out = neg ? -v : v;
    return true;
}

// Keeps asking until the user enters a number between lo and hi.
inline long long readNumber(const std::string& prompt, long long lo, long long hi) {
    while (!gEof) {
        std::string s = trim(readLine(prompt));
        long long v;
        if (s.empty()) { ui::err("Input cannot be empty."); continue; }
        if (!parseLL(s, v)) { ui::err("Please enter a valid number."); continue; }
        if (v < lo || v > hi) { ui::err("Number must be between " + std::to_string(lo) + " and " + std::to_string(hi) + "."); continue; }
        return v;
    }
    return lo;
}

// Keeps asking until the user enters a valid URL (non-empty, no spaces).
inline std::string readUrl(const std::string& prompt) {
    while (!gEof) {
        std::string s = trim(readLine(prompt));
        if (s.empty()) { ui::err("URL cannot be empty."); continue; }
        if (s.size() > 200) { ui::err("URL too long (max 200 characters)."); continue; }
        bool bad = false;
        for (size_t i = 0; i < s.size(); i++) if (isSpaceCh(s[i])) bad = true;
        if (bad) { ui::err("URL must not contain spaces."); continue; }
        return s;
    }
    return "";
}

// Yes/No question. Returns true for y/yes.
inline bool readYesNo(const std::string& prompt) {
    while (!gEof) {
        std::string s = trim(readLine(prompt + " (y/n)"));
        if (s == "y" || s == "Y" || s == "yes" || s == "YES") return true;
        if (s == "n" || s == "N" || s == "no" || s == "NO")  return false;
        ui::err("Please answer y or n.");
    }
    return false;
}

inline std::string fmtTime(long long t) {
    time_t tt = (time_t)t;
    tm* p = localtime(&tt);
    if (!p) return "invalid-time";
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", p);
    return std::string(buf);
}

// Accepts epoch seconds OR a date: YYYY-MM-DD, YYYY-MM-DD HH:MM, YYYY-MM-DD HH:MM:SS.
// endOfDay: when only a date is given, use 23:59:59 instead of 00:00:00.
inline bool parseTime(const std::string& s, bool endOfDay, long long& out) {
    if (parseLL(s, out)) return out >= 0 && out <= 4000000000LL;
    int Y, M, D, h = 0, m = 0, sec = 0;
    char extra;
    int got = sscanf(s.c_str(), "%d-%d-%d %d:%d:%d %c", &Y, &M, &D, &h, &m, &sec, &extra);
    if (got < 3 || got > 6) return false;
    if (got == 3 && endOfDay) { h = 23; m = 59; sec = 59; }
    if (Y < 1970 || Y > 2100 || M < 1 || M > 12 || D < 1 || D > 31 || h < 0 || h > 23 || m < 0 || m > 59 || sec < 0 || sec > 59) return false;
    tm t = {};
    t.tm_year = Y - 1900; t.tm_mon = M - 1; t.tm_mday = D;
    t.tm_hour = h; t.tm_min = m; t.tm_sec = sec; t.tm_isdst = -1;
    time_t r = mktime(&t);
    if (r == (time_t)-1) return false;
    out = (long long)r;
    return true;
}

inline long long readTime(const std::string& prompt, bool endOfDay) {
    while (!gEof) {
        std::string s = trim(readLine(prompt));
        long long v;
        if (s.empty()) { ui::err("Input cannot be empty."); continue; }
        if (!parseTime(s, endOfDay, v)) { ui::err("Use YYYY-MM-DD, YYYY-MM-DD HH:MM, or epoch seconds."); continue; }
        return v;
    }
    return 0;
}

// Merge sort on an int array of ids: sorts by key[] descending, ties by id ascending. O(n log n)
inline void mergeSortByKey(int* a, int* tmp, int lo, int hi, const int* key) {
    if (hi - lo < 1) return;
    int mid = (lo + hi) / 2;
    mergeSortByKey(a, tmp, lo, mid, key);
    mergeSortByKey(a, tmp, mid + 1, hi, key);
    int i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) {
        bool takeLeft = key[a[i]] > key[a[j]] || (key[a[i]] == key[a[j]] && a[i] < a[j]);
        tmp[k++] = takeLeft ? a[i++] : a[j++];
    }
    while (i <= mid) tmp[k++] = a[i++];
    while (j <= hi) tmp[k++] = a[j++];
    for (k = lo; k <= hi; k++) a[k] = tmp[k];
}
#pragma once
