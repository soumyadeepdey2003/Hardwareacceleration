#include "common/operation_dag.hpp"

#include <atomic>
#include <cassert>
#include <iostream>
#include <stdexcept>

using kf::common::OperationDAG;

int main() {
    OperationDAG dag;

    int left = 0;
    int right = 0;
    int product = 0;
    int result = 0;

    std::atomic<bool> left_finished{false};
    std::atomic<bool> right_finished{false};
    std::atomic<bool> product_finished{false};

    const auto left_task = dag.add_operation(
        "left addition",
        [&]() {
            left = 2 + 3;
            left_finished.store(true);
        }
    );

    const auto right_task = dag.add_operation(
        "right multiplication",
        [&]() {
            right = 4 * 5;
            right_finished.store(true);
        }
    );

    const auto product_task = dag.add_operation(
        "dependent multiplication",
        [&]() {
            assert(left_finished.load());
            assert(right_finished.load());

            product = left * right;
            product_finished.store(true);
        },
        {left_task, right_task}
    );

    dag.add_operation(
        "dependent subtraction",
        [&]() {
            assert(product_finished.load());
            result = product - 7;
        },
        {product_task}
    );

    assert(dag.size() == 4);

    dag.execute(4);

    assert(left == 5);
    assert(right == 20);
    assert(product == 100);
    assert(result == 93);

    // Verify that callback exceptions propagate to the caller.
    OperationDAG failing_dag;

    failing_dag.add_operation(
        "intentional failure",
        []() {
            throw std::runtime_error("Expected test exception.");
        }
    );

    bool exception_received = false;

    try {
        failing_dag.execute(2);
    } catch (const std::runtime_error&) {
        exception_received = true;
    }

    assert(exception_received);

    // Verify empty graphs are valid.
    OperationDAG empty_dag;
    empty_dag.execute(2);

    std::cout
        << "Independent operations: PASSED\n"
        << "Dependency ordering: PASSED\n"
        << "Exception propagation: PASSED\n"
        << "Empty graph handling: PASSED\n"
        << "Operation DAG tests: ALL TESTS PASSED\n";

    return 0;
}
