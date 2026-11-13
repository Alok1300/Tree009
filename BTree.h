#pragma once
#include "BTreeNode.h"

class BTree {
public:
    explicit BTree(int degree);  // throws std::invalid_argument if degree not in [2,10]

    // Returns false (and fills reason) for duplicates.
    bool insert(int k, Tracer& tr, std::string& reason);
    bool search(int k, Tracer& tr, json& path) const;
    std::vector<int> inorder() const;
    json getTreeStructure() const;
    int getHeight() const;      // number of levels, 0 when empty
    int getNodeCount() const;
    int getKeyCount() const;
    int getDegree() const { return t_; }
    int getMaxKeys() const { return 2 * t_ - 1; }
    bool validate() const;      // checks all B-Tree invariants
    void reset();

private:
    int t_;
    int nextId_ = 1;
    std::unique_ptr<BTreeNode> root_;
};
