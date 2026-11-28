// ============================================================================
// Program: Dijkstra Multi-Modal Travel Route Planner
// Course: Data Structures and Algorithms (College Mini Project)
// Description: Finds optimal travel routes between cities across multiple
//              transport modes using dynamic Dijkstra weights and LRU caching.
// ============================================================================

#include "TravelPlanner.h"
#include <filesystem>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// Prints the program title banner.
void showBanner() {
    cout << "========================================================================\n";
    cout << "                  DIJKSTRA TRAVEL ROUTE PLANNER                         \n";
    cout << "               Mini-Project: Data Structures & Algorithms               \n";
    cout << "========================================================================\n";
}

// Prints the interactive main menu options.
void showMenu() {
    cout << "\n----------------- MAIN MENU -----------------\n";
    cout << "  1. Find Optimal Route (Preset Mode)\n";
    cout << "  2. Find Custom Route (Dynamic Weights)\n";
    cout << "  3. View All Registered Cities\n";
    cout << "  4. View Available Presets\n";
    cout << "  5. View Graph & Cache Statistics\n";
    cout << "  6. Reload Dataset from CSV\n";
    cout << "  7. Exit\n";
    cout << "---------------------------------------------\n";
    cout << "Enter your choice (1-7): ";
}

// Exports HTML and Graphviz DOT files when a route is found.
void saveOutputs(const TravelPlanner& planner, const RouteResult& res) {
    if (!res.found) {
        return;
    }
    filesystem::create_directories("outputs");
    planner.exportToHtml(res, "outputs/route_report.html");
    planner.exportToDot(res, "outputs/graph.dot");
    cout << ">> Visual reports generated in 'outputs/route_report.html' and 'outputs/graph.dot'\n";
}

// Prompts the user for cities and a preset mode to plan a cached route.
void handleFindRoute(TravelPlanner& planner) {
    string src, dst, preset;
    cout << "\nEnter Source City: ";
    getline(cin >> ws, src);
    cout << "Enter Destination City: ";
    getline(cin >> ws, dst);

    cout << "Available presets: ";
    for (const string& p : planner.getAvailablePresets()) {
        cout << "[" << p << "] ";
    }
    cout << "\nEnter Preset (default: balanced): ";
    getline(cin, preset);
    if (preset.empty()) {
        preset = "balanced";
    }

    RouteResult res = planner.planRoute(src, dst, preset);
    planner.printRouteSummary(res);
    saveOutputs(planner, res);
}

