#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include <unordered_map>
#include <vector>

// Represents a single direct route between two cities.
struct Edge {
    int id;
    int u;
    int v;
    std::string mode;
    double duration;
    double cost;
    double distance;
    std::string routeCode;
};

// Stores cities and parallel multi-edges as a weightless base graph.
class Graph {
private:
    std::vector<std::string> cityNames;
    std::unordered_map<std::string, int> cityToId;
    std::vector<std::vector<int>> adj;
    std::vector<Edge> allEdges;
    long long version;

    // Trims spaces and converts text to lowercase for matching.
    static std::string normalize(const std::string& text);

    // Trims leading and trailing whitespace from a string.
    static std::string trim(const std::string& text);

    // Converts a string to uppercase for transport mode names.
    static std::string toUpper(const std::string& text);

public:
    // Initializes an empty graph with version zero.
    Graph();

    // Returns existing city ID or registers a new city node.
    int getOrCreateCity(const std::string& name);

    // Returns the city ID for a name, or -1 if not found.
    int getCityId(const std::string& name) const;

    // Returns the display name of a city by its ID.
    std::string getCityName(int id) const;

    // Returns all registered city names in ID order.
    const std::vector<std::string>& getAllCities() const;

    // Inserts a new edge or updates an existing matching route in place.
    int addEdge(const std::string& src, const std::string& dst,
                const std::string& mode, double duration, double cost,
                double distance, const std::string& routeCode);

    // Returns all outgoing edge IDs from a city ID.
    const std::vector<int>& getEdgesFrom(int u) const;

    // Returns an edge by its unique edge ID.
    const Edge& getEdge(int edgeId) const;

    // Returns total number of cities in the graph.
    int numCities() const;

    // Returns total number of edges in the graph.
    int numEdges() const;

    // Returns the current graph version counter for cache invalidation.
    long long getVersion() const;
};

#endif
