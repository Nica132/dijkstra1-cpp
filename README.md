Parallel Dijkstra's Algorithm (C++17)

Coursework project for Programming Technologies (5th semester).  
Topic: Implementation and performance analysis of a parallel Dijkstra's algorithm for finding shortest paths in weighted graphs.

Project Overview

The project implements and compares two versions of Dijkstra's algorithm :
1. Sequential implementation — a classic shortest-path algorithm using dynamic adjacency lists (`std::vector`), serving as a correctness reference and execution time baseline.
2. Parallel implementation — a multithreaded version built on the C++ standard library (`std::thread`, `std::mutex`, `std::condition_variable`) with a persistent worker thread pool and barrier synchronization:
   - Phase 1: parallel search for local minimum distances across disjoint vertex ranges, followed by reduction to a global minimum.
   - Phase 2: parallel relaxation of outgoing edges from the selected vertex.
