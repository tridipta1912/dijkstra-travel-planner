#include "Dijkstra.h"
#include <algorithm>
#include <cmath>
#include <queue>

using namespace std;

// Helper entry stored in the min-heap for deterministic tie-breaking.
struct PQNode {
    double score;
    int hops;
    int lastEdge;
    int node;

    // Orders min-heap by lower score, then fewer hops, then lower edge ID.
    bool operator>(const PQNode& other) const {
        const double EPS = 1e-9;
        if (abs(score - other.score) > EPS) {
            return score > other.score;
        }
        if (hops != other.hops) {
            return hops > other.hops;
        }
        if (lastEdge != other.lastEdge) {
            return lastEdge > other.lastEdge;
        }
        return node > other.node;
    }
};

// Initializes an empty route result with default zero values.
RouteResult::RouteResult()
    : found(false),
      srcId(-1),
      dstId(-1),
      totalTime(0.0),
      totalCost(0.0),
      totalDistance(0.0),
      totalScore(0.0),
      transfers(0),
      cacheStatus("BYPASS"),
      queryTimeUs(0) {}

// Computes edge weight dynamically from raw attributes and penalties.
double WeightConfig::calculateEdgeWeight(const Edge& e) const {
    double w = alphaTime * e.duration + betaCost * e.cost + gammaDist * e.distance;
    auto it = modePenalties.find(e.mode);
    if (it != modePenalties.end()) {
        w += it->second;
    }
    // Keep weights non-negative so Dijkstra remains valid
    return w < 0.0 ? 0.0 : w;
}

// Runs Dijkstra's algorithm using dynamic edge weights computed on the fly.
RouteResult findShortestRoute(const Graph& graph, int srcId, int dstId,
                              const WeightConfig& config) {
    RouteResult res;
    res.srcId = srcId;
    res.dstId = dstId;
    res.srcCity = graph.getCityName(srcId);
    res.dstCity = graph.getCityName(dstId);

    int n = graph.numCities();
    if (srcId < 0 || srcId >= n || dstId < 0 || dstId >= n) {
        return res;
    }
    if (srcId == dstId) {
        res.found = true;
        return res;
    }

    const double INF = 1e18;
    const double EPS = 1e-9;
    const int INF_HOPS = 1e9;

    vector<double> dist(n, INF);
    vector<int> hops(n, INF_HOPS);
    vector<int> parentNode(n, -1);
    vector<int> parentEdge(n, -1);

    priority_queue<PQNode, vector<PQNode>, greater<PQNode>> pq;
    dist[srcId] = 0.0;
    hops[srcId] = 0;
    pq.push({0.0, 0, -1, srcId});

    while (!pq.empty()) {
        PQNode cur = pq.top();
        pq.pop();

        int u = cur.node;
        if (cur.score > dist[u] + EPS) {
            continue;
        }
        if (abs(cur.score - dist[u]) <= EPS) {
            if (cur.hops > hops[u]) {
                continue;
            }
            if (cur.hops == hops[u] && cur.lastEdge > parentEdge[u]) {
                continue;
            }
        }

        // Stop early once the destination city is settled
        if (u == dstId) {
            break;
        }

        for (int eid : graph.getEdgesFrom(u)) {
            const Edge& e = graph.getEdge(eid);
            double w = config.calculateEdgeWeight(e);
            double newScore = dist[u] + w;
            int newHops = hops[u] + 1;

            bool isBetter = false;
            if (newScore < dist[e.v] - EPS) {
                isBetter = true;
            } else if (abs(newScore - dist[e.v]) <= EPS) {
                if (newHops < hops[e.v]) {
                    isBetter = true;
                } else if (newHops == hops[e.v] &&
                           (parentEdge[e.v] == -1 || e.id < parentEdge[e.v])) {
                    isBetter = true;
                }
            }

            if (isBetter) {
                dist[e.v] = newScore;
                hops[e.v] = newHops;
                parentNode[e.v] = u;
                parentEdge[e.v] = e.id;
                pq.push({newScore, newHops, e.id, e.v});
            }
        }
    }

    if (parentEdge[dstId] == -1) {
        return res;
    }

    // Reconstruct chosen edges from destination back to source
    int curr = dstId;
    while (curr != srcId && curr != -1) {
        int eid = parentEdge[curr];
        res.pathEdges.push_back(eid);
        curr = parentNode[curr];
    }
    reverse(res.pathEdges.begin(), res.pathEdges.end());

    for (int eid : res.pathEdges) {
        const Edge& e = graph.getEdge(eid);
        res.totalTime += e.duration;
        res.totalCost += e.cost;
        res.totalDistance += e.distance;
    }

    res.totalScore = dist[dstId];
    res.transfers = max(0, static_cast<int>(res.pathEdges.size()) - 1);
    res.found = true;
    return res;
}
