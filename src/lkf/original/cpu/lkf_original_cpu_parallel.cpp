#include "lkf/lkf_original_cpu_parallel.hpp"
#include "lkf/lkf_original_cpu.hpp"

#include <algorithm>
#include <atomic>
#include <thread>
#include <vector>

namespace kf::lkf::original::cpu::parallel {

namespace {

std::size_t resolve_worker_count(
    std::size_t requested,
    std::size_t count
) {
    if (count == 0) return 0;

    std::size_t workers = requested;

    if (workers == 0) {
        workers = std::thread::hardware_concurrency();
    }

    if (workers == 0) workers = 1;

    return std::min(workers, count);
}

template <typename Input, typename Output, typename Function>
bool parallel_map(
    const std::vector<Input>& input,
    std::vector<Output>& output,
    std::size_t requested_workers,
    Function function
) {
    const std::size_t count = input.size();

    if (count == 0) {
        output.clear();
        return true;
    }

    const std::size_t workers =
        resolve_worker_count(requested_workers, count);

    std::vector<Output> temporary(count);
    std::atomic<std::size_t> next{0};
    std::atomic<bool> failed{false};

    auto task = [&]() {
        while (!failed.load(std::memory_order_relaxed)) {
            const std::size_t index =
                next.fetch_add(1, std::memory_order_relaxed);

            if (index >= count) break;

            if (!function(input[index], temporary[index])) {
                failed.store(true, std::memory_order_relaxed);
            }
        }
    };

    std::vector<std::thread> threads;
    threads.reserve(workers > 0 ? workers - 1 : 0);

    try {
        for (std::size_t i = 1; i < workers; ++i) {
            threads.emplace_back(task);
        }
    }
    catch (...) {
        for (auto& thread : threads) {
            if (thread.joinable()) thread.join();
        }
        throw;
    }

    task();

    for (auto& thread : threads) {
        thread.join();
    }

    if (failed.load(std::memory_order_relaxed)) {
        return false;
    }

    output.swap(temporary);
    return true;
}

} // namespace

bool predict_state_batch(
    const std::vector<State>& previous,
    double dt,
    std::vector<State>& predicted,
    std::size_t worker_count
) {
    return parallel_map(
        previous,
        predicted,
        worker_count,
        [dt](const State& input, State& output) {
            return cpu::predict_state(input, dt, output);
        }
    );
}

bool predict_covariance_batch(
    const std::vector<Covariance>& previous,
    const FilterParameters& parameters,
    std::vector<Covariance>& predicted,
    std::size_t worker_count
) {
    return parallel_map(
        previous,
        predicted,
        worker_count,
        [&parameters](const Covariance& input, Covariance& output) {
            return cpu::predict_covariance(
                input, parameters, output
            );
        }
    );
}

bool calculate_innovation_batch(
    const std::vector<State>& predicted,
    const std::vector<Measurement>& measurements,
    std::vector<Innovation>& innovations,
    std::size_t worker_count
) {
    if (predicted.size() != measurements.size()) {
        return false;
    }

    const std::size_t count = predicted.size();

    if (count == 0) {
        innovations.clear();
        return true;
    }

    std::vector<Innovation> temporary(count);
    std::atomic<std::size_t> next{0};
    std::atomic<bool> failed{false};

    const std::size_t workers =
        resolve_worker_count(worker_count, count);

    auto task = [&]() {
        while (!failed.load(std::memory_order_relaxed)) {
            const std::size_t index =
                next.fetch_add(1, std::memory_order_relaxed);

            if (index >= count) break;

            if (!cpu::calculate_innovation(
                predicted[index],
                measurements[index],
                temporary[index]
            )) {
                failed.store(true, std::memory_order_relaxed);
            }
        }
    };

    std::vector<std::thread> threads;
    threads.reserve(workers > 0 ? workers - 1 : 0);

    try {
        for (std::size_t i = 1; i < workers; ++i) {
            threads.emplace_back(task);
        }
    }
    catch (...) {
        for (auto& thread : threads) {
            if (thread.joinable()) thread.join();
        }
        throw;
    }

    task();

    for (auto& thread : threads) {
        thread.join();
    }

    if (failed.load(std::memory_order_relaxed)) {
        return false;
    }

    innovations.swap(temporary);
    return true;
}

} // namespace kf::lkf::original::cpu::parallel