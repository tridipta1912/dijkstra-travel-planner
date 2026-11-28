#include "Graph.h"
#include <cassert>
#include <iostream>

using namespace std;

// Tests city registration, parallel multi-edges, and in-place edge upsert.
int main() {
    cout << "Running test_graph_upsert...\n";

    Graph graph;
    // Add 4 initial connections
    int e1 = graph.addEdge("Roorkee", "Delhi", "BUS", 180, 600, 185, "UPSRTC-101");
    int e2 = graph.addEdge("Roorkee", "Delhi", "TRAIN", 240, 300, 175, "12004-Shatabdi");
    int e3 = graph.addEdge("Delhi", "Mumbai", "FLIGHT", 120, 5000, 1150, "AI-101");
    int e4 = graph.addEdge("Delhi", "Mumbai", "TRAIN", 960, 800, 1384, "12952-Rajdhani");
    (void)e1; (void)e2; (void)e4;

    assert(graph.numCities() == 3);
    assert(graph.numEdges() == 4);
    int initialVersion = graph.getVersion();
    assert(initialVersion == 4);

    // Parallel multi-edges between Roorkee and Delhi must be distinct
    int roorkeeId = graph.getCityId("Roorkee");
    assert(roorkeeId != -1);
    const auto& outgoing = graph.getEdgesFrom(roorkeeId);
    assert(outgoing.size() == 2);
    assert(outgoing[0].id != outgoing[1].id);

    // Updating existing edge in place should keep edge count but bump version
    int e3_updated = graph.addEdge("Delhi", "Mumbai", "FLIGHT", 120, 4200, 1150, "AI-101");
    assert(e3_updated == e3);
    assert(graph.numEdges() == 4);
    assert(graph.getEdge(e3).cost == 4200.0);
    assert(graph.getVersion() == initialVersion + 1);

    // Adding a route with a new mode (FERRY)
    int ferryEdge = graph.addEdge("Mumbai", "Goa", "FERRY", 480, 1500, 400, "M2G-1");
    assert(graph.getEdge(ferryEdge).mode == "FERRY");
    assert(graph.numEdges() == 5);

    cout << "[PASS] test_graph_upsert passed successfully!\n";
    return 0;
}
