#ifndef CSV_READER_H
#define CSV_READER_H

#include "Graph.h"
#include <string>

// Reads route network entries from a CSV file into a Graph.
class CSVReader {
public:
    // Parses a CSV file and upserts all valid routes into the graph.
    static bool loadRoutes(const std::string& filepath, Graph& graph);
};

#endif
