#include "common/operation_dag.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <vector>

using kf::common::OperationDAG;

int main() {

    // Test 1: Invalid dependency.
    {
        OperationDAG dag;

        bool rejected = false;

        try {
            dag.add_operation(
                "invalid",
                []() {},
                {100}
            );
        } catch (const std::out_of_range&) {
            rejected = true;
        }

        assert(rejected);
    }

    // Test 2: Duplicate dependency.
    {
        OperationDAG dag;

        const auto first = dag.add_operation(
            "first",
            []() {}
        );

        bool rejected = false;

        try {
            dag.add_operation(
                "duplicate",
                []() {},
                {first, first}
            );
        } catch (const std::invalid_argument&) {
            rejected = true;
        }

        assert(rejected);
    }

    // Test 3: Empty callback.
    {
        OperationDAG dag;

        bool rejected = false;

        try {
            dag.add_operation(
                "empty",
                {}
            );
        } catch (const std::invalid_argument&) {
            rejected = true;
        }

        assert(rejected);
    }

    // Test 4: Sequential dependency chain.
    {
        OperationDAG dag;

        std::vector<int> order;

        const auto a = dag.add_operation(
            "addition",
            [&]() { order.push_back(1); }
        );

        const auto b = dag.add_operation(
            "multiplication",
            [&]() { order.push_back(2); },
            {a}
        );

        dag.add_operation(
            "subtraction",
            [&]() { order.push_back(3); },
            {b}
        );

        dag.execute(1);

        assert(order.size() == 3);
        assert(order[0] == 1);
        assert(order[1] == 2);
        assert(order[2] == 3);
    }

    // Test 5: Multiple independent branches.
    {
        OperationDAG dag;

        int a = 0;
        int b = 0;
        int c = 0;

        const auto first = dag.add_operation(
            "branch_a",
            [&]() { a = 10 + 5; }
        );

        const auto second = dag.add_operation(
            "branch_b",
            [&]() { b = 20 * 2; }
        );

        dag.add_operation(
            "dependent_operation",
            [&]() { c = a + b; },
            {first, second}
        );

        dag.execute(4);

        assert(a == 15);
        assert(b == 40);
        assert(c == 55);
    }

    std::cout
        << "Invalid dependency test: PASSED\n"
        << "Duplicate dependency test: PASSED\n"
        << "Empty callback test: PASSED\n"
        << "Dependency chain test: PASSED\n"
        << "Independent branch test: PASSED\n"
        << "ALL VALIDATION TESTS PASSED\n";

    return 0;
}
