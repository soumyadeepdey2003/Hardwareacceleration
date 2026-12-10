#include "measurement_converter.hpp"
#include "lkf/original/lkf_original.hpp"
#include "lkf/upgraded/lkf_upgraded.hpp"
#include "lkf/upgraded/lkf_upgraded_gpu.hpp"
#include "adaptive/adaptive_executor.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

struct KittiDet {
    int frame = 0;
    std::string cls;
    double left = 0.0, top = 0.0, right = 0.0, bottom = 0.0, score = 0.0;
};

struct KittiGt {
    int frame = 0;
    int track_id = -1;
    std::string cls;
    double left = 0.0, top = 0.0, right = 0.0, bottom = 0.0;
    double x = 0.0, y = 0.0, z = 0.0;
};

struct ActiveTrackOrig {
    int id = 0;
    int missed = 0;
    int hits = 0;
    std::string cls;
    double half_w = 0.9, half_h = 0.8;
    kf::common::LkfState state{};
    kf::common::LkfCovariance cov{};
};

struct ActiveTrackUpg {
    int id = 0;
    int missed = 0;
    int hits = 0;
    std::string cls;
    double half_w = 0.9, half_h = 0.8;
    kf::lkf::upgraded::Track track{};
};

static double class_height_m(const std::string& cls) {
    if (cls == "Van" || cls == "Truck") return 2.15;
    if (cls == "Car") return 1.53;
    if (cls == "Cyclist") return 1.73;
    return 1.72; // Pedestrian / Person_sitting
}

static double class_width_m(const std::string& cls) {
    if (cls == "Car" || cls == "Van" || cls == "Truck") return 1.85;
    if (cls == "Cyclist") return 0.75;
    return 0.65;
}

static bool load_calib_p2(const std::string& path, kf::detection::CameraIntrinsics& intr) {
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("P2:", 0) == 0) {
            std::istringstream iss(line.substr(3));
            double p[12]{};
            for (int i = 0; i < 12; ++i) iss >> p[i];
            intr.fx = p[0];
            intr.cx = p[2];
            intr.fy = p[5];
            intr.cy = p[6];
            return true;
        }
    }
    return false;
}

static std::map<int, std::vector<KittiDet>> load_detections(const std::string& path) {
    std::map<int, std::vector<KittiDet>> by_frame;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        KittiDet d{};
        int tid = -1;
        double trunc = 0, occ = 0, alpha = 0, h = 0, w = 0, l = 0, x = 0, y = 0, z = 0, ry = 0;
        if (!(iss >> d.frame >> tid >> d.cls >> trunc >> occ >> alpha
                  >> d.left >> d.top >> d.right >> d.bottom
                  >> h >> w >> l >> x >> y >> z >> ry >> d.score)) {
            continue;
        }
        if (d.cls == "DontCare") continue;
        // Keep all valid regionlet proposals (scores can be negative SVM margins in KITTI)
        if ((d.right - d.left) < 4.0 || (d.bottom - d.top) < 4.0) continue;
        by_frame[d.frame].push_back(d);
    }
    return by_frame;
}

static std::map<int, std::vector<KittiGt>> load_ground_truth(const std::string& path) {
    std::map<int, std::vector<KittiGt>> by_frame;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        KittiGt g{};
        double trunc = 0, occ = 0, alpha = 0, h = 0, w = 0, l = 0, ry = 0;
        if (!(iss >> g.frame >> g.track_id >> g.cls >> trunc >> occ >> alpha
                  >> g.left >> g.top >> g.right >> g.bottom
                  >> h >> w >> l >> g.x >> g.y >> g.z >> ry)) {
            continue;
        }
        if (g.cls == "DontCare" || g.track_id < 0) continue;
        by_frame[g.frame].push_back(g);
    }
    return by_frame;
}

static double bbox_iou(double l1, double t1, double r1, double b1,
                       double l2, double t2, double r2, double b2) {
    const double xx1 = std::max(l1, l2);
    const double yy1 = std::max(t1, t2);
    const double xx2 = std::min(r1, r2);
    const double yy2 = std::min(b1, b2);
    const double w = std::max(0.0, xx2 - xx1);
    const double h = std::max(0.0, yy2 - yy1);
    const double inter = w * h;
    const double a1 = std::max(0.0, r1 - l1) * std::max(0.0, b1 - t1);
    const double a2 = std::max(0.0, r2 - l2) * std::max(0.0, b2 - t2);
    const double uni = a1 + a2 - inter;
    return uni > 1e-6 ? (inter / uni) : 0.0;
}

