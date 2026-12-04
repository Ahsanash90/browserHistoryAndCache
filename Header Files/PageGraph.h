// PageGraph.h - Directed graph of web pages (edge A->B means page A links to page B).
// Adjacency lists + hash table (url -> id). BFS crawler up to depth K, rank by in-links.
#pragma once
#include <iostream>
#include <fstream>
#include <string>
#include "HashTable.h"
#include "Queue.h"
#include "Utils.h"

class PageGraph {
    struct Edge { int to; Edge* next; };
    std::string* names;
    Edge** adj;
    int* indeg;
    int n, cap, edges;
    HashTable<int> ids;

    void grow() {
        int nc = cap * 2;
        std::string* nn = new std::string[nc];
        Edge** na = new Edge * [nc]();
        int* ni = new int[nc]();
        for (int i = 0; i < n; i++) { nn[i] = names[i]; na[i] = adj[i]; ni[i] = indeg[i]; }
        delete[] names; delete[] adj; delete[] indeg;
        names = nn; adj = na; indeg = ni; cap = nc;
    }
public:
    PageGraph() : names(new std::string[64]), adj(new Edge* [64]()), indeg(new int[64]()),
        n(0), cap(64), edges(0), ids(257) {
    }
    ~PageGraph() {
        for (int i = 0; i < n; i++) {
            Edge* e = adj[i];
            while (e) { Edge* nx = e->next; delete e; e = nx; }
        }
        delete[] names; delete[] adj; delete[] indeg;
    }
    PageGraph(const PageGraph&) = delete;
    PageGraph& operator=(const PageGraph&) = delete;

    int addPage(const std::string& url) {                  // O(1) average
        bool created;
        int* p = ids.getOrCreate(url, &created);
        if (created) {
            if (n == cap) grow();
            names[n] = url; adj[n] = nullptr; indeg[n] = 0;
            *p = n++;
        }
        return *p;
    }
    int find(const std::string& url) const { int* p = ids.find(url); return p ? *p : -1; }

    bool addLink(const std::string& from, const std::string& to) {   // O(out-degree)
        if (from == to) return false;
        int a = addPage(from), b = addPage(to);
        for (Edge* e = adj[a]; e; e = e->next) if (e->to == b) return false;  // already exists
        adj[a] = new Edge{ b, adj[a] };
        indeg[b]++;
        edges++;
        return true;
    }
    int pages() const { return n; }
    int links() const { return edges; }

    // Ranks the given page ids by incoming links (merge sort) and prints the top 'limit' as a table.
    void printRanked(int* list, int count, int limit) const {
        if (count == 0) { ui::info("No pages to rank."); return; }
        int* tmp = new int[count];
        mergeSortByKey(list, tmp, 0, count - 1, indeg);
        delete[] tmp;
        int shown = count < limit ? count : limit;
        int maxIn = indeg[list[0]];
        const int cw[4] = { 5, 38, 9, 12 };
        const std::string head[4] = { "Rank", "Page", "In-links", "" };
        ui::tableHead(head, cw, 4);
        for (int i = 0; i < shown; i++) {
            std::string row[4] = { std::to_string(i + 1), names[list[i]], std::to_string(indeg[list[i]]), ui::bar(indeg[list[i]], maxIn, 10) };
            ui::tableRow(row, cw, 4, i == 0 ? ui::C_GREEN : nullptr);
        }
    }
    void rankAll(int limit) const {
        if (n == 0) { ui::info("The link graph is empty."); return; }
        int* all = new int[n];
        for (int i = 0; i < n; i++) all[i] = i;
        printRanked(all, n, limit);
        delete[] all;
    }
    // BFS crawler: visits pages reachable from start within depth K. Pages are shown grouped by depth.
    void crawl(const std::string& start, int K) const {
        int s = find(start);
        if (s < 0) { ui::warn("Page not found in the link graph: " + start); return; }
        struct Item { int id, depth; };
        bool* seen = new bool[n]();
        int* found = new int[n];
        int fc = 0, lastDepth = -1;
        Queue<Item> q;
        q.enqueue(Item{ s, 0 });
        seen[s] = true;
        Item cur;
        while (q.dequeue(cur)) {
            found[fc++] = cur.id;
            if (cur.depth != lastDepth) {
                lastDepth = cur.depth;
                std::cout << "\n  " << ui::paint2(cur.depth == 0 ? "Depth 0 (start)" : "Depth " + std::to_string(cur.depth), ui::C_BOLD, ui::C_YELLOW) << "\n";
            }
            std::cout << "    " << ui::TREE << " " << names[cur.id] << "\n";
            if (cur.depth == K) continue;
            for (Edge* e = adj[cur.id]; e; e = e->next)
                if (!seen[e->to]) { seen[e->to] = true; q.enqueue(Item{ e->to, cur.depth + 1 }); }
        }
        std::cout << "\n";
        ui::ok("Crawled " + std::to_string(fc) + " page(s) within depth " + std::to_string(K) + ".");
        std::cout << "\n";
        ui::heading("Crawled pages ranked by incoming links (top 10)");
        std::cout << "\n";
        printRanked(found, fc, 10);
        delete[] seen; delete[] found;
    }
    void save(std::ostream& out) const {
        for (int i = 0; i < n; i++)
            for (Edge* e = adj[i]; e; e = e->next) out << names[i] << " " << names[e->to] << "\n";
    }
    int load(std::istream& in) {
        int c = 0;
        std::string line;
        while (std::getline(in, line)) {
            line = trim(line);
            size_t sp = line.find(' ');
            if (sp == std::string::npos) continue;
            if (addLink(trim(line.substr(0, sp)), trim(line.substr(sp + 1)))) c++;
        }
        return c;
    }
};
