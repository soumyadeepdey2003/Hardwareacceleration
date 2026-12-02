#include "lkf/lkf_original.hpp"
#include "common/operation_dag.hpp"

#include <array>
#include <cmath>
#include <memory>
#include <optional>
#include <vector>

namespace kf {
namespace lkf {
namespace {

using DAG = kf::common::OperationDAG;
using TaskId = DAG::TaskId;

struct Scalar {
    std::shared_ptr<double> value;
    std::optional<TaskId> ready;
};

// Every arithmetic operation creates an individual DAG task.
// The graph dependencies preserve the exact dataflow of the equations.
class ScalarGraph {
public:
    Scalar constant(double value)
    {
        Scalar result;
        result.value = std::make_shared<double>(value);
        result.ready = std::nullopt;
        return result;
    }

    Scalar add(const Scalar& a, const Scalar& b)
    {
        return binary("scalar_add", a, b,
            [](double x, double y) { return x + y; });
    }

    Scalar sub(const Scalar& a, const Scalar& b)
    {
        return binary("scalar_subtract", a, b,
            [](double x, double y) { return x - y; });
    }

    Scalar mul(const Scalar& a, const Scalar& b)
    {
        return binary("scalar_multiply", a, b,
            [](double x, double y) { return x * y; });
    }

    Scalar div(const Scalar& a, const Scalar& b)
    {
        return binary("scalar_divide", a, b,
            [](double x, double y) { return x / y; });
    }

    void execute(std::size_t workers)
    {
        dag_.execute(workers);
    }

    static double get(const Scalar& value)
    {
        return *value.value;
    }

private:
    DAG dag_;

