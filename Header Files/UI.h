// UI.h - Console presentation layer (screen clearing, colours, boxes, tables, menus).
// Pure output helpers: contains NO data-structure logic and uses NO STL containers.
//
// Works on Windows (cls + ANSI colours + UTF-8 box characters) and Linux/macOS (clear).
// If your console shows garbage instead of lines, compile with -DUI_ASCII for plain ASCII.
#pragma once
#include <iostream>
#include <string>
#include <cstdlib>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#define UI_ISATTY(fd) _isatty(fd)
#else
#include <unistd.h>
#define UI_ISATTY(fd) isatty(fd)
#endif
namespace ui {

    // ---------- state ----------
    inline bool gTty = false;   // is stdout a real terminal?
    inline bool gColor = false;   // may we use ANSI colours?
    const int W = 72;             // width of every screen

    // ---------- glyphs (written as byte escapes so the source file encoding never matters) ----------
#ifdef UI_ASCII
    const char* const DH = "=";  const char* const DV = "|";
    const char* const DTL = "+"; const char* const DTR = "+";
    const char* const DBL = "+"; const char* const DBR = "+";
    const char* const H = "-";   const char* const V = "|";
    const char* const TL = "+";  const char* const TR = "+";
    const char* const BL = "+";  const char* const BR = "+";
    const char* const FULL = "#"; const char* const EMPTY = ".";
    const char* const DOT = "*"; const char* const CRUMB = ">";
    const char* const TREE = "`-";
#else
    const char* const DH = "\xE2\x95\x90";  const char* const DV = "\xE2\x95\x91";
    const char* const DTL = "\xE2\x95\x94"; const char* const DTR = "\xE2\x95\x97";
    const char* const DBL = "\xE2\x95\x9A"; const char* const DBR = "\xE2\x95\x9D";
    const char* const H = "\xE2\x94\x80";   const char* const V = "\xE2\x94\x82";
    const char* const TL = "\xE2\x94\x8C";  const char* const TR = "\xE2\x94\x90";
    const char* const BL = "\xE2\x94\x94";  const char* const BR = "\xE2\x94\x98";
    const char* const FULL = "\xE2\x96\x88"; const char* const EMPTY = "\xE2\x96\x91";
    const char* const DOT = "\xE2\x80\xA2";  const char* const CRUMB = "\xE2\x80\xBA";
    const char* const TREE = "\xE2\x94\x94\xE2\x94\x80";
#endif

    // ---------- colours ----------
    const char* const C_RESET = "\033[0m";
    const char* const C_BOLD = "\033[1m";
    const char* const C_DIM = "\033[2m";
    const char* const C_RED = "\033[91m";
    const char* const C_GREEN = "\033[92m";
    const char* const C_YELLOW = "\033[93m";
    const char* const C_BLUE = "\033[94m";
    const char* const C_CYAN = "\033[96m";
    const char* const C_WHITE = "\033[97m";

    inline std::string paint(const std::string& s, const char* code) {
        return gColor ? std::string(code) + s + C_RESET : s;
    }
    inline std::string paint2(const std::string& s, const char* a, const char* b) {
        return gColor ? std::string(a) + b + s + C_RESET : s;
    }

