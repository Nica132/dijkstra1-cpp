#include "dijkstra.h"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <thread>

using namespace std;

DijkstraResult dijkstra_parallel(const Graph& graph, int start_vertex, int num_threads) {
    const int n = graph.vertex_count();
    if (n <= 0) {
        throw invalid_argument("Граф не содержит вершин.");
    }
    if (start_vertex < 0 || start_vertex >= n) {
        throw out_of_range("Некорректный номер стартовой вершины.");
    }
    if (num_threads <= 0) {
        throw invalid_argument("Количество потоков должно быть больше нуля.");
    }

    const int workers_count = min(num_threads, n);
    auto start_time = chrono::high_resolution_clock::now();

    vector<int> dist(n, INF);
    vector<int> prev(n, -1);
    vector<uint8_t> visited(n, 0);
    dist[start_vertex] = 0;

    vector<int> local_vertex(workers_count, -1);
    vector<int> local_min(workers_count, INF);

    mutex mtx;
    condition_variable cv_start;
    condition_variable cv_done;

    int phase = 0;
    int generation = 0;
    int finished_workers = 0;
    int active_vertex = -1;

    auto worker_fn = [&](int tid) {
        const int chunk = (n + workers_count - 1) / workers_count;
        const int left = tid * chunk;
        const int right = min(n, left + chunk);
        int seen_gen = 0;

        while (true) {
            int current_phase = 0;
            {
                unique_lock<mutex> lock(mtx);
                cv_start.wait(lock, [&] { return generation > seen_gen; });
                seen_gen = generation;
                current_phase = phase;
            }

            if (current_phase == 3) {
                break;
            }

            if (current_phase == 1) {
                int best_v = -1;
                int best_d = INF;
                for (int v = left; v < right; ++v) {
                    if (!visited[v] && dist[v] < best_d) {
                        best_d = dist[v];
                        best_v = v;
                    }
                }
                local_vertex[tid] = best_v;
                local_min[tid] = best_d;
            }
            else if (current_phase == 2) {
                const auto& neighbors = graph.neighbors(active_vertex);
                const int m = static_cast<int>(neighbors.size());
                const int e_chunk = (m + workers_count - 1) / workers_count;
                const int e_left = tid * e_chunk;
                const int e_right = min(m, e_left + e_chunk);
                const int base_dist = dist[active_vertex];

                for (int idx = e_left; idx < e_right; ++idx) {
                    const int to = neighbors[idx].to;
                    const int weight = neighbors[idx].weight;
                    if (!visited[to] && base_dist + weight < dist[to]) {
                        dist[to] = base_dist + weight;
                        prev[to] = active_vertex;
                    }
                }
            }

            {
                lock_guard<mutex> lock(mtx);
                if (++finished_workers == workers_count) {
                    cv_done.notify_one();
                }
            }
        }
        };

    auto run_phase = [&](int target_phase) {
        {
            lock_guard<mutex> lock(mtx);
            finished_workers = 0;
            phase = target_phase;
            ++generation;
        }
        cv_start.notify_all();

        unique_lock<mutex> lock(mtx);
        cv_done.wait(lock, [&] { return finished_workers == workers_count; });
        };

    vector<thread> threads;
    threads.reserve(workers_count);
    for (int t = 0; t < workers_count; ++t) {
        threads.emplace_back(worker_fn, t);
    }

    for (int step = 0; step < n; ++step) {
        run_phase(1);

        int global_vertex = -1;
        int global_min = INF;
        for (int t = 0; t < workers_count; ++t) {
            if (local_min[t] < global_min) {
                global_min = local_min[t];
                global_vertex = local_vertex[t];
            }
        }

        if (global_vertex == -1 || global_min == INF) {
            break;
        }

        visited[global_vertex] = 1;
        active_vertex = global_vertex;

        if (!graph.neighbors(global_vertex).empty()) {
            run_phase(2);
        }
    }

    {
        lock_guard<mutex> lock(mtx);
        phase = 3;
        ++generation;
    }
    cv_start.notify_all();

    for (auto& th : threads) {
        th.join();
    }

    auto end_time = chrono::high_resolution_clock::now();
    double ms = chrono::duration<double, milli>(end_time - start_time).count();

    return { move(dist), move(prev), ms };
}
