#include "Graph.h"
#include <cctype>
#include <stdexcept>

using namespace std;

// Initializes an empty graph with version zero.
Graph::Graph() : version(0) {}

// Trims leading and trailing whitespace from a string.
string Graph::trim(const string& text) {
    int start = 0;
    int end = static_cast<int>(text.size()) - 1;
    while (start <= end && isspace(static_cast<unsigned char>(text[start]))) {
        start++;
    }
    while (end >= start && isspace(static_cast<unsigned char>(text[end]))) {
        end--;
    }
    if (start > end) {
        return "";
    }
    return text.substr(start, end - start + 1);
}

// Trims spaces and converts text to lowercase for matching.
string Graph::normalize(const string& text) {
    string cleaned = trim(text);
    for (char& ch : cleaned) {
        ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    }
    return cleaned;
}

// Converts a string to uppercase for transport mode names.
string Graph::toUpper(const string& text) {
    string cleaned = trim(text);
    for (char& ch : cleaned) {
        ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
    }
    return cleaned;
}

// Returns existing city ID or registers a new city node.
int Graph::getOrCreateCity(const string& name) {
    string displayName = trim(name);
    string key = normalize(displayName);
    auto it = cityToId.find(key);
    if (it != cityToId.end()) {
        return it->second;
    }

    int newId = static_cast<int>(cityNames.size());
    cityNames.push_back(displayName);
    cityToId[key] = newId;
    adj.push_back({});
    return newId;
}

// Returns the city ID for a name, or -1 if not found.
int Graph::getCityId(const string& name) const {
    auto it = cityToId.find(normalize(name));
    if (it == cityToId.end()) {
        return -1;
    }
    return it->second;
}

// Returns the display name of a city by its ID.
string Graph::getCityName(int id) const {
    if (id < 0 || id >= static_cast<int>(cityNames.size())) {
        return "UNKNOWN";
    }
    return cityNames[id];
}

// Returns all registered city names in ID order.
const vector<string>& Graph::getAllCities() const {
    return cityNames;
}

// Inserts a new edge or updates an existing matching route in place.
int Graph::addEdge(const string& src, const string& dst, const string& mode,
                   double duration, double cost, double distance,
                   const string& routeCode) {
    int u = getOrCreateCity(src);
    int v = getOrCreateCity(dst);
    string cleanMode = toUpper(mode);
    string cleanCode = trim(routeCode);

    // Update existing edge if attributes changed (idempotent upsert)
    for (Edge& existing : adj[u]) {
        if (existing.v == v && existing.mode == cleanMode && existing.routeCode == cleanCode) {
            if (existing.duration != duration || existing.cost != cost || existing.distance != distance) {
                existing.duration = duration;
                existing.cost = cost;
                existing.distance = distance;
                allEdges[existing.id] = existing;
                version++;
            }
            return existing.id;
        }
    }

    // Add as a new parallel edge
    int edgeId = static_cast<int>(allEdges.size());
    Edge newEdge{edgeId, u, v, cleanMode, duration, cost, distance, cleanCode};
    allEdges.push_back(newEdge);
    adj[u].push_back(newEdge);
    version++;
    return edgeId;
}

// Returns all outgoing edges from a city ID.
const vector<Edge>& Graph::getEdgesFrom(int u) const {
    static const vector<Edge> emptyList;
    if (u < 0 || u >= static_cast<int>(adj.size())) {
        return emptyList;
    }
    return adj[u];
}

// Returns an edge by its unique edge ID.
const Edge& Graph::getEdge(int edgeId) const {
    if (edgeId < 0 || edgeId >= static_cast<int>(allEdges.size())) {
        throw out_of_range("Invalid edge ID");
    }
    return allEdges[edgeId];
}

// Returns total number of cities in the graph.
int Graph::numCities() const {
    return static_cast<int>(cityNames.size());
}

// Returns total number of edges in the graph.
int Graph::numEdges() const {
    return static_cast<int>(allEdges.size());
}

// Returns the current graph version counter for cache invalidation.
long long Graph::getVersion() const {
    return version;
}
