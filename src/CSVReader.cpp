#include "CSVReader.h"
#include <cctype>
#include <fstream>
#include <sstream>
#include <vector>

using namespace std;

// Removes leading and trailing whitespace including carriage returns.
static string trimCell(const string& s) {
    int start = 0;
    int end = static_cast<int>(s.size()) - 1;
    while (start <= end && isspace(static_cast<unsigned char>(s[start]))) {
        start++;
    }
    while (end >= start && isspace(static_cast<unsigned char>(s[end]))) {
        end--;
    }
    if (start > end) {
        return "";
    }
    return s.substr(start, end - start + 1);
}

// Parses a CSV file and upserts all valid routes into the graph.
bool CSVReader::loadRoutes(const string& filepath, Graph& graph) {
    ifstream file(filepath);
    if (!file.is_open()) {
        return false;
    }

    string line;
    bool firstLine = true;
    while (getline(file, line)) {
        string cleanLine = trimCell(line);
        if (cleanLine.empty() || cleanLine[0] == '#') {
            continue;
        }

        vector<string> cols;
        stringstream ss(cleanLine);
        string cell;
        while (getline(ss, cell, ',')) {
            cols.push_back(trimCell(cell));
        }
        // Handle trailing empty column if line ends with a comma
        if (!cleanLine.empty() && cleanLine.back() == ',') {
            cols.push_back("");
        }

        if (firstLine) {
            firstLine = false;
            if (!cols.empty() && (cols[0] == "src" || cols[0] == "source")) {
                continue;
            }
        }

        if (cols.size() < 7) {
            continue;
        }

        try {
            double duration = stod(cols[3]);
            double cost = stod(cols[4]);
            double distance = stod(cols[5]);
            graph.addEdge(cols[0], cols[1], cols[2], duration, cost, distance, cols[6]);
        } catch (...) {
            continue;
        }
    }

    return true;
}
