#pragma once
template <typename V>
class AVLTree {
    struct Node {
        long long key; V val; int h; Node* l, * r;
        Node(long long k, const V& v) : key(k), val(v), h(1), l(nullptr), r(nullptr) {}
    };
    Node* root;
    int count;

    static int ht(Node* n) { return n ? n->h : 0; }
    static int mx(int a, int b) { return a > b ? a : b; }
    static void upd(Node* n) { n->h = 1 + mx(ht(n->l), ht(n->r)); }
    static int bal(Node* n) { return n ? ht(n->l) - ht(n->r) : 0; }

    static Node* rotRight(Node* y) {
        Node* x = y->l; y->l = x->r; x->r = y;
        upd(y); upd(x); return x;
    }
    static Node* rotLeft(Node* x) {
        Node* y = x->r; x->r = y->l; y->l = x;
        upd(x); upd(y); return y;
    }
    static Node* rebalance(Node* n) {
        upd(n);
        int b = bal(n);
        if (b > 1) {                                  // left heavy
            if (bal(n->l) < 0) n->l = rotLeft(n->l);  // Left-Right case
            return rotRight(n);
        }
        if (b < -1) {                                 // right heavy
            if (bal(n->r) > 0) n->r = rotRight(n->r); // Right-Left case
            return rotLeft(n);
        }
        return n;
    }
    Node* ins(Node* n, long long k, const V& v, bool& ok) {
        if (!n) { ok = true; return new Node(k, v); }
        if (k < n->key) n->l = ins(n->l, k, v, ok);
        else if (k > n->key) n->r = ins(n->r, k, v, ok);
        else { ok = false; return n; }                // duplicate key
        return rebalance(n);
    }
    Node* del(Node* n, long long k, bool& ok) {
        if (!n) { ok = false; return nullptr; }
        if (k < n->key) n->l = del(n->l, k, ok);
        else if (k > n->key) n->r = del(n->r, k, ok);
        else {
            ok = true;
            if (!n->l || !n->r) {                     // 0 or 1 child
                Node* c = n->l ? n->l : n->r;
                delete n;
                return c;
            }
            Node* s = n->r;                           // two children: use inorder successor
            while (s->l) s = s->l;
            n->key = s->key; n->val = s->val;
            bool dummy;
            n->r = del(n->r, s->key, dummy);
        }
        return rebalance(n);
    }
    template <typename F>
    void walk(Node* n, long long lo, long long hi, F& f) const {
        if (!n) return;
        if (lo < n->key) walk(n->l, lo, hi, f);
        if (lo <= n->key && n->key <= hi) f(n->key, n->val);
        if (n->key < hi) walk(n->r, lo, hi, f);
    }
    static void destroy(Node* n) {
        if (!n) return;
        destroy(n->l); destroy(n->r); delete n;
    }
public:
    AVLTree() : root(nullptr), count(0) {}
    ~AVLTree() { destroy(root); }
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    bool insert(long long k, const V& v) { bool ok; root = ins(root, k, v, ok); if (ok) count++; return ok; }
    bool remove(long long k) { bool ok; root = del(root, k, ok); if (ok) count--; return ok; }
    V* find(long long k) const {
        Node* n = root;
        while (n) { if (k == n->key) return &n->val; n = (k < n->key) ? n->l : n->r; }
        return nullptr;
    }
    bool minKey(long long& k) const { if (!root) return false; Node* n = root; while (n->l) n = n->l; k = n->key; return true; }
    bool maxKey(long long& k) const { if (!root) return false; Node* n = root; while (n->r) n = n->r; k = n->key; return true; }
    template <typename F>
    void forEachInRange(long long lo, long long hi, F f) const { walk(root, lo, hi, f); }
    int size() const { return count; }
    int height() const { return ht(root); }
};
#pragma once
