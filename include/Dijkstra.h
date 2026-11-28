#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "Graph.h"
#include <string>
#include <unordered_map>
#include <vector>

// Holds dynamic weight multipliers and per-mode penalties for route scoring.
struct WeightConfig {
    double alphaTime = 0.0;
    double betaCost = 0.0;
    double gammaDist = 0.0;
    std::unordered_map<std::string, double> modePenalties;

    // Computes edge weight dynamically from raw attributes and penalties.
    double calculateEdgeWeight(const Edge& e) const;
};

// Stores the optimal route, totals, and metadata returned by Dijkstra.
struct RouteResult {
    bool found;
    int srcId;
    int dstId;
    std::string srcCity;
    std::string dstCity;
    std::vector<int> pathEdges;
    double totalTime;
    double totalCost;
    double totalDistance;
    double totalScore;
    int transfers;
    std::string profileName;
    std::string cacheStatus;
    long long queryTimeUs;

    // Initializes an empty route result with default zero values.
    RouteResult();
};

// Runs Dijkstra's algorithm using dynamic edge weights computed on the fly.
RouteResult findShortestRoute(const Graph& graph, int srcId, int dstId,
                              const WeightConfig& config);

#endif
