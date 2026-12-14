#define NOMINMAX
#include "dijkstra.h"
#include "file_io.h"
#include "graph.h"

#include <clocale>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include <windows.h>

using namespace std;

namespace {

    void clear_input_buffer() {
        cin.clear();
        cin.ignore((numeric_limits<streamsize>::max)(), '\n');
    }

    int read_choice(int min_val, int max_val) {
        int value = 0;
        while (true) {
            cout << "Выберите пункт (" << min_val << "-" << max_val << "): ";
            if (cin >> value && value >= min_val && value <= max_val) {
                clear_input_buffer();
                return value;
            }
            cout << "[!] Ошибка ввода. Введите число от " << min_val << " до " << max_val << ".\n";
            clear_input_buffer();
        }
    }

    int read_int_in_range(const string& prompt, int min_val, int max_val) {
        int value = 0;
        while (true) {
            cout << prompt;
            if (cin >> value && value >= min_val && value <= max_val) {
                clear_input_buffer();
                return value;
            }
            cout << "[!] Введите число от " << min_val << " до " << max_val << ".\n";
            clear_input_buffer();
        }
    }

    void print_header() {
        cout << "\n";
        cout << "+----------------------------------------------------------+\n";
        cout << "|          ПАРАЛЛЕЛЬНЫЙ АЛГОРИТМ ДЕЙКСТРЫ (C++17)         |\n";
        cout << "|         Поиск кратчайших путей на взвешенных графах       |\n";
        cout << "+----------------------------------------------------------+\n";
    }

    void print_menu() {
        cout << "\nМеню:\n";
        cout << "  1. Быстрый авто-запуск (граф 1000 вершин, потоки 1, 2, 4, 8)\n";
        cout << "  2. Демонстрационный граф (10 вершин, матрица и путь)\n";
        cout << "  3. Нагрузочный тест (2500 вершин, замеры и сохранение)\n";
        cout << "  4. Загрузить граф из файла (по умолчанию tests/sample_graph.txt)\n";
        cout << "  5. Генерация графа с заданными параметрами\n";
        cout << "  0. Выход\n";
    }

    void print_path_summary(const Graph& graph, const DijkstraResult& result, int start_v, int target_v) {
        cout << "\nМаршрут: вершина " << (start_v + 1) << " -> вершина " << (target_v + 1) << "\n";

        if (target_v < 0 || target_v >= graph.vertex_count() || result.distances[target_v] >= INF) {
            cout << "Результат: целевая вершина недостижима.\n";
            return;
        }

        vector<int> path = restore_path(result.previous, start_v, target_v);
        if (path.empty()) {
            cout << "Результат: путь не найден.\n";
            return;
        }

        cout << "Длина пути: " << result.distances[target_v] << " | Вершин в пути: " << path.size() << "\n";
        cout << "Путь: ";
        for (size_t i = 0; i < path.size(); ++i) {
            cout << (path[i] + 1);
            if (i + 1 < path.size()) {
                cout << " -> ";
            }
        }
        cout << "\n";
    }

    void run_experiment(const Graph& graph, int start_v, int target_v, bool export_files, bool show_matrix) {
        const vector<int> thread_counts = { 1, 2, 4, 8 };

        cout << "\nПараметры графа: вершин = " << graph.vertex_count()
            << ", рёбер (записей в списках смежности) = " << graph.edge_count() << "\n";

        if (show_matrix) {
            graph.print_adjacency_matrix(15);
        }

        DijkstraResult seq_res = dijkstra_sequential(graph, start_v);
        cout << fixed << setprecision(3);
        cout << "Последовательный алгоритм: " << seq_res.elapsed_ms << " мс\n\n";

        cout << "Потоки | Время (мс)  | Ускорение | Сверка\n";
        cout << "-------+-------------+-----------+-------\n";

        vector<BenchmarkRow> benchmarks;
        benchmarks.reserve(thread_counts.size());

        for (int t : thread_counts) {
            DijkstraResult par_res = dijkstra_parallel(graph, start_v, t);
            bool ok = (par_res.distances == seq_res.distances);
            double speedup = (par_res.elapsed_ms > 0.0)
                ? (seq_res.elapsed_ms / par_res.elapsed_ms)
                : 0.0;

            benchmarks.push_back({ t, seq_res.elapsed_ms, par_res.elapsed_ms, speedup, ok });

            cout << setw(6) << t
                << " | " << setw(11) << par_res.elapsed_ms
                << " | " << setw(8) << speedup << "x"
                << " | " << (ok ? "OK" : "FAIL") << "\n";
        }

        print_path_summary(graph, seq_res, start_v, target_v);

        if (export_files) {
            const string report_name = "dijkstra_report.txt";
            const string csv_name = "dijkstra_benchmarks.csv";
            save_dijkstra_report(report_name, graph, start_v, seq_res, benchmarks);
            save_benchmark_csv(csv_name, benchmarks);
            cout << "\nФайлы сохранены: " << report_name << ", " << csv_name << "\n";
        }
    }

    Graph build_custom_graph_interactive() {
        RandomGraphConfig cfg;
        cfg.vertices = read_int_in_range("Количество вершин (2..10000): ", 2, 10000);
        cfg.min_weight = read_int_in_range("Минимальный вес ребра (0..1000): ", 0, 1000);
        cfg.max_weight = read_int_in_range(
            "Максимальный вес ребра (" + to_string(cfg.min_weight) + "..10000): ",
            cfg.min_weight, 10000);
        int density_pct = read_int_in_range("Плотность рёбер в % (1..100): ", 1, 100);
        cfg.density = static_cast<double>(density_pct) / 100.0;
        cfg.undirected = (read_int_in_range("Тип графа (1 - неориентированный, 0 - ориентированный): ", 0, 1) == 1);
        cfg.ensure_connected = true;
        cfg.seed = 42;
        return generate_random_graph(cfg);
    }

} // namespace

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    setlocale(LC_ALL, ".1251");

    print_header();

    while (true) {
        print_menu();
        int choice = read_choice(0, 5);

        try {
            if (choice == 0) {
                cout << "\nЗавершение работы.\n";
                break;
            }
            if (choice == 1) {
                Graph g = generate_default_graph();
                run_experiment(g, 0, g.vertex_count() - 1, true, false);
            }
            else if (choice == 2) {
                Graph g = generate_small_demo_graph();
                run_experiment(g, 0, g.vertex_count() - 1, false, true);
            }
            else if (choice == 3) {
                Graph g = generate_benchmark_graph(2500);
                run_experiment(g, 0, g.vertex_count() - 1, true, false);
            }
            else if (choice == 4) {
                string path;
                cout << "Путь к файлу [Enter = tests/sample_graph.txt]: ";
                getline(cin, path);
                if (path.empty()) {
                    path = "tests/sample_graph.txt";
                }
                Graph g = load_graph_from_file(path, false);
                run_experiment(g, 0, g.vertex_count() - 1, true, (g.vertex_count() <= 20));
            }
            else if (choice == 5) {
                Graph g = build_custom_graph_interactive();
                run_experiment(g, 0, g.vertex_count() - 1, true, (g.vertex_count() <= 15));
            }
        }
        catch (const exception& ex) {
            cout << "\n[Ошибка] " << ex.what() << "\n";
        }
    }

    return 0;
}
