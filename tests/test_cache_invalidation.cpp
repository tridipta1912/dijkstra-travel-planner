#include "TravelPlanner.h"
#include <cassert>
#include <iostream>

using namespace std;

// Tests preset cache hits, custom bypass, graph invalidation, and LRU eviction.
int main() {
    cout << "Running test_cache_invalidation...\n";

    TravelPlanner planner;
    Graph& g = planner.getGraph();

    g.addEdge("Roorkee", "Delhi", "BUS", 180, 600, 185, "B1");
    g.addEdge("Roorkee", "Delhi", "TRAIN", 240, 300, 175, "T1");
    g.addEdge("Delhi", "Mumbai", "FLIGHT", 120, 5000, 1150, "F1");
    g.addEdge("Delhi", "Mumbai", "TRAIN", 960, 800, 1384, "T2");

    // First query with preset: MISS
    RouteResult r1 = planner.planRoute("Roorkee", "Mumbai", "balanced");
    assert(r1.found);
    assert(r1.cacheStatus == "MISS");

    // Second identical query: HIT from cache
    RouteResult r2 = planner.planRoute("Roorkee", "Mumbai", "balanced");
    assert(r2.found);
    assert(r2.cacheStatus == "HIT");
    assert(r2.pathEdges == r1.pathEdges);

    // Custom queries should always bypass the cache
    WeightConfig custom;
    custom.alphaTime = 0.2;
    custom.betaCost = 0.8;
    RouteResult rc = planner.planRouteCustom("Roorkee", "Mumbai", custom);
    assert(rc.found);
    assert(rc.cacheStatus == "BYPASS");

    // Adding a new edge mutates graph -> old preset cache invalidated
    g.addEdge("Roorkee", "Mumbai", "FLIGHT", 100, 100, 1200, "PROMO-1");
    RouteResult r3 = planner.planRoute("Roorkee", "Mumbai", "balanced");
    assert(r3.found);
    assert(r3.cacheStatus == "MISS");
    assert(r3.totalCost == 100.0);

    // Verify bounded LRU eviction with capacity = 2
    TravelPlanner smallPlanner(2);
    Graph& sg = smallPlanner.getGraph();
    sg.addEdge("A", "B", "BUS", 10, 10, 10, "E1");
    sg.addEdge("B", "C", "BUS", 10, 10, 10, "E2");
    sg.addEdge("C", "D", "BUS", 10, 10, 10, "E3");

    assert(smallPlanner.planRoute("A", "B", "fastest").cacheStatus == "MISS");
    assert(smallPlanner.planRoute("B", "C", "fastest").cacheStatus == "MISS");
    // Touch A->B so B->C becomes least recently used
    assert(smallPlanner.planRoute("A", "B", "fastest").cacheStatus == "HIT");
    // Inserting C->D should evict B->C
    assert(smallPlanner.planRoute("C", "D", "fastest").cacheStatus == "MISS");
    assert(smallPlanner.getCache().size() == 2);
    assert(smallPlanner.planRoute("A", "B", "fastest").cacheStatus == "HIT");
    assert(smallPlanner.planRoute("B", "C", "fastest").cacheStatus == "MISS");

    cout << "[PASS] test_cache_invalidation passed successfully!\n";
    return 0;
}
