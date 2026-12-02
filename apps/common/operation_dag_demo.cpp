#include "common/operation_dag.hpp"

#include <iostream>

int main() {
    kf::common::OperationDAG dag;

    double predicted_position = 0.0;
    double predicted_velocity = 0.0;
    double corrected_position = 0.0;

    const auto position_prediction = dag.add_operation(
        "position prediction",
        [&]() {
            predicted_position = 10.0 + 0.5;
        }
    );

    const auto velocity_prediction = dag.add_operation(
        "velocity prediction",
        [&]() {
            predicted_velocity = 2.0 + 0.25;
        }
    );

    dag.add_operation(
        "position correction",
        [&]() {
            corrected_position =
                predicted_position + predicted_velocity * 0.1;
        },
        {position_prediction, velocity_prediction}
    );

    dag.execute();

    std::cout
        << "Predicted position: " << predicted_position << '\n'
        << "Predicted velocity: " << predicted_velocity << '\n'
        << "Corrected position: " << corrected_position << '\n';

    return 0;
}
