#include "TravelPlanner.h"
#include "CSVReader.h"
#include <cctype>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <unordered_set>

using namespace std;

// Escapes special HTML characters in text fields.
static string escapeHtml(const string& text) {
    string out;
    for (char ch : text) {
        if (ch == '&') out += "&amp;";
        else if (ch == '<') out += "&lt;";
        else if (ch == '>') out += "&gt;";
        else if (ch == '"') out += "&quot;";
        else out += ch;
    }
    return out;
}

// Formats minutes into a compact hours-and-minutes label.
static string formatDuration(double mins) {
    long long total = static_cast<long long>(mins + 0.5);
    long long h = total / 60;
    long long m = total % 60;
    ostringstream oss;
    if (h > 0) {
        oss << h << "h " << setw(2) << setfill('0') << m << "m";
    } else {
        oss << m << "m";
    }
    return oss.str();
}

// Builds the Graphviz DOT string for the current graph and selected route.
static string buildDotText(const Graph& graph, const RouteResult& res) {
    unordered_set<int> selected(res.pathEdges.begin(), res.pathEdges.end());
    ostringstream dot;

    dot << "digraph TravelPlanner {\n";
    dot << "    rankdir=LR;\n";
    dot << "    node [shape=box, style=\"filled,rounded\", fontname=\"Arial\"];\n";
    dot << "    edge [fontname=\"Arial\", fontsize=9];\n\n";

    for (int id = 0; id < graph.numCities(); ++id) {
        string color = "#E5E7EB";
        if (res.found && id == res.srcId) color = "#A7F3D0";
        else if (res.found && id == res.dstId) color = "#FED7AA";
        dot << "    " << id << " [label=\"" << graph.getCityName(id)
            << "\", fillcolor=\"" << color << "\"];\n";
    }

    dot << "\n";
    for (int eid = 0; eid < graph.numEdges(); ++eid) {
        const Edge& e = graph.getEdge(eid);
        bool onPath = selected.count(e.id) > 0;
        dot << "    " << e.u << " -> " << e.v
            << " [label=\"Edge #" << e.id << ": " << e.mode
            << " (" << e.routeCode << ")\\n"
            << static_cast<long long>(e.duration) << "m | INR "
            << static_cast<long long>(e.cost) << "\", ";
        if (onPath) {
            dot << "color=\"#059669\", penwidth=2.5";
        } else {
            dot << "color=\"#9CA3AF\", style=dashed";
        }
        dot << "];\n";
    }

    dot << "}\n";
    return dot.str();
}

// Initializes an LRU cache with the given maximum entry count.
LRUCache::LRUCache(int cap) : capacity(cap), hits(0), misses(0) {}

// Fetches a cached route and moves it to the front as most recently used.
bool LRUCache::get(const string& key, RouteResult& out) {
    if (capacity <= 0) {
        misses++;
        return false;
    }
    auto it = lookup.find(key);
    if (it == lookup.end()) {
        misses++;
        return false;
    }
    items.splice(items.begin(), items, it->second);
    out = it->second->second;
    hits++;
    return true;
}

// Inserts or updates a route and evicts the oldest entry if full.
void LRUCache::put(const string& key, const RouteResult& value) {
    if (capacity <= 0) {
        return;
    }
    auto it = lookup.find(key);
    if (it != lookup.end()) {
        it->second->second = value;
        items.splice(items.begin(), items, it->second);
        return;
    }
    if (static_cast<int>(items.size()) >= capacity) {
        lookup.erase(items.back().first);
        items.pop_back();
    }
    items.emplace_front(key, value);
    lookup[key] = items.begin();
}

// Removes all cached routes without resetting hit/miss counters.
void LRUCache::clear() {
    items.clear();
    lookup.clear();
}

// Returns the number of entries currently stored in the cache.
int LRUCache::size() const {
    return static_cast<int>(items.size());
}

