#ifndef TRAVEL_PLANNER_H
#define TRAVEL_PLANNER_H

#include "Dijkstra.h"
#include "Graph.h"
#include <list>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// Bounded Least Recently Used cache mapping preset query keys to route results.
struct LRUCache {
    int capacity;
    long long hits;
    long long misses;
    std::list<std::pair<std::string, RouteResult>> items;
    std::unordered_map<std::string, std::list<std::pair<std::string, RouteResult>>::iterator> lookup;

    // Initializes an LRU cache with the given maximum entry count.
    LRUCache(int cap = 50);

    // Fetches a cached route and moves it to the front as most recently used.
    bool get(const std::string& key, RouteResult& out);

    // Inserts or updates a route and evicts the oldest entry if full.
    void put(const std::string& key, const RouteResult& value);

    // Removes all cached routes without resetting hit/miss counters.
    void clear();

    // Returns the number of entries currently stored in the cache.
    int size() const;
};

// Coordinates graph loading, preset/custom routing, LRU caching, and exports.
class TravelPlanner {
private:
    Graph graph;
    std::unordered_map<std::string, WeightConfig> presets;
    std::vector<std::string> presetNames;
    LRUCache cache;
    long long cachedGraphVersion;

    // Populates built-in optimization modes such as fastest, cheapest, and balanced.
    void initPresets();

    // Normalizes preset names to trimmed lowercase.
    static std::string normalizeKey(const std::string& text);

public:
    // Constructs the planner with predefined presets and a bounded LRU cache.
    TravelPlanner(int cacheCapacity = 50);

    // Loads or reloads route connections from a CSV file.
    bool loadData(const std::string& csvPath);

    // Plans an optimal route using a predefined preset and the LRU cache.
    RouteResult planRoute(const std::string& src, const std::string& dst,
                          const std::string& presetName = "balanced");

    // Plans an optimal route using custom weights while bypassing the LRU cache.
    RouteResult planRouteCustom(const std::string& src, const std::string& dst,
                                const WeightConfig& customConfig);

    // Returns the ordered list of built-in preset mode names.
    std::vector<std::string> getAvailablePresets() const;

    // Checks whether a named preset mode exists.
    bool hasPreset(const std::string& name) const;

    // Returns the WeightConfig for a preset name, or an empty config if unknown.
    WeightConfig getPreset(const std::string& name) const;

    // Returns mutable access to the underlying route graph.
    Graph& getGraph();

    // Returns read-only access to the underlying route graph.
    const Graph& getGraph() const;

    // Returns read-only access to the LRU cache for stats inspection.
    const LRUCache& getCache() const;

    // Prints a formatted itinerary table and metrics summary to stdout.
    void printRouteSummary(const RouteResult& res) const;

    // Writes a Graphviz DOT diagram highlighting the chosen route.
    void exportToDot(const RouteResult& res, const std::string& filename) const;

    // Writes a simple standalone HTML itinerary report.
    void exportToHtml(const RouteResult& res, const std::string& filename) const;
};

#endif
