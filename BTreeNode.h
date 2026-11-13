#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// Collects comparison counts and step-by-step events for one operation.
struct Tracer {
    int comparisons = 0;
    std::vector<json> events;
    std::function<json()> snapshot;  // returns current tree JSON (may be empty)
    void log(const std::string& type, const std::string& message,
             json extra = json::object(), bool withSnapshot = false);
};

class BTreeNode {
public:
    std::vector<int> keys;
    std::vector<std::unique_ptr<BTreeNode>> children;
    bool leaf;
    int t;   // minimum degree
    int id;  // stable id used by the frontend

    BTreeNode(int t, bool leaf, int id) : leaf(leaf), t(t), id(id) {}

    bool isFull() const { return static_cast<int>(keys.size()) == 2 * t - 1; }
    void traverse(std::vector<int>& out) const;               // inorder
    bool search(int k, Tracer& tr, json& path) const;         // records path
    void splitChild(int i, int newId, Tracer& tr);            // child i must be full
    void insertNonFull(int k, Tracer& tr, int& idCounter);    // this node must not be full
    json toJson() const;
};
