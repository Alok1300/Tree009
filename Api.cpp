#include "Api.h"
#include "BTree.h"
#include <chrono>
#include <climits>
#include <map>
#include <mutex>
#include <random>
#include <unordered_map>

namespace {
using Clock = std::chrono::steady_clock;

struct Session { std::unique_ptr<BTree> tree; std::mutex m; };
std::map<std::string, std::shared_ptr<Session>> g_sessions;
std::mutex g_sessionsMutex;

long long microsSince(Clock::time_point s) {
    return std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - s).count();
}

void send(httplib::Response& res, int status, const json& body) {
    res.status = status;
    res.set_content(body.dump(), "application/json");
}
void fail(httplib::Response& res, int status, const std::string& msg) {
    send(res, status, {{"success", false}, {"error", msg}});
}

bool parseBody(const httplib::Request& req, httplib::Response& res, json& out) {
    out = json::parse(req.body, nullptr, false);
    if (out.is_discarded() || !out.is_object()) { fail(res, 400, "Request body must be a valid JSON object"); return false; }
    return true;
}

bool readInt(const json& v, int& out) {
    if (!v.is_number_integer()) return false;
    long long x = v.get<long long>();
    if (x < INT_MIN || x > INT_MAX) return false;
    out = static_cast<int>(x);
    return true;
}

std::shared_ptr<Session> findSession(const std::string& id) {
    std::lock_guard<std::mutex> g(g_sessionsMutex);
    auto it = g_sessions.find(id);
    return it == g_sessions.end() ? nullptr : it->second;
}

std::string newId() {
    static std::mt19937_64 rng{std::random_device{}()};
    static const char* hex = "0123456789abcdef";
    std::string s = "s-";
    for (int i = 0; i < 12; ++i) s += hex[rng() % 16];
    return s;
}

json statsJson(const BTree& t) {
    return {{"keys", t.getKeyCount()}, {"nodes", t.getNodeCount()}, {"height", t.getHeight()},
            {"degree", t.getDegree()}, {"maxKeys", t.getMaxKeys()}, {"minKeysNonRoot", t.getDegree() - 1},
            {"maxChildren", 2 * t.getDegree()}, {"valid", t.validate()}};
}

// Resolves sessionId from body; sends the error response and returns null on failure.
std::shared_ptr<Session> sessionFrom(const json& b, httplib::Response& res) {
    if (!b.contains("sessionId") || !b["sessionId"].is_string()) { fail(res, 400, "sessionId (string) is required"); return nullptr; }
    auto s = findSession(b["sessionId"].get<std::string>());
    if (!s) fail(res, 404, "Session not found. Create a tree first.");
    return s;
}

// ---- Student database simulation (B-Tree indexes Student ID only) ----
struct Student { int id; std::string name, department; int semester; };
std::vector<Student> g_students;              // "table" in insertion order
std::unordered_map<int, size_t> g_rowOfId;    // index entry -> row position
std::unique_ptr<BTree> g_index;
std::mutex g_dbMutex;

void dbInsert(const Student& s) {
    Tracer tr; std::string r;
    g_index->insert(s.id, tr, r);
    g_rowOfId[s.id] = g_students.size();
    g_students.push_back(s);
}
void dbInit() {
    g_index = std::make_unique<BTree>(2);
    g_students.clear(); g_rowOfId.clear();
    for (auto& s : std::vector<Student>{{101,"Rahul","CSE",3},{102,"Aman","ECE",2},{103,"Priya","CSE",4},{104,"Rohan","IT",3},
                                        {105,"Neha","CSE",2},{106,"Arjun","ECE",4},{107,"Karan","IT",3},{108,"Simran","CSE",5}})
        dbInsert(s);
}
json studentJson(const Student& s) {
    return {{"id", s.id}, {"name", s.name}, {"department", s.department}, {"semester", s.semester}};
}
json dbSnapshot() {
    json rows = json::array();
    for (auto& s : g_students) rows.push_back(studentJson(s));
    return {{"students", rows}, {"tree", g_index->getTreeStructure()}, {"stats", statsJson(*g_index)}};
}
}  // namespace