// Prompts the user for custom dynamic weights and mode penalties.
void handleCustomRoute(TravelPlanner& planner) {
    string src, dst;
    cout << "\nEnter Source City: ";
    getline(cin >> ws, src);
    cout << "Enter Destination City: ";
    getline(cin >> ws, dst);

    WeightConfig custom;
    cout << "Enter Time weight alpha (e.g. 1.0 for time focus, 0.0 to ignore): ";
    cin >> custom.alphaTime;
    cout << "Enter Cost weight beta (e.g. 1.0 for cost focus, 0.0 to ignore): ";
    cin >> custom.betaCost;
    cout << "Enter Distance weight gamma (e.g. 1.0 for distance, 0.0 to ignore): ";
    cin >> custom.gammaDist;

    char avoidBus = 'n';
    cout << "Avoid BUS? (y/n): ";
    cin >> avoidBus;
    if (avoidBus == 'y' || avoidBus == 'Y') {
        custom.modePenalties["BUS"] = 10000.0;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    RouteResult res = planner.planRouteCustom(src, dst, custom);
    planner.printRouteSummary(res);
    saveOutputs(planner, res);
}

// Displays all city names and their assigned node IDs.
void handleShowCities(const TravelPlanner& planner) {
    cout << "\n--- REGISTERED CITIES IN NETWORK ---\n";
    const vector<string>& cities = planner.getGraph().getAllCities();
    for (int i = 0; i < static_cast<int>(cities.size()); ++i) {
        cout << "  [" << i << "] " << cities[i] << "\n";
    }
    cout << "Total cities: " << cities.size() << "\n";
}

// Displays all built-in preset modes and their weight configurations.
void handleShowPresets(const TravelPlanner& planner) {
    cout << "\n--- AVAILABLE PRESETS ---\n";
    for (const string& p : planner.getAvailablePresets()) {
        WeightConfig cfg = planner.getPreset(p);
        cout << "  - " << p << " (alpha=" << cfg.alphaTime
             << ", beta=" << cfg.betaCost
             << ", gamma=" << cfg.gammaDist;
        for (const auto& kv : cfg.modePenalties) {
            cout << ", " << kv.first << "+" << kv.second;
        }
        cout << ")\n";
    }
}

// Displays graph node/edge counts, version, and LRU cache statistics.
void handleGraphStats(const TravelPlanner& planner) {
    const LRUCache& cache = planner.getCache();
    cout << "\n--- GRAPH & CACHE STATISTICS ---\n";
    cout << "  Total Cities (Nodes) : " << planner.getGraph().numCities() << "\n";
    cout << "  Total Routes (Edges) : " << planner.getGraph().numEdges() << "\n";
    cout << "  Graph Version        : v" << planner.getGraph().getVersion() << "\n";
    cout << "  LRU Cache Usage      : " << cache.size() << " / " << cache.capacity << "\n";
    cout << "  LRU Cache Hits       : " << cache.hits << "\n";
    cout << "  LRU Cache Misses     : " << cache.misses << "\n";
}

// Runs either single-command CLI routing or the interactive menu loop.
int main(int argc, char* argv[]) {
    showBanner();

    TravelPlanner planner;
    string csvPath = "data/sample_routes.csv";
    if (!filesystem::exists(csvPath) && filesystem::exists("../data/sample_routes.csv")) {
        csvPath = "../data/sample_routes.csv";
    }

    cout << "\nLoading route network data from: " << csvPath << "...\n";
    if (!planner.loadData(csvPath)) {
        cerr << "Warning: Could not load data from " << csvPath << ". Starting with empty graph.\n";
    } else {
        cout << "Successfully loaded " << planner.getGraph().numEdges() << " route connections across "
             << planner.getGraph().numCities() << " cities!\n";
    }

    // Optional command-line mode: planner_cli route <src> <dst> [--preset name | --alpha ... ]
    if (argc >= 4 && string(argv[1]) == "route") {
        string src = argv[2];
        string dst = argv[3];
        string preset = "balanced";
        bool useCustom = false;
        WeightConfig custom;

        for (int i = 4; i < argc; ++i) {
            string arg = argv[i];
            if (arg == "--preset" && i + 1 < argc) {
                preset = argv[++i];
            } else if (arg == "--alpha" && i + 1 < argc) {
                custom.alphaTime = stod(argv[++i]);
                useCustom = true;
            } else if (arg == "--beta" && i + 1 < argc) {
                custom.betaCost = stod(argv[++i]);
                useCustom = true;
            } else if (arg == "--gamma" && i + 1 < argc) {
                custom.gammaDist = stod(argv[++i]);
                useCustom = true;
            } else if (arg == "--penalty-bus" && i + 1 < argc) {
                custom.modePenalties["BUS"] = stod(argv[++i]);
                useCustom = true;
            } else if (arg == "--penalty-train" && i + 1 < argc) {
                custom.modePenalties["TRAIN"] = stod(argv[++i]);
                useCustom = true;
            } else if (arg == "--penalty-flight" && i + 1 < argc) {
                custom.modePenalties["FLIGHT"] = stod(argv[++i]);
                useCustom = true;
            }
        }

        RouteResult res = useCustom
            ? planner.planRouteCustom(src, dst, custom)
            : planner.planRoute(src, dst, preset);
        planner.printRouteSummary(res);
        saveOutputs(planner, res);
        return 0;
    }

    // Interactive menu loop
    int choice = 0;
    while (choice != 7) {
        showMenu();
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Please enter a number between 1 and 7.\n";
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {
            case 1:
                handleFindRoute(planner);
                break;
            case 2:
                handleCustomRoute(planner);
                break;
            case 3:
                handleShowCities(planner);
                break;
            case 4:
                handleShowPresets(planner);
                break;
            case 5:
                handleGraphStats(planner);
                break;
            case 6:
                if (planner.loadData(csvPath)) {
                    cout << "Reloaded dataset successfully! (v" << planner.getGraph().getVersion() << ")\n";
                }
                break;
            case 7:
                cout << "\nThank you for using Dijkstra Travel Route Planner. Goodbye!\n";
                break;
            default:
                cout << "Invalid choice. Please choose from 1 to 7.\n";
                break;
        }
    }

    return 0;
}
