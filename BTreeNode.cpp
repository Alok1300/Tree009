#include "BTreeNode.h"
#include <algorithm>

void Tracer::log(const std::string& type, const std::string& message, json extra, bool withSnapshot) {
    json e = extra.is_object() ? extra : json::object();
    e["step"] = events.size() + 1;
    e["type"] = type;
    e["message"] = message;
    if (withSnapshot && snapshot) e["tree"] = snapshot();
    events.push_back(std::move(e));
}

static std::string fmt(const std::vector<int>& v) {
    std::string s = "[";
    for (size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + std::to_string(v[i]);
    return s + "]";
}

void BTreeNode::traverse(std::vector<int>& out) const {
    for (size_t i = 0; i < keys.size(); ++i) {
        if (!leaf) children[i]->traverse(out);
        out.push_back(keys[i]);
    }
    if (!leaf) children[keys.size()]->traverse(out);
}

bool BTreeNode::search(int k, Tracer& tr, json& path) const {
    size_t i = 0;
    while (i < keys.size()) {
        ++tr.comparisons;
        if (k > keys[i]) ++i; else break;
    }
    bool found = false;
    if (i < keys.size()) { ++tr.comparisons; found = (keys[i] == k); }
    json step = {{"nodeId", "node-" + std::to_string(id)}, {"keys", keys},
                 {"index", i}, {"found", found}, {"leaf", leaf}};
    if (!found && !leaf) step["nextChild"] = "node-" + std::to_string(children[i]->id);
    path.push_back(step);
    if (found) return true;
    if (leaf) return false;
    return children[i]->search(k, tr, path);
}

void BTreeNode::splitChild(int i, int newId, Tracer& tr) {
    BTreeNode* y = children[i].get();
    auto z = std::make_unique<BTreeNode>(t, y->leaf, newId);
    int median = y->keys[t - 1];
    z->keys.assign(y->keys.begin() + t, y->keys.end());
    if (!y->leaf) {
        for (int j = t; j <= 2 * t - 1; ++j) z->children.push_back(std::move(y->children[j]));
        y->children.resize(t);
    }
    y->keys.resize(t - 1);
    int leftId = y->id, rightId = z->id;
    children.insert(children.begin() + i + 1, std::move(z));
    keys.insert(keys.begin() + i, median);
    tr.log("split", "Median key " + std::to_string(median) + " promoted to parent node-" +
           std::to_string(id) + ". Created left node-" + std::to_string(leftId) +
           " and right node-" + std::to_string(rightId) + ".",
           {{"nodeId", "node-" + std::to_string(id)}, {"median", median},
            {"leftId", "node-" + std::to_string(leftId)}, {"rightId", "node-" + std::to_string(rightId)}}, true);
}

void BTreeNode::insertNonFull(int k, Tracer& tr, int& idCounter) {
    std::string nid = "node-" + std::to_string(id);
    int i = static_cast<int>(keys.size()) - 1;
    while (i >= 0) {
        ++tr.comparisons;
        if (keys[i] > k) --i; else break;
    }
    if (leaf) {
        tr.log("visit", "Reached leaf " + nid + " " + fmt(keys) + ". Inserting " + std::to_string(k) + " in sorted position.",
               {{"nodeId", nid}, {"keys", keys}});
        keys.insert(keys.begin() + i + 1, k);
        tr.log("insert", "Inserted key " + std::to_string(k) + " into " + nid + ".",
               {{"nodeId", nid}, {"key", k}}, true);
        return;
    }
    ++i;
    tr.log("visit", "At " + nid + " " + fmt(keys) + ". Key " + std::to_string(k) + " belongs in child " +
           std::to_string(i) + ".", {{"nodeId", nid}, {"keys", keys}, {"childIndex", i}});
    if (children[i]->isFull()) {
        tr.log("warning", "Node is full (" + std::to_string(children[i]->keys.size()) + " keys). Splitting node-" +
               std::to_string(children[i]->id) + ".", {{"nodeId", "node-" + std::to_string(children[i]->id)}});
        splitChild(i, idCounter++, tr);
        ++tr.comparisons;
        if (keys[i] < k) ++i;
    }
    children[i]->insertNonFull(k, tr, idCounter);
}

json BTreeNode::toJson() const {
    json c = json::array();
    for (auto& ch : children) c.push_back(ch->toJson());
    return {{"id", "node-" + std::to_string(id)}, {"keys", keys}, {"leaf", leaf}, {"children", c}};
}
