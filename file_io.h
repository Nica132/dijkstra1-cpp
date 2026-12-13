#pragma once

#include "dijkstra.h"
#include "graph.h"
#include <string>
#include <vector>

using std::string;
using std::vector;

struct BenchmarkRow {
    int threads = 1;
    double seq_ms = 0.0;
    double par_ms = 0.0;
    double speedup = 0.0;
    bool distances_match = true;
};

void save_dijkstra_report(
    const string& filename,
    const Graph& graph,
    int start_vertex,
    const DijkstraResult& seq_result,
    const vector<BenchmarkRow>& benchmarks
);

void save_benchmark_csv(
    const string& filename,
    const vector<BenchmarkRow>& rows
);
