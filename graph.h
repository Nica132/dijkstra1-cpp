#pragma once

#include <cstddef>
#include <limits>
#include <string>
#include <vector>

constexpr int INF = std::numeric_limits<int>::max() / 4;

struct Edge {
    int to;
    int weight;
};

struct RandomGraphConfig {
    int vertices = 100;         
    int min_weight = 1;       
    int max_weight = 50;        
    double density = 0.2;        
    bool undirected = true;    
    bool allow_loops = false;      
    bool ensure_connected = true;   
    unsigned int seed = 42;         
};

class Graph {
public:
    explicit Graph(int vertices = 0);

    int vertex_count() const noexcept { return vertices_; }
    std::size_t edge_count() const noexcept;
    bool is_undirected() const noexcept { return undirected_; }
    void set_undirected(bool undirected) noexcept { undirected_ = undirected; }

    void add_edge(int from, int to, int weight);
    void add_edge(int from, int to, int weight, bool undirected);

    const std::vector<Edge>& neighbors(int vertex) const;
    const std::vector<std::vector<Edge>>& adjacency_list() const noexcept { return adj_; }

    void print_adjacency_matrix(int max_display_vertices = 20) const;

private:
    int vertices_ = 0;
    bool undirected_ = true;
    std::vector<std::vector<Edge>> adj_;

    void validate_vertex(int v) const;
};

Graph generate_random_graph(const RandomGraphConfig& config);

Graph load_graph_from_file(const std::string& filename, bool undirected = false);

void save_graph_to_file(const Graph& graph, const std::string& filename);