// Normalizes preset names to trimmed lowercase.
string TravelPlanner::normalizeKey(const string& text) {
    string out;
    for (char ch : text) {
        if (!isspace(static_cast<unsigned char>(ch))) {
            out += static_cast<char>(tolower(static_cast<unsigned char>(ch)));
        }
    }
    return out;
}

// Populates built-in optimization modes such as fastest, cheapest, and balanced.
void TravelPlanner::initPresets() {
    presetNames = {"fastest", "cheapest", "shortest", "balanced", "no-bus"};

    WeightConfig fastest;
    fastest.alphaTime = 1.0;
    presets["fastest"] = fastest;

    WeightConfig cheapest;
    cheapest.betaCost = 1.0;
    presets["cheapest"] = cheapest;

    WeightConfig shortest;
    shortest.gammaDist = 1.0;
    presets["shortest"] = shortest;

    WeightConfig balanced;
    balanced.alphaTime = 0.5;
    balanced.betaCost = 0.5;
    presets["balanced"] = balanced;

    WeightConfig noBus;
    noBus.alphaTime = 0.5;
    noBus.betaCost = 0.5;
    noBus.modePenalties["BUS"] = 10000.0;
    presets["no-bus"] = noBus;
}

// Constructs the planner with predefined presets and a bounded LRU cache.
TravelPlanner::TravelPlanner(int cacheCapacity)
    : cache(cacheCapacity), cachedGraphVersion(0) {
    initPresets();
}

// Loads or reloads route connections from a CSV file.
bool TravelPlanner::loadData(const string& csvPath) {
    return CSVReader::loadRoutes(csvPath, graph);
}

// Plans an optimal route using a predefined preset and the LRU cache.
RouteResult TravelPlanner::planRoute(const string& src, const string& dst,
                                     const string& presetName) {
    auto start = chrono::steady_clock::now();

    string keyPreset = normalizeKey(presetName);
    if (keyPreset.empty()) {
        keyPreset = "balanced";
    }

    if (!hasPreset(keyPreset)) {
        RouteResult invalid;
        invalid.srcCity = src;
        invalid.dstCity = dst;
        invalid.profileName = "UNKNOWN PRESET (" + keyPreset + ")";
        invalid.cacheStatus = "BYPASS";
        return invalid;
    }

    int srcId = graph.getCityId(src);
    int dstId = graph.getCityId(dst);
    if (srcId == -1 || dstId == -1) {
        RouteResult missing;
        missing.srcId = srcId;
        missing.dstId = dstId;
        missing.srcCity = src;
        missing.dstCity = dst;
        missing.profileName = "PRESET (" + keyPreset + ")";
        missing.cacheStatus = "BYPASS";
        return missing;
    }

    // Invalidate stale entries whenever the graph changes
    if (cachedGraphVersion != graph.getVersion()) {
        cache.clear();
        cachedGraphVersion = graph.getVersion();
    }

    string cacheKey = to_string(srcId) + "|" + to_string(dstId) + "|" + keyPreset;
    RouteResult res;
    if (cache.get(cacheKey, res)) {
        auto end = chrono::steady_clock::now();
        res.cacheStatus = "HIT";
        res.queryTimeUs = chrono::duration_cast<chrono::microseconds>(end - start).count();
        return res;
    }

    res = findShortestRoute(graph, srcId, dstId, presets.at(keyPreset));
    res.profileName = "PRESET (" + keyPreset + ")";
    res.cacheStatus = "MISS";
    cache.put(cacheKey, res);

    auto end = chrono::steady_clock::now();
    res.queryTimeUs = chrono::duration_cast<chrono::microseconds>(end - start).count();
    return res;
}

