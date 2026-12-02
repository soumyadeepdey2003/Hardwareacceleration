#include "common/operation_dag.hpp"

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

int main()
{
    using kf::common::OperationDAG;

    std::cout << "===== OPERATION DAG RUNTIME VALIDATION =====\n";

    std::atomic<int> first{0};
    std::atomic<int> second{0};
    std::atomic<int> joined{0};

    OperationDAG graph;

    const auto a = graph.add_operation(
        "root_a",
        [&]() { first.store(1); }
    );

    const auto b = graph.add_operation(
        "root_b",
        [&]() { second.store(1); }
    );

    graph.add_operation(
        "join",
        [&]() {
            if (first.load() != 1 || second.load() != 1) {
                throw std::runtime_error(
                    "A dependent task executed before its parents."
                );
            }
            joined.store(1);
        },
        {a, b}
    );

    graph.execute(2);

    if (joined.load() != 1) {
        std::cerr << "[FAILED] Diamond dependency execution\n";
        return EXIT_FAILURE;
    }

    std::cout << "[PASSED] Independent roots and dependent join\n";

    bool duplicate_rejected = false;

    try {
        graph.add_operation("duplicate", []() {}, {a, a});
    }
    catch (const std::invalid_argument&) {
        duplicate_rejected = true;
    }

    if (!duplicate_rejected) {
        std::cerr << "[FAILED] Duplicate dependency rejection\n";
        return EXIT_FAILURE;
    }

    std::cout << "[PASSED] Duplicate dependency rejection\n";

    bool future_rejected = false;

    try {
        graph.add_operation(
            "future",
            []() {},
            {graph.size() + 10}
        );
    }
    catch (const std::out_of_range&) {
        future_rejected = true;
    }

    if (!future_rejected) {
        std::cerr << "[FAILED] Invalid dependency rejection\n";
        return EXIT_FAILURE;
    }

    std::cout << "[PASSED] Invalid dependency rejection\n";

    bool empty_rejected = false;

    try {
        graph.add_operation(
            "empty",
            OperationDAG::Operation{}
        );
    }
    catch (const std::invalid_argument&) {
        empty_rejected = true;
    }

    if (!empty_rejected) {
        std::cerr << "[FAILED] Empty operation rejection\n";
        return EXIT_FAILURE;
    }

    std::cout << "[PASSED] Empty operation rejection\n";

    OperationDAG failing_graph;

    failing_graph.add_operation(
        "throw",
        []() {
            throw std::runtime_error("Expected test exception.");
        }
    );

    bool exception_propagated = false;

    try {
        failing_graph.execute(1);
    }
    catch (const std::runtime_error&) {
        exception_propagated = true;
    }

    if (!exception_propagated) {
        std::cerr << "[FAILED] Worker exception propagation\n";
        return EXIT_FAILURE;
    }

    std::cout << "[PASSED] Worker exception propagation\n";
    std::cout << "All OperationDAG runtime tests passed.\n";

    return EXIT_SUCCESS;
}