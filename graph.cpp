#include "graph.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>

Graph::Graph(int vertices) : vertices_(vertices), adj_(vertices) {
    if (vertices < 0) {
        throw std::invalid_argument("Количество вершин не может быть отрицательным.");
    }
}

void Graph::validate_vertex(int v) const {
    if (v < 0 || v >= vertices_) {
        throw std::out_of_range("Индекс вершины выходит за пределы [0, " +
            std::to_string(vertices_ - 1) + "].");
    }
}

void Graph::add_edge(int from, int to, int weight) {
    add_edge(from, to, weight, undirected_);
}

void Graph::add_edge(int from, int to, int weight, bool undirected) {
    validate_vertex(from);
    validate_vertex(to);

    if (weight < 0) {
        throw std::invalid_argument("Алгоритм Дейкстры не поддерживает отрицательные веса рёбер.");
    }

    auto upsert = [](std::vector<Edge>& list, int target, int w) {
        for (auto& edge : list) {
            if (edge.to == target) {
                edge.weight = w;
                return;
            }
        }
        list.push_back({ target, w });
        };

    upsert(adj_[from], to, weight);
    if (undirected && from != to) {
        upsert(adj_[to], from, weight);
    }
}

const std::vector<Edge>& Graph::neighbors(int vertex) const {
    validate_vertex(vertex);
    return adj_[vertex];
}

std::size_t Graph::edge_count() const noexcept {
    std::size_t total = 0;
    for (const auto& list : adj_) {
        total += list.size();
    }
    return total;
}

void Graph::print_adjacency_matrix(int max_display_vertices) const {
    if (vertices_ == 0) {
        std::cout << "Граф пуст.\n";
        return;
    }

    int limit = std::min(vertices_, max_display_vertices);
    std::cout << "\nТекущий граф (матрица смежности";
    if (limit < vertices_) {
        std::cout << ", показаны первые " << limit << " из " << vertices_ << " вершин";
    }
    std::cout << "):\n    ";

    for (int j = 0; j < limit; ++j) {
        std::cout << std::setw(4) << (j + 1);
    }
    std::cout << "\n";

    std::vector<int> row(limit, INF);
    for (int i = 0; i < limit; ++i) {
        std::fill(row.begin(), row.end(), INF);
        row[i] = 0;
        for (const auto& edge : adj_[i]) {
            if (edge.to < limit) {
                row[edge.to] = edge.weight;
            }
        }

        std::cout << std::setw(3) << (i + 1) << " ";
        for (int j = 0; j < limit; ++j) {
            if (row[j] == INF) {
                std::cout << std::setw(4) << "INF";
            }
            else {
                std::cout << std::setw(4) << row[j];
            }
        }
        std::cout << "\n";
    }
}

Graph generate_random_graph(const RandomGraphConfig& config) {
    if (config.vertices <= 0) {
        throw std::invalid_argument("Размерность графа должна быть больше 0.");
    }
    if (config.min_weight < 0) {
        throw std::invalid_argument("Минимальный вес пути не может быть отрицательным.");
    }
    if (config.max_weight < config.min_weight) {
        throw std::invalid_argument("Максимальный вес пути не может быть меньше минимального.");
    }
    if (config.density < 0.0 || config.density > 1.0) {
        throw std::invalid_argument("Плотность графа должна находиться в диапазоне [0.0, 1.0].");
    }

    Graph graph(config.vertices);
    graph.set_undirected(config.undirected);

    unsigned int actual_seed = (config.seed == 0) ? std::random_device{}() : config.seed;
    std::mt19937 rng(actual_seed);
    std::uniform_int_distribution<int> weight_dist(config.min_weight, config.max_weight);
    std::uniform_real_distribution<double> prob_dist(0.0, 1.0);

    if (config.ensure_connected && config.vertices > 1) {
        std::vector<int> order(config.vertices);
        for (int i = 0; i < config.vertices; ++i) {
            order[i] = i;
        }
        std::shuffle(order.begin(), order.end(), rng);

        for (int i = 1; i < config.vertices; ++i) {
            graph.add_edge(order[i - 1], order[i], weight_dist(rng), config.undirected);
        }
    }

    const int n = config.vertices;
    if (config.undirected) {
        for (int i = 0; i < n; ++i) {
            for (int j = i; j < n; ++j) {
                if (i == j) {
                    if (config.allow_loops && prob_dist(rng) < (config.density * 0.5)) {
                        graph.add_edge(i, j, weight_dist(rng), true);
                    }
                }
                else if (prob_dist(rng) < config.density) {
                    graph.add_edge(i, j, weight_dist(rng), true);
                }
            }
        }
    }
    else {
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                if (i == j) {
                    if (config.allow_loops && prob_dist(rng) < (config.density * 0.5)) {
                        graph.add_edge(i, j, weight_dist(rng), false);
                    }
                }
                else if (prob_dist(rng) < config.density) {
                    graph.add_edge(i, j, weight_dist(rng), false);
                }
            }
        }
    }

    return graph;
}

Graph load_graph_from_file(const std::string& filename, bool undirected) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Не удалось открыть файл графа: " + filename);
    }

    int n = 0;
    if (!(file >> n) || n <= 0) {
        throw std::runtime_error("Некорректная размерность графа в файле: " + filename);
    }

    Graph graph(n);
    graph.set_undirected(undirected);

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            int weight = 0;
            if (!(file >> weight)) {
                throw std::runtime_error("Некорректный формат матрицы смежности в файле: " + filename);
            }

            if (weight == -1 || weight == 0) {
                continue;
            }
            if (weight < -1) {
                throw std::invalid_argument("Обнаружен отрицательный вес ребра в файле (" +
                    std::to_string(i + 1) + " -> " + std::to_string(j + 1) + ").");
            }

            graph.add_edge(i, j, weight, false);
        }
    }

    return graph;
}

void save_graph_to_file(const Graph& graph, const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        throw std::runtime_error("Не удалось создать файл для сохранения графа: " + filename);
    }

    const int n = graph.vertex_count();
    file << n << "\n";

    std::vector<int> row(n, 0);
    for (int i = 0; i < n; ++i) {
        std::fill(row.begin(), row.end(), 0);
        for (const auto& edge : graph.neighbors(i)) {
            row[edge.to] = edge.weight;
        }
        for (int j = 0; j < n; ++j) {
            file << row[j] << (j + 1 < n ? " " : "");
        }
        file << "\n";
    }
}
