#include "TravelPlanner.h"
#include <cassert>
#include <iostream>
#include <sstream>

using namespace std;

// Tests deterministic tie-breaking and DOT/HTML report generation.
int main() {
    cout << "Running test_reproducibility...\n";

    // 1. Deterministic tie-breaking: equal cost -> fewer hops; equal hops -> lower edge ID
    {
        Graph graph;
        int e0 = graph.addEdge("A", "B", "BUS", 10, 0, 0, "E0");
        int e1 = graph.addEdge("B", "D", "BUS", 10, 0, 0, "E1"); // 2 hops, cost 20
        int e2 = graph.addEdge("A", "D", "TRAIN", 20, 0, 0, "E2"); // 1 hop, cost 20
        int e3 = graph.addEdge("A", "D", "FLIGHT", 20, 0, 0, "E3"); // 1 hop, cost 20
        (void)e0; (void)e1;
        assert(e2 < e3);

        WeightConfig wp;
        wp.alphaTime = 1.0;
        wp.betaCost = 0.0;
        wp.gammaDist = 0.0;

        RouteResult res = findShortestRoute(graph, graph.getCityId("A"), graph.getCityId("D"), wp);
        assert(res.found);
        assert(res.pathEdges.size() == 1); // 1 hop beats 2 hops of equal cost
        assert(res.pathEdges[0] == e2);    // lower edge ID (e2 < e3) breaks tie
    }

    // 2. Export functions work properly
    {
        TravelPlanner planner;
        Graph& g = planner.getGraph();
        g.addEdge("Roorkee", "Delhi", "BUS", 180, 600, 185, "UPSRTC-101");
        g.addEdge("Roorkee", "Delhi", "TRAIN", 240, 300, 175, "12004-Shatabdi");
        g.addEdge("Delhi", "Mumbai", "TRAIN", 960, 800, 1384, "12952-Rajdhani");

        RouteResult res = planner.planRoute("Roorkee", "Mumbai", "balanced");
        assert(res.found);

        planner.exportToHtml(res, "build/test_output.html");
        planner.exportToDot(res, "build/test_output.dot");
    }

    cout << "[PASS] test_reproducibility passed successfully!\n";
    return 0;
}
