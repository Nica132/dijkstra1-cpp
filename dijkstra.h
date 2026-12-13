#pragma once

#include "graph.h"
#include <vector>

using std::vector;

struct DijkstraResult {
    vector<int> distances;
    vector<int> previous;
    double elapsed_ms = 0.0;
};

DijkstraResult dijkstra_sequential(const Graph& graph, int start_vertex);

DijkstraResult dijkstra_parallel(const Graph& graph, int start_vertex, int num_threads);

vector<int> restore_path(const vector<int>& previous, int start_vertex, int destination);
