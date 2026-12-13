#include "file_io.h"

#include <fstream>
#include <iomanip>
#include <stdexcept>

using namespace std;

void save_dijkstra_report(
    const string& filename,
    const Graph& graph,
    int start_vertex,
    const DijkstraResult& seq_result,
    const vector<BenchmarkRow>& benchmarks
) {
    if (filename.empty()) {
        throw invalid_argument("Имя файла отчёта не может быть пустым.");
    }

    const int n = graph.vertex_count();
    if (start_vertex < 0 || start_vertex >= n) {
        throw out_of_range("Некорректный индекс стартовой вершины при формировании отчёта.");
    }
    if (static_cast<int>(seq_result.distances.size()) != n ||
        static_cast<int>(seq_result.previous.size()) != n) {
        throw invalid_argument("Размер массивов результатов не совпадает с числом вершин графа.");
    }

    ofstream out(filename);
    if (!out.is_open()) {
        throw runtime_error("Не удалось открыть файл для записи отчёта: " + filename);
    }

    out << "=== ОТЧЁТ ПО АЛГОРИТМУ ДЕЙКСТРЫ ===\n";
    out << "Вершин в графе: " << n << "\n";
    out << "Рёбер (записей в списках смежности): " << graph.edge_count() << "\n";
    out << "Стартовая вершина: " << (start_vertex + 1) << "\n";
    out << fixed << setprecision(3);
    out << "Время последовательного алгоритма: " << seq_result.elapsed_ms << " мс\n\n";

    if (!benchmarks.empty()) {
        out << "--- Сравнение с параллельной версией ---\n";
        out << "Потоки | Посл. (мс) | Парал. (мс) | Ускорение | Сверка\n";
        for (const auto& row : benchmarks) {
            out << setw(6) << row.threads << " | "
                << setw(10) << row.seq_ms << " | "
                << setw(11) << row.par_ms << " | "
                << setw(8) << row.speedup << "x | "
                << (row.distances_match ? "OK" : "FAIL") << "\n";
        }
        out << "\n";
    }

    out << "--- Кратчайшие расстояния и пути от вершины " << (start_vertex + 1) << " ---\n";
    for (int v = 0; v < n; ++v) {
        out << "До вершины " << (v + 1) << ": ";
        if (seq_result.distances[v] >= INF) {
            out << "недостижима\n";
            continue;
        }

        out << "расстояние = " << seq_result.distances[v] << ", путь: ";
        vector<int> path = restore_path(seq_result.previous, start_vertex, v);
        for (size_t i = 0; i < path.size(); ++i) {
            out << (path[i] + 1);
            if (i + 1 < path.size()) {
                out << " -> ";
            }
        }
        out << "\n";
    }

    if (!out.good()) {
        throw runtime_error("Ошибка при записи данных в файл отчёта: " + filename);
    }
}

void save_benchmark_csv(
    const string& filename,
    const vector<BenchmarkRow>& rows
) {
    if (filename.empty()) {
        throw invalid_argument("Имя CSV-файла не может быть пустым.");
    }

    ofstream out(filename);
    if (!out.is_open()) {
        throw runtime_error("Не удалось открыть файл для записи замеров: " + filename);
    }

    out << "threads,seq_ms,par_ms,speedup,matches\n";
    out << fixed << setprecision(3);
    for (const auto& row : rows) {
        out << row.threads << ","
            << row.seq_ms << ","
            << row.par_ms << ","
            << row.speedup << ","
            << (row.distances_match ? 1 : 0) << "\n";
    }

    if (!out.good()) {
        throw runtime_error("Ошибка при записи CSV-файла: " + filename);
    }
}
