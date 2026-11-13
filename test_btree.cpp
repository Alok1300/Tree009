#include "BTree.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <random>

static bool ins(BTree& t, int k) { Tracer tr; std::string r; return t.insert(k, tr, r); }

int main() {
    { BTree t(3); for (int k : {10, 20, 5, 6, 12, 30, 7, 17}) assert(ins(t, k));
      assert((t.inorder() == std::vector<int>{5, 6, 7, 10, 12, 17, 20, 30}));
      assert(t.validate() && t.getHeight() == 2 && t.getNodeCount() == 3);
      assert(!ins(t, 12)); }
    for (int d = 2; d <= 5; ++d) {
        BTree a(d), b(d), c(d); std::mt19937 g(d);
        std::vector<int> v; for (int i = -500; i < 500; ++i) v.push_back(i);
        for (int k : v) { bool ok = ins(a, k); assert(ok && a.validate()); }
        for (auto it = v.rbegin(); it != v.rend(); ++it) { bool ok = ins(b, *it); assert(ok && b.validate()); }
        std::shuffle(v.begin(), v.end(), g);
        for (int k : v) { bool ok = ins(c, k); assert(ok && c.validate()); }
        assert(a.getKeyCount() == 1000 && c.inorder() == a.inorder());
        Tracer tr; json p; assert(c.search(-500, tr, p)); assert(!c.search(5000, tr, p));
    }
    BTree e(2); Tracer tr; json p; assert(!e.search(1, tr, p) && e.getHeight() == 0);
    bool threw = false; try { BTree bad(1); } catch (const std::invalid_argument&) { threw = true; }
    assert(threw);
    std::cout << "All tests passed\n";
}