// Plans an optimal route using custom weights while bypassing the LRU cache.
RouteResult TravelPlanner::planRouteCustom(const string& src, const string& dst,
                                           const WeightConfig& customConfig) {
    auto start = chrono::steady_clock::now();

    int srcId = graph.getCityId(src);
    int dstId = graph.getCityId(dst);
    RouteResult res = findShortestRoute(graph, srcId, dstId, customConfig);
    if (srcId == -1) res.srcCity = src;
    if (dstId == -1) res.dstCity = dst;

    ostringstream label;
    label << fixed << setprecision(2)
          << "CUSTOM (alpha=" << customConfig.alphaTime
          << ", beta=" << customConfig.betaCost
          << ", gamma=" << customConfig.gammaDist;
    for (const auto& kv : customConfig.modePenalties) {
        label << ", " << kv.first << "+" << static_cast<long long>(kv.second);
    }
    label << ")";

    res.profileName = label.str();
    res.cacheStatus = "BYPASS";

    auto end = chrono::steady_clock::now();
    res.queryTimeUs = chrono::duration_cast<chrono::microseconds>(end - start).count();
    return res;
}

// Returns the ordered list of built-in preset mode names.
vector<string> TravelPlanner::getAvailablePresets() const {
    return presetNames;
}

// Checks whether a named preset mode exists.
bool TravelPlanner::hasPreset(const string& name) const {
    return presets.find(normalizeKey(name)) != presets.end();
}

// Returns the WeightConfig for a preset name, or an empty config if unknown.
WeightConfig TravelPlanner::getPreset(const string& name) const {
    auto it = presets.find(normalizeKey(name));
    if (it != presets.end()) {
        return it->second;
    }
    return WeightConfig{};
}

// Returns mutable access to the underlying route graph.
Graph& TravelPlanner::getGraph() {
    return graph;
}

// Returns read-only access to the underlying route graph.
const Graph& TravelPlanner::getGraph() const {
    return graph;
}

// Returns read-only access to the LRU cache for stats inspection.
const LRUCache& TravelPlanner::getCache() const {
    return cache;
}

// Prints a formatted itinerary table and metrics summary to stdout.
void TravelPlanner::printRouteSummary(const RouteResult& res) const {
    cout << "\n========================================================================================\n";
    cout << "                                OPTIMAL TRAVEL ITINERARY\n";
    cout << "========================================================================================\n";
    cout << "Query   : " << res.srcCity << " -> " << res.dstCity << "\n";
    cout << "Profile : " << res.profileName << "\n";
    cout << "Cache   : " << res.cacheStatus << " (" << res.queryTimeUs << " us)\n";

    if (!res.found) {
        cout << "----------------------------------------------------------------------------------------\n";
        cout << "No route found between '" << res.srcCity << "' and '" << res.dstCity << "'.\n";
        cout << "========================================================================================\n";
        return;
    }

    cout << "----------------------------------------------------------------------------------------\n";
    cout << left << setw(5) << "Leg"
         << setw(25) << "From -> To"
         << setw(10) << "Mode"
         << setw(18) << "Route Code"
         << setw(11) << "Time"
         << setw(12) << "Cost"
         << "EdgeId\n";
    cout << "----------------------------------------------------------------------------------------\n";

    for (int i = 0; i < static_cast<int>(res.pathEdges.size()); ++i) {
        const Edge& e = graph.getEdge(res.pathEdges[i]);
        string legPair = graph.getCityName(e.u) + " -> " + graph.getCityName(e.v);
        cout << left << setw(5) << (i + 1)
             << setw(25) << legPair
             << setw(10) << e.mode
             << setw(18) << e.routeCode
             << setw(11) << formatDuration(e.duration)
             << "INR " << setw(8) << static_cast<long long>(e.cost)
             << "#" << e.id << "\n";
    }

    cout << "========================================================================================\n";
    cout << fixed << setprecision(2);
    cout << "  Total Duration : " << formatDuration(res.totalTime)
         << " (" << static_cast<long long>(res.totalTime) << " mins)\n";
    cout << "  Total Cost     : INR " << static_cast<long long>(res.totalCost) << "\n";
    cout << "  Total Distance : " << static_cast<long long>(res.totalDistance) << " km\n";
    cout << "  Transfers      : " << res.transfers << "\n";
    cout << "  Dynamic Score  : " << res.totalScore << "\n";
    cout << "========================================================================================\n";
}

