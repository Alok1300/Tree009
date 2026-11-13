#include "BTree.h"
#include <algorithm>
#include <stdexcept>

BTree::BTree(int degree) : t_(degree) {
    if (degree < 2 || degree > 10) throw std::invalid_argument("Minimum degree must be between 2 and 10");
}

bool BTree::insert(int k, Tracer& tr, std::string& reason) {
    Tracer scratch;
    json p = json::array();
    if (root_ && root_->search(k, scratch, p)) {
        reason = "Key " + std::to_string(k) + " already exists. Duplicates are rejected because each index key must be unique.";
        tr.log("rejected", reason);
        return false;
    }
    if (!tr.snapshot) tr.snapshot = [this] { return getTreeStructure(); };
    tr.log("start", "Inserting key " + std::to_string(k) + ".", {{"key", k}}, true);
    if (!root_) {
        root_ = std::make_unique<BTreeNode>(t_, true, nextId_++);
        tr.log("create", "Tree is empty. Creating root node.", {{"nodeId", "node-" + std::to_string(root_->id)}});
    }
    if (root_->isFull()) {
        tr.log("warning", "Root is full (" + std::to_string(root_->keys.size()) + " keys). Tree height will grow.",
               {{"nodeId", "node-" + std::to_string(root_->id)}});
        auto s = std::make_unique<BTreeNode>(t_, false, nextId_++);
        s->children.push_back(std::move(root_));
        root_ = std::move(s);
        root_->splitChild(0, nextId_++, tr);
    }
    root_->insertNonFull(k, tr, nextId_);
    tr.log("done", "Tree updated successfully.", {}, true);
    return true;
}

bool BTree::search(int k, Tracer& tr, json& path) const {
    path = json::array();
    if (!root_) return false;
    return root_->search(k, tr, path);
}

std::vector<int> BTree::inorder() const {
    std::vector<int> out;
    if (root_) root_->traverse(out);
    return out;
}

json BTree::getTreeStructure() const {
    return root_ ? root_->toJson() : json(nullptr);
}

int BTree::getHeight() const {
    int h = 0;
    for (const BTreeNode* n = root_.get(); n; n = n->leaf ? nullptr : n->children[0].get()) ++h;
    return h;
}

static int countNodes(const BTreeNode* n) {
    int c = 1;
    for (auto& ch : n->children) c += countNodes(ch.get());
    return c;
}
int BTree::getNodeCount() const { return root_ ? countNodes(root_.get()) : 0; }
int BTree::getKeyCount() const { return static_cast<int>(inorder().size()); }

static bool check(const BTreeNode* n, bool isRoot, int t, int depth, int& leafDepth) {
    int nk = static_cast<int>(n->keys.size());
    if (nk > 2 * t - 1 || (!isRoot && nk < t - 1) || (isRoot && nk < 1)) return false;
    if (!std::is_sorted(n->keys.begin(), n->keys.end())) return false;
    if (n->leaf) {
        if (!n->children.empty()) return false;
        if (leafDepth < 0) leafDepth = depth;
        return leafDepth == depth;
    }
    if (static_cast<int>(n->children.size()) != nk + 1) return false;
    for (auto& c : n->children) if (!check(c.get(), false, t, depth + 1, leafDepth)) return false;
    return true;
}

bool BTree::validate() const {
    if (!root_) return true;
    int ld = -1;
    if (!check(root_.get(), true, t_, 0, ld)) return false;
    auto v = inorder();
    return std::adjacent_find(v.begin(), v.end()) == v.end() && std::is_sorted(v.begin(), v.end());
}

void BTree::reset() { root_.reset(); nextId_ = 1; }