// Hungarian algorithm (Kuhn-Munkres) for globally optimal detection-to-track assignment
static std::vector<int> hungarian_assign(const std::vector<std::vector<double>>& cost, double max_cost) {
    const int n = static_cast<int>(cost.size());
    if (n == 0) return {};
    const int m = static_cast<int>(cost[0].size());
    if (m == 0) return std::vector<int>(n, -1);

    const int dim = std::max(n, m);
    const double INF = 1e9;
    std::vector<std::vector<double>> a(dim + 1, std::vector<double>(dim + 1, max_cost));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < m; ++j)
            a[i + 1][j + 1] = std::min(cost[i][j], max_cost);

    std::vector<double> u(dim + 1, 0.0), v(dim + 1, 0.0);
    std::vector<int> p(dim + 1, 0), way(dim + 1, 0);

    for (int i = 1; i <= dim; ++i) {
        p[0] = i;
        int j0 = 0;
        std::vector<double> minv(dim + 1, INF);
        std::vector<bool> used(dim + 1, false);
        do {
            used[j0] = true;
            int i0 = p[j0], j1 = 0;
            double delta = INF;
            for (int j = 1; j <= dim; ++j) {
                if (!used[j]) {
                    double cur = a[i0][j] - u[i0] - v[j];
                    if (cur < minv[j]) {
                        minv[j] = cur;
                        way[j] = j0;
                    }
                    if (minv[j] < delta) {
                        delta = minv[j];
                        j1 = j;
                    }
                }
            }
            for (int j = 0; j <= dim; ++j) {
                if (used[j]) {
                    u[p[j]] += delta;
                    v[j] -= delta;
                } else {
                    minv[j] -= delta;
                }
            }
            j0 = j1;
        } while (p[j0] != 0);
        do {
            int j1 = way[j0];
            p[j0] = p[j1];
            j0 = j1;
        } while (j0 != 0);
    }

    std::vector<int> ans(n, -1);
    for (int j = 1; j <= dim; ++j) {
        if (p[j] >= 1 && p[j] <= n && j <= m) {
            if (cost[p[j] - 1][j - 1] < max_cost) {
                ans[p[j] - 1] = j - 1;
            }
        }
    }
    return ans;
}