// Writes a Graphviz DOT diagram highlighting the chosen route.
void TravelPlanner::exportToDot(const RouteResult& res, const string& filename) const {
    ofstream out(filename);
    if (!out.is_open()) {
        return;
    }
    out << buildDotText(graph, res);
}

// Writes a simple standalone HTML itinerary report.
void TravelPlanner::exportToHtml(const RouteResult& res, const string& filename) const {
    ofstream out(filename);
    if (!out.is_open()) {
        return;
    }

    string dotText = buildDotText(graph, res);
    out << "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n"
        << "  <meta charset=\"UTF-8\">\n"
        << "  <title>Travel Itinerary Report</title>\n"
        << "  <style>\n"
        << "    body { font-family: Arial, sans-serif; margin: 24px; background: #f8fafc; color: #1e293b; }\n"
        << "    .box { max-width: 860px; margin: auto; background: #fff; padding: 20px; border: 1px solid #cbd5e1; border-radius: 8px; }\n"
        << "    table { width: 100%; border-collapse: collapse; margin: 16px 0; }\n"
        << "    th, td { padding: 8px 10px; border-bottom: 1px solid #e2e8f0; text-align: left; }\n"
        << "    th { background: #f1f5f9; }\n"
        << "    pre { background: #0f172a; color: #e2e8f0; padding: 12px; border-radius: 6px; overflow-x: auto; }\n"
        << "  </style>\n</head>\n<body>\n  <div class=\"box\">\n"
        << "    <h2>Optimal Route: " << escapeHtml(res.srcCity) << " &rarr; " << escapeHtml(res.dstCity) << "</h2>\n"
        << "    <p><strong>Profile:</strong> " << escapeHtml(res.profileName)
        << " | <strong>Cache:</strong> " << escapeHtml(res.cacheStatus)
        << " (" << res.queryTimeUs << " us) | <strong>Graph v" << graph.getVersion() << "</strong></p>\n";

    if (res.found) {
        out << fixed << setprecision(2)
            << "    <p><strong>Duration:</strong> " << formatDuration(res.totalTime)
            << " | <strong>Cost:</strong> INR " << static_cast<long long>(res.totalCost)
            << " | <strong>Distance:</strong> " << static_cast<long long>(res.totalDistance) << " km"
            << " | <strong>Transfers:</strong> " << res.transfers
            << " | <strong>Score:</strong> " << res.totalScore << "</p>\n"
            << "    <table>\n"
            << "      <tr><th>Leg</th><th>From</th><th>To</th><th>Mode</th><th>Route</th><th>Duration</th><th>Cost</th><th>EdgeId</th></tr>\n";

        for (int i = 0; i < static_cast<int>(res.pathEdges.size()); ++i) {
            const Edge& e = graph.getEdge(res.pathEdges[i]);
            out << "      <tr><td>" << (i + 1) << "</td>"
                << "<td>" << escapeHtml(graph.getCityName(e.u)) << "</td>"
                << "<td>" << escapeHtml(graph.getCityName(e.v)) << "</td>"
                << "<td>" << escapeHtml(e.mode) << "</td>"
                << "<td>" << escapeHtml(e.routeCode) << "</td>"
                << "<td>" << formatDuration(e.duration) << "</td>"
                << "<td>INR " << static_cast<long long>(e.cost) << "</td>"
                << "<td>#" << e.id << "</td></tr>\n";
        }
        out << "    </table>\n";
    } else {
        out << "    <p>No valid path found.</p>\n";
    }

    out << "    <h3>Graphviz DOT</h3>\n    <pre>" << escapeHtml(dotText) << "</pre>\n"
        << "  </div>\n</body>\n</html>\n";
}