    // ---------- setup ----------
    inline void init() {
        gTty = UI_ISATTY(1) != 0;
#ifdef _WIN32
        if (gTty) {
            SetConsoleOutputCP(65001);                          // UTF-8 for box characters
            HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
            DWORD mode = 0;
            if (h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode))
                gColor = SetConsoleMode(h, mode | 0x0004) != 0;  // ENABLE_VIRTUAL_TERMINAL_PROCESSING
        }
#else
        gColor = gTty;
#endif
    }

    inline void clear() {
        if (!gTty) { std::cout << "\n"; return; }   // keeps piped/logged output readable
        std::cout.flush();
#ifdef _WIN32
        std::system("cls");
#else
        std::system("clear");
#endif
    }

    // ---------- string helpers ----------
    inline std::string rep(const char* s, int n) {
        std::string r;
        for (int i = 0; i < n; i++) r += s;
        return r;
    }

    // Visible width: ignores ANSI colour codes and counts UTF-8 characters once.
    inline int visLen(const std::string& s) {
        int n = 0;
        for (size_t i = 0; i < s.size(); i++) {
            unsigned char c = (unsigned char)s[i];
            if (c == 0x1B) { while (i < s.size() && s[i] != 'm') i++; continue; }
            if ((c & 0xC0) != 0x80) n++;
        }
        return n;
    }

    inline std::string padRight(const std::string& s, int w) {
        int v = visLen(s);
        return v >= w ? s : s + std::string(w - v, ' ');
    }
    inline std::string center(const std::string& s, int w) {
        int v = visLen(s);
        if (v >= w) return s;
        int left = (w - v) / 2;
        return std::string(left, ' ') + s + std::string(w - v - left, ' ');
    }
    // Shortens PLAIN text (no colour codes) with "..." and pads to width w.
    inline std::string fit(const std::string& s, int w) {
        if (visLen(s) <= w) return padRight(s, w);   // measures visible characters, so bars/box glyphs are safe
        if (w <= 3) return s.substr(0, w);
        return s.substr(0, w - 3) + "...";
    }
    inline std::string num(long long v) { return std::to_string(v); }

    // ---------- screen furniture ----------
    inline void banner() {
        std::cout << "\n  " << paint(std::string(DTL) + rep(DH, W - 2) + DTR, C_CYAN) << "\n";
        std::cout << "  " << paint(DV, C_CYAN)
            << paint2(center("WEB BROWSER HISTORY & CACHE SIMULATOR", W - 2), C_BOLD, C_WHITE)
            << paint(DV, C_CYAN) << "\n";
        std::cout << "  " << paint(DV, C_CYAN)
            << paint(center("Air University  " + std::string(DOT) + "  CS 216L Data Structures  " + DOT + "  P18 / G01", W - 2), C_DIM)
            << paint(DV, C_CYAN) << "\n";
        std::cout << "  " << paint(std::string(DBL) + rep(DH, W - 2) + DBR, C_CYAN) << "\n";
    }

    inline void rule() { std::cout << "  " << paint(rep(H, W), C_DIM) << "\n"; }

    // One-line status bar shown on every screen.
    inline void status(const std::string& text) {
        std::cout << "  " << paint2(" " + text + " ", C_BOLD, C_GREEN) << "\n";
        rule();
    }

    // Breadcrumb: crumb("Main Menu", "History", "Search")
    inline void crumb(const std::string& a, const std::string& b = "", const std::string& c = "") {
        std::string s = paint(a, C_DIM);
        if (!b.empty()) s += paint(std::string(" ") + CRUMB + " ", C_DIM) + (c.empty() ? paint2(b, C_BOLD, C_CYAN) : paint(b, C_DIM));
        if (!c.empty()) s += paint(std::string(" ") + CRUMB + " ", C_DIM) + paint2(c, C_BOLD, C_CYAN);
        if (b.empty()) s = paint2(a, C_BOLD, C_CYAN);
        std::cout << "\n  " << s << "\n\n";
    }

    // Section heading inside a screen
    inline void heading(const std::string& t) {
        std::cout << "  " << paint2(t, C_BOLD, C_YELLOW) << "\n";
    }

    // ---------- menu ----------
    struct Item { int key; const char* label; const char* desc; };

    inline void menu(const Item* items, int n, const char* zeroLabel) {
        for (int i = 0; i < n; i++) {
            std::cout << "   " << paint2("[" + std::to_string(items[i].key) + "]", C_BOLD, C_CYAN) << "  "
                << padRight(items[i].label, 26) << paint(items[i].desc, C_DIM) << "\n";
        }
        std::cout << "\n   " << paint2("[0]", C_BOLD, C_RED) << "  " << zeroLabel << "\n\n";
        rule();
    }

    // ---------- boxes (key/value panels) ----------
    inline void boxTop(const std::string& title = "") {
        std::string t = title.empty() ? "" : " " + title + " ";
        std::cout << "  " << paint(std::string(TL) + H, C_DIM) << paint2(t, C_BOLD, C_WHITE)
            << paint(rep(H, W - 3 - visLen(t)) + TR, C_DIM) << "\n";
    }
    inline void boxLine(const std::string& text) {
        std::cout << "  " << paint(V, C_DIM) << " " << padRight(text, W - 4) << " " << paint(V, C_DIM) << "\n";
    }
    inline void boxBottom() { std::cout << "  " << paint(std::string(BL) + rep(H, W - 2) + BR, C_DIM) << "\n"; }

    // ---------- messages ----------
    inline void tag(const char* label, const char* colour, const std::string& msg) {
        std::cout << "  " << paint2(std::string("[") + label + "]", C_BOLD, colour) << " " << msg << "\n";
    }
    inline void ok(const std::string& m) { tag(" OK ", C_GREEN, m); }
    inline void err(const std::string& m) { tag("FAIL", C_RED, m); }
    inline void warn(const std::string& m) { tag("WARN", C_YELLOW, m); }
    inline void info(const std::string& m) { tag("INFO", C_BLUE, m); }
    inline void note(const std::string& m) { std::cout << "         " << paint(m, C_DIM) << "\n"; }   // continuation line

    // ---------- tables ----------
    // Header + rule. widths[] are column widths (plain text only).
    inline void tableHead(const std::string* heads, const int* w, int n) {
        std::string line = "  ", under = "  ";
        for (int i = 0; i < n; i++) {
            line += paint2(fit(heads[i], w[i]), C_BOLD, C_WHITE) + "  ";
            under += rep(H, w[i]) + "  ";
        }
        std::cout << line << "\n" << paint(under, C_DIM) << "\n";
    }
    inline void tableRow(const std::string* cells, const int* w, int n, const char* colour = nullptr) {
        std::string line = "  ";
        for (int i = 0; i < n; i++) {
            std::string c = fit(cells[i], w[i]);
            line += (colour ? paint(c, colour) : c) + "  ";
        }
        std::cout << line << "\n";
    }

    // Progress / frequency bar:  [#####.....]
    inline std::string bar(int value, int maxValue, int width) {
        int f = maxValue > 0 ? (int)((long long)value * width / maxValue) : 0;
        if (value > 0 && f == 0) f = 1;
        if (f > width) f = width;
        return rep(FULL, f) + rep(EMPTY, width - f);
    }

}  // namespace ui