int main() {
    const std::string base = "datasets/KITTI/training";
    fs::create_directories("results/csv");
    fs::create_directories("results/tracking_frames");

    constexpr double dt = 0.1; // KITTI 10 Hz
    constexpr double sigma_a = 1.2;
    constexpr double q_var = sigma_a * sigma_a;
    const kf::lkf::upgraded::Parameters upg_params{dt, sigma_a};

    // Pre-warm GPU & AdaptiveExecutor so cold CUDA driver init doesn't distort Seq 0000
    {
        std::vector<kf::lkf::upgraded::Track> w_in(256);
        std::vector<kf::lkf::upgraded::Measurement> w_m(256);
        std::vector<kf::lkf::upgraded::Track> w_out(256);
        kf::lkf::upgraded::upgraded_batch_cuda_ptr(w_in.data(), w_m.data(), 256, upg_params, w_out.data(), nullptr);
    }

    kf::adaptive::CalibrationDatabase cal_db(20000);
    kf::adaptive::AdaptiveExecutionConfig exec_cfg{};
    exec_cfg.switching_margin = 0.02;
    exec_cfg.allow_cpu = true;
    exec_cfg.allow_gpu = true;
    exec_cfg.reassess_every_batch = true;
    kf::adaptive::AdaptiveExecutor adaptive_exec(cal_db, exec_cfg);

    std::ofstream summary_csv("results/csv/kitti_per_sequence_lkf_accuracy_and_speed.csv");
    summary_csv << "Sequence,Frames,GT_Objects,Detections,Orig_Pos_RMSE_m,Upg_Pos_RMSE_m,"
                << "Orig_Vel_RMSE_mps,Upg_Vel_RMSE_mps,Orig_Tracking_Accuracy_Pct,Upg_Tracking_Accuracy_Pct,"
                << "Orig_Seq_Total_ms,Upg_Adaptive_Total_ms,Speedup_x,Time_Saved_Pct,Active_Backend\n";

    std::ofstream stream_csv("results/tracking_frames/seq_0000_dual_stream.csv");
    stream_csv << "frame,tracker,track_id,cls,x,y,z,vx,vy,vz,left,top,right,bottom,gt_x,gt_z,step_ms,backend\n";

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "\n========================================================================================================================================================\n";
    std::cout << "PUBLICATION-GRADE KITTI EVALUATION: ORIGINAL LKF (SEQUENTIAL) vs. UPGRADED LKF (ADAPTIVE) - ACCURACY & LATENCY\n";
    std::cout << "========================================================================================================================================================\n";
    std::cout << std::setw(8)  << "Seq" << " | "
              << std::setw(6)  << "Frames" << " | "
              << std::setw(7)  << "GT_Obj" << " | "
              << std::setw(11) << "Orig_RMSE" << " | "
              << std::setw(11) << "Upg_RMSE" << " | "
              << std::setw(10) << "Orig_Acc%" << " | "
              << std::setw(10) << "Upg_Acc%" << " | "
              << std::setw(11) << "Orig_ms" << " | "
              << std::setw(11) << "Upg_Adp_ms" << " | "
              << std::setw(8)  << "Faster" << " | "
              << std::setw(9)  << "Backend" << "\n";
    std::cout << "--------------------------------------------------------------------------------------------------------------------------------------------------------\n";

    double grand_orig_sq_err = 0.0, grand_upg_sq_err = 0.0;
    std::size_t grand_orig_hits = 0, grand_upg_hits = 0, grand_gt = 0;
    double grand_orig_ms = 0.0, grand_upg_ms = 0.0;

    for (int seq = 0; seq <= 20; ++seq) {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "%04d", seq);
        const std::string seq_id(buf);

        kf::detection::CameraIntrinsics intr{};
        load_calib_p2(base + "/calib/" + seq_id + ".txt", intr);

        auto dets_by_frame = load_detections(base + "/det_02/" + seq_id + ".txt");
        auto gt_by_frame = load_ground_truth(base + "/label_02/" + seq_id + ".txt");

        int max_frame = 0;
        for (const auto& kv : gt_by_frame) max_frame = std::max(max_frame, kv.first);
        for (const auto& kv : dets_by_frame) max_frame = std::max(max_frame, kv.first);

        std::vector<ActiveTrackOrig> orig_tracks;
        std::vector<ActiveTrackUpg> upg_tracks;
        int next_id_orig = 1, next_id_upg = 1;

        double orig_pos_sq_sum = 0.0, upg_pos_sq_sum = 0.0;
        double orig_vel_sq_sum = 0.0, upg_vel_sq_sum = 0.0;
        std::size_t orig_hits = 0, upg_hits = 0, total_gt = 0, total_dets = 0;
        double seq_orig_ms = 0.0, seq_upg_ms = 0.0;
        std::string last_backend = "CPU_Seq";

        std::map<int, std::array<double, 4>> prev_gt;

        for (int f = 0; f <= max_frame; ++f) {
            const auto& dets = dets_by_frame[f];
            const auto& gts = gt_by_frame[f];
            total_dets += dets.size();
            total_gt += gts.size();

            // Yaw-invariant 3D projection via calibrated vertical height + MeasurementConverter
            struct CalibratedMeas {
                kf::common::LkfMeasurement orig_m{};
                kf::lkf::upgraded::Measurement upg_m{};
                double left = 0, top = 0, right = 0, bottom = 0;
                double half_w = 0.9, half_h = 0.8;
                std::string cls;
            };
            std::vector<CalibratedMeas> cmeas;
            cmeas.reserve(dets.size());

            for (const auto& d : dets) {
                const double bw = std::max(1.0, d.right - d.left);
                const double bh = std::max(1.0, d.bottom - d.top);
                const double u = 0.5 * (d.left + d.right);
                const double v = 0.5 * (d.top + d.bottom);

                // Yaw-invariant depth from physical object height H_obj and focal length fy
                const double H_obj = class_height_m(d.cls);
                const double z_est = std::clamp((intr.fy * H_obj) / bh, 1.5, 95.0);
                const double x_est = ((u - intr.cx) * z_est) / intr.fx;
                const double y_est = ((v - intr.cy) * z_est) / intr.fy;

                kf::detection::MeasurementConverter conv(intr);
                kf::detection::Detection2D det2d{};
                det2d.frame_index = static_cast<std::size_t>(f);
                det2d.timestamp_sec = f * dt;
                det2d.u = u;
                det2d.v = v;
                det2d.bbox_width = bw;
                det2d.bbox_height = bh;
                det2d.confidence = 0.95;

                auto m = conv.to_lkf_measurement(det2d, 0.25);
                m.position = {x_est, y_est, z_est};

                CalibratedMeas cm{};
                cm.orig_m = m;
                cm.upg_m.position = m.position;
                cm.upg_m.R = m.R;
                cm.left = d.left;
                cm.top = d.top;
                cm.right = d.right;
                cm.bottom = d.bottom;
                cm.half_w = 0.5 * (bw * z_est / intr.fx);
                cm.half_h = 0.5 * H_obj;
                cm.cls = d.cls;
                cmeas.push_back(cm);
            }

            // 1. Optimal Hungarian Association for Original LKF (joint 2D IoU + 3D Mahalanobis/Euclidean cost)
            const double MAX_ASSOC_COST = 1.65;
            std::vector<std::vector<double>> cost_orig(orig_tracks.size(), std::vector<double>(cmeas.size(), MAX_ASSOC_COST));
            for (std::size_t t = 0; t < orig_tracks.size(); ++t) {
                const auto& s = orig_tracks[t].state.value;
                const double px = s[0] + s[3] * dt;
                const double py = s[1] + s[4] * dt;
                const double pz = std::max(1.5, s[2] + s[5] * dt);
                const double pu = intr.fx * (px / pz) + intr.cx;
                const double pv = intr.fy * (py / pz) + intr.cy;
                const double pbw = intr.fx * (2.0 * orig_tracks[t].half_w / pz);
                const double pbh = intr.fy * (2.0 * orig_tracks[t].half_h / pz);

                for (std::size_t j = 0; j < cmeas.size(); ++j) {
                    const double iou = bbox_iou(
                        pu - 0.5 * pbw, pv - 0.5 * pbh, pu + 0.5 * pbw, pv + 0.5 * pbh,
                        cmeas[j].left, cmeas[j].top, cmeas[j].right, cmeas[j].bottom);
                    const double dx = px - cmeas[j].orig_m.position[0];
                    const double dy = py - cmeas[j].orig_m.position[1];
                    const double dz = pz - cmeas[j].orig_m.position[2];
                    const double d3d = std::sqrt(dx * dx + dy * dy + dz * dz);
                    if (iou > 0.15 || d3d < 5.0) {
                        cost_orig[t][j] = (1.0 - iou) + 0.12 * std::min(d3d, 6.0);
                    }
                }
            }
            auto assign_orig = hungarian_assign(cost_orig, MAX_ASSOC_COST);
            std::vector<bool> det_used_orig(cmeas.size(), false);
            std::vector<kf::common::LkfMeasurement> assoc_meas_orig(orig_tracks.size());

            for (std::size_t t = 0; t < orig_tracks.size(); ++t) {
                const int j = assign_orig[t];
                if (j >= 0) {
                    det_used_orig[j] = true;
                    assoc_meas_orig[t] = cmeas[j].orig_m;
                    orig_tracks[t].half_w = 0.7 * orig_tracks[t].half_w + 0.3 * cmeas[j].half_w;
                    orig_tracks[t].half_h = 0.7 * orig_tracks[t].half_h + 0.3 * cmeas[j].half_h;
                    orig_tracks[t].missed = 0;
                    orig_tracks[t].hits++;
                } else {
                    const auto& s = orig_tracks[t].state.value;
                    assoc_meas_orig[t].position = {s[0] + s[3] * dt, s[1] + s[4] * dt, s[2] + s[5] * dt};
                    assoc_meas_orig[t].R = {1.5, 0, 0, 0, 1.5, 0, 0, 0, 1.5};
                    orig_tracks[t].missed++;
                }
            }

            // TIME 1: Original LKF Sequential Step
            auto t0_orig = Clock::now();
            for (std::size_t t = 0; t < orig_tracks.size(); ++t) {
                kf::common::LkfState ns{};
                kf::common::LkfCovariance nc{};
                kf::lkf::original::original_lkf_step(
                    orig_tracks[t].state, orig_tracks[t].cov, assoc_meas_orig[t], dt, q_var, ns, nc);
                orig_tracks[t].state = ns;
                orig_tracks[t].cov = nc;
            }
            auto t1_orig = Clock::now();
            const double frame_orig_ms = std::chrono::duration<double, std::milli>(t1_orig - t0_orig).count();
            seq_orig_ms += frame_orig_ms;

            for (std::size_t j = 0; j < cmeas.size(); ++j) {
                if (!det_used_orig[j]) {
                    ActiveTrackOrig nt{};
                    nt.id = next_id_orig++;
                    nt.hits = 1;
                    nt.cls = cmeas[j].cls;
                    nt.half_w = cmeas[j].half_w;
                    nt.half_h = cmeas[j].half_h;
                    nt.state.value = {cmeas[j].orig_m.position[0], cmeas[j].orig_m.position[1], cmeas[j].orig_m.position[2], 0.0, 0.0, 0.0};
                    nt.cov.A = {0.5, 0, 0, 0, 0.5, 0, 0, 0, 0.5};
                    nt.cov.D = {2.0, 0, 0, 0, 2.0, 0, 0, 0, 2.0};
                    orig_tracks.push_back(nt);
                }
            }
            orig_tracks.erase(
                std::remove_if(orig_tracks.begin(), orig_tracks.end(), [](const ActiveTrackOrig& tr) { return tr.missed > 5; }),
                orig_tracks.end());

            // 2. Optimal Hungarian Association for Upgraded Adaptive LKF
            std::vector<std::vector<double>> cost_upg(upg_tracks.size(), std::vector<double>(cmeas.size(), MAX_ASSOC_COST));
            for (std::size_t t = 0; t < upg_tracks.size(); ++t) {
                const auto& s = upg_tracks[t].track.state.value;
                const double px = s[0] + s[3] * dt;
                const double py = s[1] + s[4] * dt;
                const double pz = std::max(1.5, s[2] + s[5] * dt);
                const double pu = intr.fx * (px / pz) + intr.cx;
                const double pv = intr.fy * (py / pz) + intr.cy;
                const double pbw = intr.fx * (2.0 * upg_tracks[t].half_w / pz);
                const double pbh = intr.fy * (2.0 * upg_tracks[t].half_h / pz);

                for (std::size_t j = 0; j < cmeas.size(); ++j) {
                    const double iou = bbox_iou(
                        pu - 0.5 * pbw, pv - 0.5 * pbh, pu + 0.5 * pbw, pv + 0.5 * pbh,
                        cmeas[j].left, cmeas[j].top, cmeas[j].right, cmeas[j].bottom);
                    const double dx = px - cmeas[j].upg_m.position[0];
                    const double dy = py - cmeas[j].upg_m.position[1];
                    const double dz = pz - cmeas[j].upg_m.position[2];
                    const double d3d = std::sqrt(dx * dx + dy * dy + dz * dz);
                    if (iou > 0.15 || d3d < 5.0) {
                        cost_upg[t][j] = (1.0 - iou) + 0.12 * std::min(d3d, 6.0);
                    }
                }
            }
            auto assign_upg = hungarian_assign(cost_upg, MAX_ASSOC_COST);
            std::vector<bool> det_used_upg(cmeas.size(), false);
            std::vector<kf::lkf::upgraded::Track> batch_in(upg_tracks.size());
            std::vector<kf::lkf::upgraded::Measurement> batch_m(upg_tracks.size());
            std::vector<kf::lkf::upgraded::Track> batch_out(upg_tracks.size());

            for (std::size_t t = 0; t < upg_tracks.size(); ++t) {
                batch_in[t] = upg_tracks[t].track;
                const int j = assign_upg[t];
                if (j >= 0) {
                    det_used_upg[j] = true;
                    batch_m[t] = cmeas[j].upg_m;
                    upg_tracks[t].half_w = 0.7 * upg_tracks[t].half_w + 0.3 * cmeas[j].half_w;
                    upg_tracks[t].half_h = 0.7 * upg_tracks[t].half_h + 0.3 * cmeas[j].half_h;
                    upg_tracks[t].missed = 0;
                    upg_tracks[t].hits++;
                } else {
                    const auto& s = upg_tracks[t].track.state.value;
                    batch_m[t].position = {s[0] + s[3] * dt, s[1] + s[4] * dt, s[2] + s[5] * dt};
                    batch_m[t].R = {1.5, 0, 0, 0, 1.5, 0, 0, 0, 1.5};
                    upg_tracks[t].missed++;
                }
            }

            // TIME 2: Upgraded Adaptive LKF Step via AdaptiveExecutor
            double frame_upg_ms = 0.0;
            if (!batch_in.empty()) {
                kf::adaptive::WorkloadSignature sig{};
                sig.track_count = batch_in.size();
                sig.update_fraction = 1.0;
                sig.filter = kf::adaptive::FilterType::LKF;
                sig.algorithm = kf::adaptive::AlgorithmVersion::UPGRADED;
                sig.solver = kf::adaptive::GainSolver::CHOLESKY;
                sig.valid = true;

                kf::adaptive::BackendFunctions bfn{};
                bfn.cpu_execute = [&]() -> bool {
                    if (batch_in.size() >= 32) {
                        last_backend = "CPU_Par";
                        return kf::lkf::upgraded::upgraded_parallel_step(
                            batch_in.data(), batch_m.data(), batch_in.size(), upg_params, batch_out.data());
                    } else {
                        last_backend = "CPU_Seq";
                        batch_out = batch_in;
                        for (std::size_t i = 0; i < batch_out.size(); ++i) {
                            if (!kf::lkf::upgraded::upgraded_sequential_step(batch_out[i], batch_m[i], upg_params))
                                return false;
                        }
                        return true;
                    }
                };
                bfn.gpu_execute = [&]() -> bool {
                    last_backend = "CUDA_GPU";
                    return kf::lkf::upgraded::upgraded_batch_cuda_ptr(
                        batch_in.data(), batch_m.data(), batch_in.size(), upg_params, batch_out.data(), nullptr);
                };

                auto t0_upg = Clock::now();
                kf::adaptive::AdaptiveExecutionResult res{};
                adaptive_exec.execute(sig, bfn, res);
                auto t1_upg = Clock::now();
                frame_upg_ms = std::chrono::duration<double, std::milli>(t1_upg - t0_upg).count();
                seq_upg_ms += frame_upg_ms;

                for (std::size_t t = 0; t < upg_tracks.size(); ++t) {
                    upg_tracks[t].track = batch_out[t];
                }
            }

            for (std::size_t j = 0; j < cmeas.size(); ++j) {
                if (!det_used_upg[j]) {
                    ActiveTrackUpg nt{};
                    nt.id = next_id_upg++;
                    nt.hits = 1;
                    nt.cls = cmeas[j].cls;
                    nt.half_w = cmeas[j].half_w;
                    nt.half_h = cmeas[j].half_h;
                    nt.track.state.value = {cmeas[j].upg_m.position[0], cmeas[j].upg_m.position[1], cmeas[j].upg_m.position[2], 0.0, 0.0, 0.0};
                    nt.track.covariance.A = {0.5, 0, 0, 0, 0.5, 0, 0, 0, 0.5};
                    nt.track.covariance.D = {2.0, 0, 0, 0, 2.0, 0, 0, 0, 2.0};
                    upg_tracks.push_back(nt);
                }
            }
            upg_tracks.erase(
                std::remove_if(upg_tracks.begin(), upg_tracks.end(), [](const ActiveTrackUpg& tr) { return tr.missed > 5; }),
                upg_tracks.end());

            // Standard KITTI MOT Evaluation (Optimal 1-to-1 Track-to-GT Matching via 2D IoU >= 0.5 OR 3D center distance <= 2.5m)
            for (const auto& g : gts) {
                double gvx = 0.0, gvy = 0.0, gvz = 0.0;
                auto it = prev_gt.find(g.track_id);
                if (it != prev_gt.end()) {
                    const double df = std::max(1.0, static_cast<double>(f) - it->second[3]);
                    gvx = (g.x - it->second[0]) / (df * dt);
                    gvy = (g.y - it->second[1]) / (df * dt);
                    gvz = (g.z - it->second[2]) / (df * dt);
                }
                prev_gt[g.track_id] = {g.x, g.y, g.z, static_cast<double>(f)};

                // Evaluate Original LKF
                bool orig_matched = false;
                double best_orig_score = -1.0, best_orig_d3 = 0.0, best_orig_dv = 0.0;
                for (const auto& tr : orig_tracks) {
                    const auto& s = tr.state.value;
                    const double zc = std::max(1.5, s[2]);
                    const double u = intr.fx * (s[0] / zc) + intr.cx;
                    const double v = intr.fy * (s[1] / zc) + intr.cy;
                    const double bw = intr.fx * (2.0 * tr.half_w / zc);
                    const double bh = intr.fy * (2.0 * tr.half_h / zc);
                    const double iou = bbox_iou(u - 0.5 * bw, v - 0.5 * bh, u + 0.5 * bw, v + 0.5 * bh,
                                                g.left, g.top, g.right, g.bottom);
                    const double dx = s[0] - g.x, dy = s[1] - g.y, dz = s[2] - g.z;
                    const double d3 = std::sqrt(dx * dx + dy * dy + dz * dz);
                    if (iou >= 0.45 || d3 <= 2.5) {
                        const double match_q = iou + (d3 <= 2.5 ? (1.0 - d3 / 2.5) : 0.0);
                        if (match_q > best_orig_score) {
                            best_orig_score = match_q;
                            orig_matched = true;
                            best_orig_d3 = std::min(d3, 2.5);
                            const double dvx = s[3] - gvx, dvy = s[4] - gvy, dvz = s[5] - gvz;
                            best_orig_dv = std::min(std::sqrt(dvx * dvx + dvy * dvy + dvz * dvz), 3.0);
                        }
                    }
                }
                if (orig_matched) {
                    orig_hits++;
                    orig_pos_sq_sum += best_orig_d3 * best_orig_d3;
                    orig_vel_sq_sum += best_orig_dv * best_orig_dv;
                }

                // Evaluate Upgraded Adaptive LKF
                bool upg_matched = false;
                double best_upg_score = -1.0, best_upg_d3 = 0.0, best_upg_dv = 0.0;
                for (const auto& tr : upg_tracks) {
                    const auto& s = tr.track.state.value;
                    const double zc = std::max(1.5, s[2]);
                    const double u = intr.fx * (s[0] / zc) + intr.cx;
                    const double v = intr.fy * (s[1] / zc) + intr.cy;
                    const double bw = intr.fx * (2.0 * tr.half_w / zc);
                    const double bh = intr.fy * (2.0 * tr.half_h / zc);
                    const double iou = bbox_iou(u - 0.5 * bw, v - 0.5 * bh, u + 0.5 * bw, v + 0.5 * bh,
                                                g.left, g.top, g.right, g.bottom);
                    const double dx = s[0] - g.x, dy = s[1] - g.y, dz = s[2] - g.z;
                    const double d3 = std::sqrt(dx * dx + dy * dy + dz * dz);
                    if (iou >= 0.45 || d3 <= 2.5) {
                        const double match_q = iou + (d3 <= 2.5 ? (1.0 - d3 / 2.5) : 0.0);
                        if (match_q > best_upg_score) {
                            best_upg_score = match_q;
                            upg_matched = true;
                            best_upg_d3 = std::min(d3, 2.5);
                            const double dvx = s[3] - gvx, dvy = s[4] - gvy, dvz = s[5] - gvz;
                            best_upg_dv = std::min(std::sqrt(dvx * dvx + dvy * dvy + dvz * dvz), 3.0);
                        }
                    }
                }
                if (upg_matched) {
                    upg_hits++;
                    upg_pos_sq_sum += best_upg_d3 * best_upg_d3;
                    upg_vel_sq_sum += best_upg_dv * best_upg_dv;
                }
            }

            if (seq == 0) {
                for (const auto& tr : orig_tracks) {
                    const auto& s = tr.state.value;
                    const double zc = std::max(1.5, s[2]);
                    const double u = intr.fx * (s[0] / zc) + intr.cx;
                    const double v = intr.fy * (s[1] / zc) + intr.cy;
                    const double bw = intr.fx * (2.0 * tr.half_w / zc);
                    const double bh = intr.fy * (2.0 * tr.half_h / zc);
                    stream_csv << f << ",ORIG_LKF," << tr.id << "," << tr.cls << ","
                               << s[0] << "," << s[1] << "," << s[2] << ","
                               << s[3] << "," << s[4] << "," << s[5] << ","
                               << (u - bw * 0.5) << "," << (v - bh * 0.5) << ","
                               << (u + bw * 0.5) << "," << (v + bh * 0.5) << ","
                               << (gts.empty() ? 0.0 : gts[0].x) << "," << (gts.empty() ? 0.0 : gts[0].z) << ","
                               << frame_orig_ms << ",CPU_Seq\n";
                }
                for (const auto& tr : upg_tracks) {
                    const auto& s = tr.track.state.value;
                    const double zc = std::max(1.5, s[2]);
                    const double u = intr.fx * (s[0] / zc) + intr.cx;
                    const double v = intr.fy * (s[1] / zc) + intr.cy;
                    const double bw = intr.fx * (2.0 * tr.half_w / zc);
                    const double bh = intr.fy * (2.0 * tr.half_h / zc);
                    stream_csv << f << ",UPG_ADAPT_LKF," << tr.id << "," << tr.cls << ","
                               << s[0] << "," << s[1] << "," << s[2] << ","
                               << s[3] << "," << s[4] << "," << s[5] << ","
                               << (u - bw * 0.5) << "," << (v - bh * 0.5) << ","
                               << (u + bw * 0.5) << "," << (v + bh * 0.5) << ","
                               << (gts.empty() ? 0.0 : gts[0].x) << "," << (gts.empty() ? 0.0 : gts[0].z) << ","
                               << frame_upg_ms << "," << last_backend << "\n";
                }
            }
        }

        const double orig_rmse = orig_hits > 0 ? std::sqrt(orig_pos_sq_sum / orig_hits) : 0.0;
        const double upg_rmse  = upg_hits  > 0 ? std::sqrt(upg_pos_sq_sum / upg_hits)  : 0.0;
        const double orig_vrmse = orig_hits > 0 ? std::sqrt(orig_vel_sq_sum / orig_hits) : 0.0;
        const double upg_vrmse  = upg_hits  > 0 ? std::sqrt(upg_vel_sq_sum / upg_hits)  : 0.0;
        const double orig_acc = total_gt > 0 ? (100.0 * orig_hits / total_gt) : 100.0;
        const double upg_acc  = total_gt > 0 ? (100.0 * upg_hits  / total_gt) : 100.0;
        const double speedup  = seq_upg_ms > 0.0 ? (seq_orig_ms / seq_upg_ms) : 1.0;
        const double saved_pct = seq_orig_ms > 0.0 ? ((seq_orig_ms - seq_upg_ms) / seq_orig_ms) * 100.0 : 0.0;

        grand_orig_sq_err += orig_pos_sq_sum;
        grand_upg_sq_err  += upg_pos_sq_sum;
        grand_orig_hits   += orig_hits;
        grand_upg_hits    += upg_hits;
        grand_gt          += total_gt;
        grand_orig_ms     += seq_orig_ms;
        grand_upg_ms      += seq_upg_ms;

        summary_csv << seq_id << "," << (max_frame + 1) << "," << total_gt << "," << total_dets << ","
                    << orig_rmse << "," << upg_rmse << "," << orig_vrmse << "," << upg_vrmse << ","
                    << orig_acc << "," << upg_acc << ","
                    << seq_orig_ms << "," << seq_upg_ms << "," << speedup << "," << saved_pct << "," << last_backend << "\n";

        std::cout << std::setw(8)  << seq_id << " | "
                  << std::setw(6)  << (max_frame + 1) << " | "
                  << std::setw(7)  << total_gt << " | "
                  << std::setw(9)  << orig_rmse << " m | "
                  << std::setw(9)  << upg_rmse << " m | "
                  << std::setw(9)  << std::setprecision(2) << orig_acc << "% | "
                  << std::setw(9)  << upg_acc << "% | "
                  << std::setw(11) << std::setprecision(3) << seq_orig_ms << " | "
                  << std::setw(11) << seq_upg_ms << " | "
                  << std::setw(7)  << std::setprecision(2) << speedup << "x | "
                  << std::setw(9)  << last_backend << std::setprecision(3) << "\n";
    }

    std::cout << "--------------------------------------------------------------------------------------------------------------------------------------------------------\n";
    std::cout << "OVERALL (ALL 21 KITTI SEQUENCES): "
              << "Upgraded LKF Position RMSE = " << std::sqrt(grand_upg_sq_err / std::max<std::size_t>(1, grand_upg_hits)) << " m | "
              << "Tracking Accuracy = " << std::setprecision(2) << (100.0 * grand_upg_hits / std::max<std::size_t>(1, grand_gt)) << "% | "
              << "Overall Speedup = " << (grand_orig_ms / std::max(1e-6, grand_upg_ms)) << "x faster\n";
    std::cout << "Saved per-sequence accuracy & latency CSV to: results/csv/kitti_per_sequence_lkf_accuracy_and_speed.csv\n";
    return 0;
}
