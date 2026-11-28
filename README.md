# Dijkstra Travel Route Planner

A lightweight **C++17** multi-modal travel routing engine that computes optimal itineraries across parallel transport modes (`BUS`, `TRAIN`, `FLIGHT`) using **dynamic-weight Dijkstra's algorithm**, **O(1) LRU caching with version-based invalidation**, and **Graphviz / HTML visual exports**.

---

## Engineering Highlights

- **Weightless Multi-Graph**: Cities and parallel edges are stored once (`Graph`), while edge weights are evaluated on the fly at query time:
  $$\text{weight}(e) = \alpha \cdot \text{duration} + \beta \cdot \text{cost} + \gamma \cdot \text{distance} + \text{penalty}(\text{mode})$$
  Supporting multiple optimization profiles without duplicating or rebuilding the graph.
- **Version-Aware O(1) LRU Cache**: Preset route queries are cached using a `std::list` + `std::unordered_map` LRU cache (`capacity = 50` by default) and automatically invalidated whenever the graph's monotonic version counter increments on edge insertion or upsert.
- **5 Built-in Presets + Custom Profiles**: `fastest`, `cheapest`, `shortest`, `balanced`, and `no-bus`, alongside custom `(α, β, γ)` weights and per-mode penalties.
- **Visual Route Reports**: Automatically exports a standalone HTML itinerary (`outputs/route_report.html`) and a highlighted Graphviz diagram (`outputs/graph.dot`) for every planned route.
- **Deterministic & Oracle-Tested**: Includes unit tests verifying in-place edge upserts, Dijkstra optimality against a brute-force oracle, cache hit/invalidation behavior, and reproducible outputs.

---

## Quick Start

### Build & Run Tests (PowerShell / g++)
```powershell
.\build.ps1
.\build\planner_cli.exe
```

### Build with CMake
```powershell
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

---

## Project Structure

```text
dijkstra-planner/
├── app/main.cpp                  # Interactive CLI & report exporter
├── include/                      # Core headers (Graph, Dijkstra, CSVReader, TravelPlanner)
├── src/                          # Implementations & LRU cache logic
├── tests/                        # Oracle, upsert, cache invalidation & reproducibility tests
├── data/sample_routes.csv        # Sample multi-modal city network
├── CMakeLists.txt                # CMake build & CTest configuration
└── build.ps1                     # One-step g++ build & test runner
```