    Scalar binary(
        const char* name,
        const Scalar& a,
        const Scalar& b,
        double (*operation)(double, double))
    {
        Scalar result;
        result.value = std::make_shared<double>(0.0);

        std::vector<TaskId> dependencies;

        if (a.ready.has_value()) {
            dependencies.push_back(*a.ready);
        }

        if (b.ready.has_value() &&
            (!a.ready.has_value() || *b.ready != *a.ready)) {
            dependencies.push_back(*b.ready);
        }

        const auto av = a.value;
        const auto bv = b.value;
        const auto output = result.value;

        result.ready = dag_.add_operation(
            name,
            [av, bv, output, operation]() {
                *output = operation(*av, *bv);
            },
            dependencies);

        return result;
    }
};

template <std::size_t R, std::size_t K, std::size_t C>
std::array<Scalar, R * C> matrix_multiply(
    ScalarGraph& graph,
    const std::array<Scalar, R * K>& A,
    const std::array<Scalar, K * C>& B)
{
    std::array<Scalar, R * C> result{};

    for (std::size_t r = 0; r < R; ++r) {
        for (std::size_t c = 0; c < C; ++c) {
            Scalar sum = graph.constant(0.0);

            for (std::size_t k = 0; k < K; ++k) {
                const Scalar product =
                    graph.mul(A[r * K + k], B[k * C + c]);

                sum = graph.add(sum, product);
            }

            result[r * C + c] = sum;
        }
    }

    return result;
}

template <std::size_t R, std::size_t C>
std::array<Scalar, R * C> transpose(
    const std::array<Scalar, R * C>& A)
{
    std::array<Scalar, R * C> result{};

    for (std::size_t r = 0; r < R; ++r) {
        for (std::size_t c = 0; c < C; ++c) {
            result[c * R + r] = A[r * C + c];
        }
    }

    return result;
}

template <std::size_t R, std::size_t C>
std::array<Scalar, R * C> matrix_add(
    ScalarGraph& graph,
    const std::array<Scalar, R * C>& A,
    const std::array<Scalar, R * C>& B)
{
    std::array<Scalar, R * C> result{};

    for (std::size_t i = 0; i < R * C; ++i) {
        result[i] = graph.add(A[i], B[i]);
    }

    return result;
}

template <std::size_t R, std::size_t C>
std::array<Scalar, R * C> matrix_subtract(
    ScalarGraph& graph,
    const std::array<Scalar, R * C>& A,
    const std::array<Scalar, R * C>& B)
{
    std::array<Scalar, R * C> result{};

    for (std::size_t i = 0; i < R * C; ++i) {
        result[i] = graph.sub(A[i], B[i]);
    }

    return result;
}

template <std::size_t N>
bool finite_values(const std::array<double, N>& values)
{
    for (double value : values) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    return true;
}

// The conventional adjugate/determinant inverse is expanded into
// individual scalar multiplication, subtraction, addition, and division tasks.
std::array<Scalar, 9> inverse3(
    ScalarGraph& g,
    const std::array<Scalar, 9>& A,
    Scalar& determinant)
{
    const Scalar& a = A[0];
    const Scalar& b = A[1];
    const Scalar& c = A[2];
    const Scalar& d = A[3];
    const Scalar& e = A[4];
    const Scalar& f = A[5];
    const Scalar& h = A[7];
    const Scalar& i = A[8];
    const Scalar& gg = A[6];

    const Scalar ei_fh = g.sub(g.mul(e, i), g.mul(f, h));
    const Scalar di_fg = g.sub(g.mul(d, i), g.mul(f, gg));
    const Scalar dh_eg = g.sub(g.mul(d, h), g.mul(e, gg));

    const Scalar term0 = g.mul(a, ei_fh);
    const Scalar term1 = g.mul(b, di_fg);
    const Scalar term2 = g.mul(c, dh_eg);

    determinant = g.add(
        g.sub(term0, term1),
        term2);

    std::array<Scalar, 9> result{};

    result[0] = ei_fh;
    result[1] = g.sub(g.mul(c, h), g.mul(b, i));
    result[2] = g.sub(g.mul(b, f), g.mul(c, e));

    result[3] = g.sub(g.mul(f, gg), g.mul(d, i));
    result[4] = g.sub(g.mul(a, i), g.mul(c, gg));
    result[5] = g.sub(g.mul(c, d), g.mul(a, f));

    result[6] = dh_eg;
    result[7] = g.sub(g.mul(b, gg), g.mul(a, h));
    result[8] = g.sub(g.mul(a, e), g.mul(b, d));

    for (Scalar& value : result) {
        value = g.div(value, determinant);
    }

    return result;
}

bool valid_parameters(const Parameters& p)
{
    if (!std::isfinite(p.dt) ||
        !std::isfinite(p.acceleration_variance) ||
        p.dt < 0.0 ||
        p.acceleration_variance < 0.0) {
        return false;
    }

    return finite_values(p.R);
}

} // namespace

bool original_parallel_step(
    Track& track,
    const Measurement& measurement,
    const Parameters& parameters,
    std::size_t worker_count)
{
    if (!valid_parameters(parameters) ||
        !finite_values(track.x) ||
        !finite_values(track.P)) {
        return false;
    }

    if (measurement.valid && !finite_values(measurement.z)) {
        return false;
    }

    constexpr std::size_t N = STATE_DIM;
    constexpr std::size_t M = MEAS_DIM;

    ScalarGraph graph;

    // ---------------------------------------------------------
    // Constants and process-noise coefficients.
    // These are also represented as scalar arithmetic tasks.
    // ---------------------------------------------------------

    const Scalar dt = graph.constant(parameters.dt);
    const Scalar sa2 = graph.constant(parameters.acceleration_variance);

    const Scalar dt2 = graph.mul(dt, dt);
    const Scalar dt3 = graph.mul(dt2, dt);
    const Scalar dt4 = graph.mul(dt2, dt2);

    const Scalar q_pp =
        graph.div(graph.mul(sa2, dt4), graph.constant(4.0));

    const Scalar q_pv =
        graph.div(graph.mul(sa2, dt3), graph.constant(2.0));

    const Scalar q_vv =
        graph.mul(sa2, dt2);

    // ---------------------------------------------------------
    // F, F^T, H and H^T.
    // ---------------------------------------------------------

    std::array<Scalar, N * N> F{};
    std::array<Scalar, M * N> H{};

    for (std::size_t r = 0; r < N; ++r) {
        for (std::size_t c = 0; c < N; ++c) {
            F[r * N + c] =
                graph.constant(r == c ? 1.0 : 0.0);
        }
    }

    for (std::size_t axis = 0; axis < 3; ++axis) {
        F[axis * N + axis + 3] = dt;
    }

    for (std::size_t r = 0; r < M; ++r) {
        for (std::size_t c = 0; c < N; ++c) {
            H[r * N + c] =
                graph.constant((r == c) ? 1.0 : 0.0);
        }
    }

    const auto Ft = transpose<N, N>(F);
    const auto Ht = transpose<M, N>(H);

    // ---------------------------------------------------------
    // 1. State prediction: x_pred = F * x.
    // ---------------------------------------------------------

    std::array<Scalar, N> x{};
    for (std::size_t i = 0; i < N; ++i) {
        x[i] = graph.constant(track.x[i]);
    }

    std::array<Scalar, N> x_pred{};

    for (std::size_t r = 0; r < N; ++r) {
        Scalar sum = graph.constant(0.0);

        for (std::size_t c = 0; c < N; ++c) {
            sum = graph.add(
                sum,
                graph.mul(F[r * N + c], x[c]));
        }

        x_pred[r] = sum;
    }

    // ---------------------------------------------------------
    // 2. Covariance prediction: F * P * F^T + Q.
    // ---------------------------------------------------------

    std::array<Scalar, N * N> P{};

    for (std::size_t i = 0; i < N * N; ++i) {
        P[i] = graph.constant(track.P[i]);
    }

    const auto FP =
        matrix_multiply<N, N, N>(graph, F, P);

    const auto FPFt =
        matrix_multiply<N, N, N>(graph, FP, Ft);

    std::array<Scalar, N * N> Q{};

    for (std::size_t r = 0; r < N; ++r) {
        for (std::size_t c = 0; c < N; ++c) {
            Q[r * N + c] = graph.constant(0.0);
        }
    }

    for (std::size_t axis = 0; axis < 3; ++axis) {
        Q[axis * N + axis] = q_pp;
        Q[axis * N + axis + 3] = q_pv;
        Q[(axis + 3) * N + axis] = q_pv;
        Q[(axis + 3) * N + axis + 3] = q_vv;
    }

    const auto P_pred =
        matrix_add<N, N>(graph, FPFt, Q);

    // ---------------------------------------------------------
    // Prediction-only path for a missing measurement.
    // ---------------------------------------------------------

    if (!measurement.valid) {
        graph.execute(worker_count);

        StateVector new_x{};
        Covariance new_P{};

        for (std::size_t i = 0; i < N; ++i) {
            new_x[i] = ScalarGraph::get(x_pred[i]);
        }

        for (std::size_t i = 0; i < N * N; ++i) {
            new_P[i] = ScalarGraph::get(P_pred[i]);
        }

        if (!finite_values(new_x) || !finite_values(new_P)) {
            return false;
        }

        track.x = new_x;
        track.P = new_P;
        return true;
    }

    // ---------------------------------------------------------
    // 3. Innovation: y = z - H*x_pred.
    // ---------------------------------------------------------

    std::array<Scalar, M> z{};
    std::array<Scalar, M> innovation{};

    for (std::size_t i = 0; i < M; ++i) {
        z[i] = graph.constant(measurement.z[i]);
    }

    for (std::size_t r = 0; r < M; ++r) {
        Scalar predicted = graph.constant(0.0);

        for (std::size_t c = 0; c < N; ++c) {
            predicted = graph.add(
                predicted,
                graph.mul(H[r * N + c], x_pred[c]));
        }

        innovation[r] = graph.sub(z[r], predicted);
    }

    // ---------------------------------------------------------
    // 4. Innovation covariance: S = H*P_pred*H^T + R.
    // ---------------------------------------------------------

    const auto HP =
        matrix_multiply<M, N, N>(graph, H, P_pred);

    const auto HPHt =
        matrix_multiply<M, N, M>(graph, HP, Ht);

    std::array<Scalar, M * M> R{};

    for (std::size_t i = 0; i < M * M; ++i) {
        R[i] = graph.constant(parameters.R[i]);
    }

    const auto S = matrix_add<M, M>(graph, HPHt, R);

    // ---------------------------------------------------------
    // 5. Conventional inverse of S, expressed as scalar tasks.
    // ---------------------------------------------------------

    Scalar determinant = graph.constant(0.0);
    const auto S_inverse = inverse3(graph, S, determinant);

    // ---------------------------------------------------------
    // 6. Kalman gain: K = P_pred*H^T*S_inverse.
    // ---------------------------------------------------------

    const auto PHt =
        matrix_multiply<N, N, M>(graph, P_pred, Ht);

    const auto K =
        matrix_multiply<N, M, M>(graph, PHt, S_inverse);

    // ---------------------------------------------------------
    // 7. State correction: x_new = x_pred + K*innovation.
    // ---------------------------------------------------------

    std::array<Scalar, N> x_new{};

    for (std::size_t r = 0; r < N; ++r) {
        Scalar correction = graph.constant(0.0);

        for (std::size_t c = 0; c < M; ++c) {
            correction = graph.add(
                correction,
                graph.mul(K[r * M + c], innovation[c]));
        }

        x_new[r] = graph.add(x_pred[r], correction);
    }

    // ---------------------------------------------------------
    // 8. Joseph covariance correction.
    // P_new = (I-KH)P_pred(I-KH)^T + K R K^T.
    // ---------------------------------------------------------

    std::array<Scalar, N * N> identity{};

    for (std::size_t r = 0; r < N; ++r) {
        for (std::size_t c = 0; c < N; ++c) {
            identity[r * N + c] =
                graph.constant(r == c ? 1.0 : 0.0);
        }
    }

    const auto KH =
        matrix_multiply<N, M, N>(graph, K, H);

    const auto I_minus_KH =
        matrix_subtract<N, N>(graph, identity, KH);

    const auto AP =
        matrix_multiply<N, N, N>(graph, I_minus_KH, P_pred);

    const auto A_transpose =
        transpose<N, N>(I_minus_KH);

    const auto first_term =
        matrix_multiply<N, N, N>(graph, AP, A_transpose);

    const auto KR =
        matrix_multiply<N, M, M>(graph, K, R);

    const auto Kt =
        transpose<N, M>(K);

    const auto second_term =
        matrix_multiply<N, M, N>(graph, KR, Kt);

    const auto P_new =
        matrix_add<N, N>(graph, first_term, second_term);

    // Execute all independent scalar operations subject to their
    // explicit dependencies.
    graph.execute(worker_count);

    if (!std::isfinite(ScalarGraph::get(determinant)) ||
        ScalarGraph::get(determinant) == 0.0) {
        return false;
    }

    StateVector committed_x{};
    Covariance committed_P{};

    for (std::size_t i = 0; i < N; ++i) {
        committed_x[i] = ScalarGraph::get(x_new[i]);
    }

    for (std::size_t i = 0; i < N * N; ++i) {
        committed_P[i] = ScalarGraph::get(P_new[i]);
    }

    if (!finite_values(committed_x) ||
        !finite_values(committed_P)) {
        return false;
    }

    track.x = committed_x;
    track.P = committed_P;

    return true;
}

} // namespace lkf
} // namespace kf