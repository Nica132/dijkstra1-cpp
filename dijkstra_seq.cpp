#include "dijkstra.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <stdexcept>

using namespace std;

DijkstraResult dijkstra_sequential(const Graph& graph, int start_vertex) {
    const int n = graph.vertex_count();
    if (n <= 0) {
        throw invalid_argument("Граф не содержит вершин.");
    }
    if (start_vertex < 0 || start_vertex >= n) {
        throw out_of_range("Некорректный номер стартовой вершины.");
    }

    auto start_time = chrono::high_resolution_clock::now();

    vector<int> dist(n, INF);
    vector<int> prev(n, -1);
    vector<uint8_t> visited(n, 0);
    dist[start_vertex] = 0;

    for (int step = 0; step < n; ++step) {
        int current_vertex = -1;
        int min_distance = INF;

        for (int v = 0; v < n; ++v) {
            if (!visited[v] && dist[v] < min_distance) {
                min_distance = dist[v];
                current_vertex = v;
            }
        }

        if (current_vertex == -1 || min_distance == INF) {
            break;
        }

        visited[current_vertex] = 1;

        for (const auto& edge : graph.neighbors(current_vertex)) {
            if (!visited[edge.to] && dist[current_vertex] + edge.weight < dist[edge.to]) {
                dist[edge.to] = dist[current_vertex] + edge.weight;
                prev[edge.to] = current_vertex;
            }
        }
    }

    auto end_time = chrono::high_resolution_clock::now();
    double ms = chrono::duration<double, milli>(end_time - start_time).count();

    return { move(dist), move(prev), ms };
}

vector<int> restore_path(const vector<int>& previous, int start_vertex, int destination) {
    const int n = static_cast<int>(previous.size());
    if (start_vertex < 0 || start_vertex >= n || destination < 0 || destination >= n) {
        throw out_of_range("Некорректный индекс вершины при восстановлении пути.");
    }

    vector<int> path;
    for (int cur = destination; cur != -1; cur = previous[cur]) {
        path.push_back(cur);
        if (cur == start_vertex) {
            break;
        }
    }

    reverse(path.begin(), path.end());
    if (path.empty() || path.front() != start_vertex) {
        return {};
    }
    return path;
}