void registerRoutes(httplib::Server& svr) {
    dbInit();
    svr.set_default_headers({{"Access-Control-Allow-Origin", "*"},
                             {"Access-Control-Allow-Methods", "GET, POST, OPTIONS"},
                             {"Access-Control-Allow-Headers", "Content-Type"}});
    svr.Options(".*", [](const httplib::Request&, httplib::Response& res) { res.status = 204; });
    svr.set_exception_handler([](const httplib::Request&, httplib::Response& res, std::exception_ptr) { fail(res, 500, "Internal server error"); });
    svr.set_error_handler([](const httplib::Request&, httplib::Response& res) {
        if (res.body.empty()) fail(res, res.status, "Request failed"); });

    svr.Get("/api/health", [](const httplib::Request&, httplib::Response& res) { send(res, 200, {{"success", true}, {"status", "ok"}}); });

    svr.Post("/api/tree/create", [](const httplib::Request& req, httplib::Response& res) {
        json b; if (!parseBody(req, res, b)) return;
        int degree = 3;
        if (b.contains("degree") && !readInt(b["degree"], degree)) return fail(res, 400, "degree must be an integer");
        std::string id = b.contains("sessionId") && b["sessionId"].is_string() ? b["sessionId"].get<std::string>() : newId();
        auto s = std::make_shared<Session>();
        try { s->tree = std::make_unique<BTree>(degree); }
        catch (const std::invalid_argument& e) { return fail(res, 400, e.what()); }
        { std::lock_guard<std::mutex> g(g_sessionsMutex); g_sessions[id] = s; }
        send(res, 201, {{"success", true}, {"message", "B-Tree created successfully"}, {"degree", degree}, {"sessionId", id},
                        {"stats", statsJson(*s->tree)}});
    });

    svr.Post("/api/tree/insert", [](const httplib::Request& req, httplib::Response& res) {
        json b; if (!parseBody(req, res, b)) return;
        auto s = sessionFrom(b, res); if (!s) return;
        int key; if (!b.contains("key") || !readInt(b["key"], key)) return fail(res, 400, "key must be a 32-bit integer");
        std::lock_guard<std::mutex> g(s->m);
        auto t0 = Clock::now();
        Tracer tr; std::string reason;
        bool ok = s->tree->insert(key, tr, reason);
        long long us = microsSince(t0);
        send(res, ok ? 200 : 409, {{"success", ok}, {"message", ok ? "Inserted key " + std::to_string(key) : reason},
             {"tree", s->tree->getTreeStructure()}, {"events", tr.events}, {"stats", statsJson(*s->tree)},
             {"comparisons", tr.comparisons}, {"executionTimeMicros", us}});
    });

    svr.Post("/api/tree/insert-batch", [](const httplib::Request& req, httplib::Response& res) {
        json b; if (!parseBody(req, res, b)) return;
        auto s = sessionFrom(b, res); if (!s) return;
        if (!b.contains("keys") || !b["keys"].is_array()) return fail(res, 400, "keys must be an array of integers");
        if (b["keys"].size() > 10000) return fail(res, 400, "At most 10000 keys per batch");
        std::vector<int> keys;
        for (auto& v : b["keys"]) { int k; if (!readInt(v, k)) return fail(res, 400, "All keys must be 32-bit integers"); keys.push_back(k); }
        bool detailed = keys.size() <= 50;  // snapshots in events are skipped for big batches
        std::lock_guard<std::mutex> g(s->m);
        auto t0 = Clock::now();
        json results = json::array(), events = json::array();
        int comparisons = 0, inserted = 0;
        for (int k : keys) {
            Tracer tr;
            if (!detailed) tr.snapshot = nullptr;
            std::string reason;
            bool ok;
            if (detailed) ok = s->tree->insert(k, tr, reason);
            else { tr.snapshot = [] { return json(nullptr); }; ok = s->tree->insert(k, tr, reason); }
            comparisons += tr.comparisons; inserted += ok;
            results.push_back({{"key", k}, {"inserted", ok}, {"message", ok ? "Inserted" : reason}, {"comparisons", tr.comparisons}});
            if (detailed) for (auto& e : tr.events) { e["key"] = k; events.push_back(e); }
        }
        long long us = microsSince(t0);
        send(res, 200, {{"success", true}, {"inserted", inserted}, {"rejected", (int)keys.size() - inserted}, {"results", results},
             {"tree", s->tree->getTreeStructure()}, {"events", events}, {"stats", statsJson(*s->tree)},
             {"comparisons", comparisons}, {"executionTimeMicros", us}});
    });

    svr.Post("/api/tree/search", [](const httplib::Request& req, httplib::Response& res) {
        json b; if (!parseBody(req, res, b)) return;
        auto s = sessionFrom(b, res); if (!s) return;
        int key; if (!b.contains("key") || !readInt(b["key"], key)) return fail(res, 400, "key must be a 32-bit integer");
        std::lock_guard<std::mutex> g(s->m);
        auto t0 = Clock::now();
        Tracer tr; json path;
        bool found = s->tree->search(key, tr, path);
        long long us = microsSince(t0);
        json visited = json::array(); for (auto& p : path) visited.push_back(p["nodeId"]);
        send(res, 200, {{"success", true}, {"found", found},
             {"message", found ? "Key " + std::to_string(key) + " successfully found in the B-Tree." : "Key not found in the B-Tree."},
             {"path", path}, {"visitedNodes", visited}, {"comparisons", tr.comparisons},
             {"tree", s->tree->getTreeStructure()}, {"stats", statsJson(*s->tree)}, {"executionTimeMicros", us}});
    });

    auto sessionFromQuery = [](const httplib::Request& req, httplib::Response& res) -> std::shared_ptr<Session> {
        if (!req.has_param("sessionId")) { fail(res, 400, "sessionId query parameter is required"); return nullptr; }
        auto s = findSession(req.get_param_value("sessionId"));
        if (!s) fail(res, 404, "Session not found. Create a tree first.");
        return s;
    };

    svr.Get("/api/tree/structure", [=](const httplib::Request& req, httplib::Response& res) {
        auto s = sessionFromQuery(req, res); if (!s) return;
        std::lock_guard<std::mutex> g(s->m);
        send(res, 200, {{"success", true}, {"tree", s->tree->getTreeStructure()}, {"stats", statsJson(*s->tree)}});
    });
    svr.Get("/api/tree/stats", [=](const httplib::Request& req, httplib::Response& res) {
        auto s = sessionFromQuery(req, res); if (!s) return;
        std::lock_guard<std::mutex> g(s->m);
        send(res, 200, {{"success", true}, {"stats", statsJson(*s->tree)}});
    });
    svr.Get("/api/tree/traverse", [=](const httplib::Request& req, httplib::Response& res) {
        auto s = sessionFromQuery(req, res); if (!s) return;
        std::lock_guard<std::mutex> g(s->m);
        send(res, 200, {{"success", true}, {"inorder", s->tree->inorder()}});
    });

    svr.Post("/api/tree/reset", [](const httplib::Request& req, httplib::Response& res) {
        json b; if (!parseBody(req, res, b)) return;
        auto s = sessionFrom(b, res); if (!s) return;
        std::lock_guard<std::mutex> g(s->m);
        s->tree->reset();
        send(res, 200, {{"success", true}, {"message", "Tree reset successfully"}, {"tree", nullptr}, {"stats", statsJson(*s->tree)}});
    });

    // ---- Database simulation ----
    svr.Get("/api/database/students", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> g(g_dbMutex);
        json d = dbSnapshot(); d["success"] = true; send(res, 200, d);
    });
    svr.Post("/api/database/insert", [](const httplib::Request& req, httplib::Response& res) {
        json b; if (!parseBody(req, res, b)) return;
        Student st; 
        if (!b.contains("studentId") || !readInt(b["studentId"], st.id)) return fail(res, 400, "studentId must be an integer");
        if (!b.contains("name") || !b["name"].is_string() || b["name"].get<std::string>().empty()) return fail(res, 400, "name is required");
        if (!b.contains("department") || !b["department"].is_string()) return fail(res, 400, "department is required");
        if (!b.contains("semester") || !readInt(b["semester"], st.semester)) return fail(res, 400, "semester must be an integer");
        st.name = b["name"]; st.department = b["department"];
        std::lock_guard<std::mutex> g(g_dbMutex);
        if (g_rowOfId.count(st.id)) return fail(res, 409, "Student ID " + std::to_string(st.id) + " already exists");
        dbInsert(st);
        json d = dbSnapshot(); d["success"] = true; d["message"] = "Student inserted and index updated"; send(res, 201, d);
    });
    svr.Post("/api/database/search", [](const httplib::Request& req, httplib::Response& res) {
        json b; if (!parseBody(req, res, b)) return;
        int id; if (!b.contains("studentId") || !readInt(b["studentId"], id)) return fail(res, 400, "studentId must be an integer");
        std::lock_guard<std::mutex> g(g_dbMutex);
        auto t0 = Clock::now();
        Tracer tr; json path;
        bool found = g_index->search(id, tr, path);
        long long idxUs = microsSince(t0);
        // linear scan over the table, for comparison
        t0 = Clock::now();
        int linear = 0; const Student* hit = nullptr;
        for (auto& s : g_students) { ++linear; if (s.id == id) { hit = &s; break; } }
        long long linUs = microsSince(t0);
        json out = {{"success", true}, {"found", found}, {"path", path}, {"indexComparisons", tr.comparisons},
                    {"linearComparisons", linear}, {"indexTimeMicros", idxUs}, {"linearTimeMicros", linUs},
                    {"tree", g_index->getTreeStructure()},
                    {"message", found ? "Student found via index" : "No student with that ID"}};
        if (found) out["record"] = studentJson(g_students[g_rowOfId[id]]);
        send(res, 200, out);
    });
}
