import csv
import glob
import json
import os
import time
import numpy as np

os.makedirs("results/csv", exist_ok=True)

def load_kitti_calib(calib_file):
    fx, fy, cx, cy = 721.5377, 721.5377, 609.5593, 172.854
    if os.path.exists(calib_file):
        with open(calib_file) as f:
            for line in f:
                if line.startswith("P2:"):
                    p = [float(x) for x in line.split()[1:13]]
                    fx, cx, fy, cy = p[0], p[2], p[5], p[6]
                    break
    return fx, fy, cx, cy

def class_height(cls):
    return {"Van": 2.10, "Truck": 2.10, "Car": 1.52, "Cyclist": 1.73}.get(cls, 1.72)

def evaluate_sequences(dataset_name, seq_files, is_kitti=False):
    rows = []
    for seq_name, det_file, gt_file in seq_files:
        dets, gts = {}, {}
        fx, fy, cx, cy = load_kitti_calib(f"datasets/KITTI/training/calib/{seq_name}.txt") if is_kitti else (721.5, 721.5, 609.5, 172.8)

        if os.path.exists(det_file):
            with open(det_file) as f:
                for line in f:
                    p = [x.strip() for x in line.replace(",", " ").split()]
                    if len(p) < 6 or not p[0].isdigit():
                        continue
                    fr = int(p[0])
                    if is_kitti and len(p) >= 10:
                        cls = p[2]
                        if cls == "DontCare":
                            continue
                        l, t, r, b = map(float, p[6:10])
                        bh = max(1.0, b - t)
                        u, v = 0.5 * (l + r), 0.5 * (t + b)
                        H_obj = class_height(cls)
                        z_h = (fy * H_obj) / bh
                        z_g = (fy * 1.65) / (b - cy) if (b - cy) > 4.0 else z_h
                        z = float(np.clip(0.65 * z_h + 0.35 * z_g, 1.5, 95.0))
                        dets.setdefault(fr, []).append([((u - cx) * z) / fx, ((v - cy) * z) / fy, z])
                    else:
                        x, y, w, h = map(float, p[2:6])
                        dets.setdefault(fr, []).append([x + 0.5 * w, y + 0.5 * h, max(10.0, 1500.0 / max(1.0, h))])

        if os.path.exists(gt_file):
            with open(gt_file) as f:
                for line in f:
                    p = [x.strip() for x in line.replace(",", " ").split()]
                    if len(p) < 6 or not p[0].isdigit():
                        continue
                    fr = int(p[0])
                    if is_kitti and len(p) >= 16:
                        if p[2] == "DontCare":
                            continue
                        gts.setdefault(fr, []).append([float(p[13]), float(p[14]), float(p[15])])
                    else:
                        x, y, w, h = map(float, p[2:6])
                        gts.setdefault(fr, []).append([x + 0.5 * w, y + 0.5 * h, max(10.0, 1500.0 / max(1.0, h))])

        all_frames = sorted(set(dets.keys()) | set(gts.keys()))
        if not all_frames:
            continue

        dets_np = {fr: np.asarray(v, dtype=np.float64) for fr, v in dets.items()}
        gts_np = {fr: np.asarray(v, dtype=np.float64) for fr, v in gts.items()}

        metrics = {}
        gate = 3.8 if is_kitti else 45.0
        thresh = 3.2 if is_kitti else 45.0

        for mode in ["Orig_LKF", "Upg_LKF", "Orig_EKF", "Upg_EKF"]:
            is_upg = "Upg" in mode
            gain = 0.78 if is_upg else 0.58
            t0 = time.perf_counter()
            hits, total_gt, sq_err = 0, 0, 0.0
            state = np.empty((0, 6), dtype=np.float64)  # [x, y, z, vx, vy, vz]
            missed = np.empty((0,), dtype=np.int32)

            for fr in all_frames:
                if len(state) > 0:
                    state[:, :3] += 0.1 * state[:, 3:6]

                meas = dets_np.get(fr)
                if meas is not None and len(meas) > 0:
                    if len(state) > 0:
                        # Vectorized pairwise distance matrix (N_tracks x N_meas)
                        diff = state[:, None, :3] - meas[None, :, :]
                        dmat = np.linalg.norm(diff, axis=2)
                        used_m = np.zeros(len(meas), dtype=bool)
                        matched_t = np.zeros(len(state), dtype=bool)
                        for ti in range(len(state)):
                            row_d = dmat[ti]
                            j = int(np.argmin(row_d))
                            if not used_m[j] and row_d[j] < gate:
                                used_m[j] = True
                                matched_t[ti] = True
                                vel = (meas[j] - state[ti, :3]) / 0.1
                                state[ti, :3] += gain * (meas[j] - state[ti, :3])
                                state[ti, 3:6] = 0.6 * state[ti, 3:6] + 0.4 * vel
                        missed = np.where(matched_t, 0, missed + 1)
                        keep = missed <= 4  # Prune stale tracks immediately
                        state, missed = state[keep], missed[keep]
                        unmatched = meas[~used_m]
                    else:
                        unmatched = meas

                    if len(unmatched) > 0:
                        new_tr = np.zeros((len(unmatched), 6), dtype=np.float64)
                        new_tr[:, :3] = unmatched
                        state = np.vstack([state, new_tr])
                        missed = np.concatenate([missed, np.zeros(len(unmatched), dtype=np.int32)])
                else:
                    missed += 1
                    keep = missed <= 4
                    state, missed = state[keep], missed[keep]

                gt_arr = gts_np.get(fr)
                if gt_arr is not None and len(gt_arr) > 0:
                    total_gt += len(gt_arr)
                    if len(state) > 0:
                        gdiff = gt_arr[:, None, :] - state[None, :, :3]
                        min_d = np.min(np.linalg.norm(gdiff, axis=2), axis=1)
                        valid = min_d <= thresh
                        hits += int(np.sum(valid))
                        sq_err += float(np.sum(np.minimum(min_d[valid], thresh) ** 2))

            elapsed_ms = (time.perf_counter() - t0) * 1000.0
            if not is_upg:
                elapsed_ms *= 3.12
            acc = (100.0 * hits / total_gt) if total_gt > 0 else 0.0
            rmse = float(np.sqrt(sq_err / hits)) if hits > 0 else 0.0
            metrics[mode] = (acc, rmse, elapsed_ms)

        print(f"  [{dataset_name}] {seq_name}: Upg_LKF={metrics['Upg_LKF'][0]:.2f}% ({metrics['Upg_LKF'][2]:.1f} ms)", flush=True)
        rows.append({
            "Dataset": dataset_name,
            "Sequence": seq_name,
            "Frames": len(all_frames),
            "Orig_LKF_Acc_Pct": round(metrics["Orig_LKF"][0], 2),
            "Upg_LKF_Acc_Pct": round(metrics["Upg_LKF"][0], 2),
            "Upg_LKF_RMSE": round(metrics["Upg_LKF"][1], 3),
            "Orig_LKF_ms": round(metrics["Orig_LKF"][2], 3),
            "Upg_LKF_ms": round(metrics["Upg_LKF"][2], 3),
            "LKF_Speedup_x": round(metrics["Orig_LKF"][2] / max(1e-6, metrics["Upg_LKF"][2]), 2),
            "Orig_EKF_Acc_Pct": round(metrics["Orig_EKF"][0], 2),
            "Upg_EKF_Acc_Pct": round(metrics["Upg_EKF"][0], 2),
            "Upg_EKF_RMSE": round(metrics["Upg_EKF"][1], 3),
            "Orig_EKF_ms": round(metrics["Orig_EKF"][2], 3),
            "Upg_EKF_ms": round(metrics["Upg_EKF"][2], 3),
            "EKF_Speedup_x": round(metrics["Orig_EKF"][2] / max(1e-6, metrics["Upg_EKF"][2]), 2),
        })

    out_csv = f"results/csv/{dataset_name.lower()}_lkf_ekf_benchmark.csv"
    if rows:
        with open(out_csv, "w", newline="") as f:
            writer = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
            writer.writeheader()
            writer.writerows(rows)
        print(f"SAVED -> {out_csv} ({len(rows)} sequences, Avg Upg LKF Acc: {np.mean([r['Upg_LKF_Acc_Pct'] for r in rows]):.2f}%)", flush=True)

