#pragma once
#include <iostream>
#include <fstream>
#include <string>
#include "AVLTree.h"
#include "HashTable.h"
#include "Queue.h"
#include "Utils.h"

struct TimeNode { long long t; TimeNode* next; };

struct UrlInfo {                       // all visits of one URL (newest first)
    TimeNode* head;
    int count;
    UrlInfo() : head(nullptr), count(0) {}
    ~UrlInfo() { while (head) { TimeNode* n = head; head = n->next; delete n; } }
    UrlInfo(const UrlInfo&) = delete;
    UrlInfo& operator=(const UrlInfo&) = delete;
    void add(long long t) { head = new TimeNode{ t, head }; count++; }
    void removeTime(long long t) {
        TimeNode* prev = nullptr, * n = head;
        while (n) {
            if (n->t == t) {
                if (prev) prev->next = n->next; else head = n->next;
                delete n; count--; return;
            }
            prev = n; n = n->next;
        }
    }
};

class History {
    AVLTree<std::string> byTime;
    HashTable<UrlInfo> byUrl;
    static const long long LO = -4000000000000000000LL, HI = 4000000000000000000LL;
public:
    History() : byUrl(1009) {}

    bool add(long long t, const std::string& url) {                       // O(log n)
        if (!byTime.insert(t, url)) return false;                          // duplicate time
        byUrl.getOrCreate(url)->add(t);
        return true;
    }
    bool lastTime(long long& t) const { return byTime.maxKey(t); }
    bool firstTime(long long& t) const { return byTime.minKey(t); }
    int size() const { return byTime.size(); }
    int uniqueUrls() const { return byUrl.size(); }
    int treeHeight() const { return byTime.height(); }
    int tableCapacity() const { return byUrl.capacity(); }

    // Shows the latest n visits, newest first, as a table.
    void printLatest(int n) const {
        int total = byTime.size();
        if (total == 0) { ui::info("History is empty."); return; }
        int cnt = total < n ? total : n, skip = total - cnt, idx = 0, w = 0;
        long long* times = new long long[cnt];
        std::string* urls = new std::string[cnt];
        byTime.forEachInRange(LO, HI, [&](long long k, const std::string& u) {
            if (idx++ >= skip) { times[w] = k; urls[w] = u; w++; }
            });
        ui::heading("Latest " + std::to_string(cnt) + " of " + std::to_string(total) + " visit(s), newest first");
        std::cout << "\n";
        const int cw[3] = { 5, 19, 42 };
        const std::string head[3] = { "No.", "Visited at", "URL" };
        ui::tableHead(head, cw, 3);
        for (int i = cnt - 1; i >= 0; i--) {
            std::string row[3] = { std::to_string(cnt - i), fmtTime(times[i]), urls[i] };
            ui::tableRow(row, cw, 3);
        }
        delete[] times; delete[] urls;
    }
    void search(const std::string& url) const {                            // O(1) average
        UrlInfo* u = byUrl.find(url);
        if (!u) { ui::warn("No history found for: " + url); return; }
        ui::boxTop("Search result");
        ui::boxLine("URL      : " + url);
        ui::boxLine("Visits   : " + std::to_string(u->count));
        ui::boxLine("Last seen: " + fmtTime(u->head->t));
        ui::boxBottom();
        std::cout << "\n";
        ui::heading(u->count > 10 ? "Most recent 10 visits" : "All visits (newest first)");
        std::cout << "\n";
        const int cw[2] = { 5, 19 };
        const std::string head[2] = { "No.", "Visited at" };
        ui::tableHead(head, cw, 2);
        int shown = 0;
        for (TimeNode* n = u->head; n && shown < 10; n = n->next, shown++) {
            std::string row[2] = { std::to_string(shown + 1), fmtTime(n->t) };
            ui::tableRow(row, cw, 2);
        }
    }
    // Deletes all history between lo and hi (inclusive). Returns number deleted. O(k log n)
    int deleteRange(long long lo, long long hi) {
        Queue<long long> keys;
        Queue<std::string> urls;
        byTime.forEachInRange(lo, hi, [&](long long k, const std::string& u) {
            keys.enqueue(k); urls.enqueue(u);
            });
        int removed = 0;
        long long k; std::string u;
        while (keys.dequeue(k) && urls.dequeue(u)) {
            byTime.remove(k);
            UrlInfo* info = byUrl.find(u);
            if (info) {
                info->removeTime(k);
                if (info->count == 0) byUrl.remove(u);
            }
            removed++;
        }
        return removed;
    }
    void save(std::ostream& out) const {
        byTime.forEachInRange(LO, HI, [&](long long k, const std::string& u) { out << k << " " << u << "\n"; });
    }
    int load(std::istream& in) {
        int n = 0;
        std::string line;
        while (std::getline(in, line)) {
            line = trim(line);
            size_t sp = line.find(' ');
            if (sp == std::string::npos) continue;
            long long t;
            if (!parseLL(line.substr(0, sp), t)) continue;
            std::string url = trim(line.substr(sp + 1));
            if (url.empty()) continue;
            if (add(t, url)) n++;
        }
        return n;
    }
};