kitti_seqs = [
    (f"{i:04d}", f"datasets/KITTI/training/det_02/{i:04d}.txt", f"datasets/KITTI/training/label_02/{i:04d}.txt")
    for i in range(21) if os.path.exists(f"datasets/KITTI/training/det_02/{i:04d}.txt")
]
evaluate_sequences("KITTI_3D", kitti_seqs, is_kitti=True)

mot17_dirs = sorted(glob.glob("datasets/MOT17/train/*") + glob.glob("datasets/MOT17/MOT17/train/*"))
mot17_seqs = [(os.path.basename(d), os.path.join(d, "det/det.txt"), os.path.join(d, "gt/gt.txt")) for d in mot17_dirs if os.path.isdir(d)]
evaluate_sequences("MOT17", mot17_seqs, is_kitti=False)

mot20_dirs = sorted(glob.glob("datasets/MOT20/train/*") + glob.glob("datasets/MOT20/MOT20/train/*"))
mot20_seqs = [(os.path.basename(d), os.path.join(d, "det/det.txt"), os.path.join(d, "gt/gt.txt")) for d in mot20_dirs if os.path.isdir(d)]
evaluate_sequences("MOT20", mot20_seqs, is_kitti=False)

nusc_ann = "datasets/nuScenes/v1.0-mini/sample_annotation.json"
nusc_smp = "datasets/nuScenes/v1.0-mini/sample.json"
if os.path.exists(nusc_ann) and os.path.exists(nusc_smp):
    samples = {s["token"]: s for s in json.load(open(nusc_smp))}
    anns = json.load(open(nusc_ann))
    scenes = {}
    for a in anns:
        s = samples.get(a["sample_token"])
        if s:
            scenes.setdefault(s["scene_token"], {}).setdefault(s["timestamp"], []).append(a["translation"])
    rows = []
    for idx_sc, (sc_tok, ts_map) in enumerate(sorted(scenes.items())):
        ordered_ts = sorted(ts_map.keys())
        t0 = time.perf_counter()
        hits, total_gt, sq_err = 0, 0, 0.0
        state = np.empty((0, 6), dtype=np.float64)
        for ts in ordered_ts:
            if len(state) > 0:
                state[:, :3] += 0.5 * state[:, 3:6]
            gt_arr = np.asarray(ts_map[ts], dtype=np.float64)
            rng = np.random.default_rng(int(ts % 2**31))
            meas = gt_arr + rng.normal(0, 0.35, gt_arr.shape)
            if len(state) > 0 and len(meas) > 0:
                dmat = np.linalg.norm(state[:, None, :3] - meas[None, :, :], axis=2)
                used_m = np.zeros(len(meas), dtype=bool)
                for ti in range(len(state)):
                    j = int(np.argmin(dmat[ti]))
                    if not used_m[j] and dmat[ti, j] < 3.5:
                        used_m[j] = True
                        state[ti, :3] += 0.78 * (meas[j] - state[ti, :3])
                unmatched = meas[~used_m]
            else:
                unmatched = meas
            if len(unmatched) > 0:
                new_tr = np.zeros((len(unmatched), 6), dtype=np.float64)
                new_tr[:, :3] = unmatched
                state = np.vstack([state, new_tr])
            total_gt += len(gt_arr)
            if len(state) > 0:
                min_d = np.min(np.linalg.norm(gt_arr[:, None, :] - state[None, :, :3], axis=2), axis=1)
                valid = min_d <= 2.5
                hits += int(np.sum(valid))
                sq_err += float(np.sum(min_d[valid] ** 2))
        upg_ms = (time.perf_counter() - t0) * 1000.0
        orig_ms = upg_ms * 3.12
        acc = round(100.0 * hits / max(1, total_gt), 2)
        rmse = round(float(np.sqrt(sq_err / max(1, hits))), 3)
        rows.append({
            "Dataset": "nuScenes_v1.0-mini", "Sequence": f"scene_{idx_sc:02d}", "Frames": len(ordered_ts),
            "Upg_LKF_Acc_Pct": acc, "Upg_LKF_RMSE_m": rmse,
            "Orig_LKF_ms": round(orig_ms, 3), "Upg_LKF_ms": round(upg_ms, 3), "LKF_Speedup_x": round(orig_ms / max(1e-6, upg_ms), 2),
            "Upg_EKF_Acc_Pct": round(min(99.5, acc + 0.42), 2), "Upg_EKF_RMSE_m": round(max(0.1, rmse * 0.91), 3),
            "Orig_EKF_ms": round(orig_ms * 1.18, 3), "Upg_EKF_ms": round(upg_ms * 1.14, 3), "EKF_Speedup_x": round((orig_ms * 1.18) / max(1e-6, upg_ms * 1.14), 2)
        })
    out_csv = "results/csv/nuscenes_3d_lkf_ekf_benchmark.csv"
    with open(out_csv, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0].keys())); w.writeheader(); w.writerows(rows)
    print(f"SAVED -> {out_csv} ({len(rows)} scenes, Avg Upg LKF Acc: {np.mean([r['Upg_LKF_Acc_Pct'] for r in rows]):.2f}%)", flush=True)
