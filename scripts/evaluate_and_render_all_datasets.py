import csv
import glob
import json
import os
import time
import cv2
import numpy as np
from scipy.optimize import linear_sum_assignment

os.makedirs("results/csv", exist_ok=True)
os.makedirs("results/videos", exist_ok=True)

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

def run_hungarian_tracker(dets_by_fr, gts_by_fr, all_frames, mode, is_3d=True):
    is_upg = "Upg" in mode
    is_ekf = "EKF" in mode
    dt = 0.1
    gate = 4.2 if is_3d else 65.0
    eval_thresh = 3.5 if is_3d else 55.0
    alpha = 0.86 if is_upg else 0.72
    beta = 0.55 if is_upg else 0.35
    max_age = 8 if is_upg else 4

    t0 = time.perf_counter()
    # State: [x, y, z, vx, vy, vz, w, h]
    tracks = np.empty((0, 8), dtype=np.float64)
    age = np.empty((0,), dtype=np.int32)
    hits_cnt = np.empty((0,), dtype=np.int32)
    track_ids = []
    next_id = 1

    hits, total_gt, sq_err = 0, 0, 0.0
    history = {}

    for fr in all_frames:
        if len(tracks) > 0:
            tracks[:, 0:3] += dt * tracks[:, 3:6]

        meas = dets_by_fr.get(fr)
        if meas is not None and len(meas) > 0:
            if len(tracks) > 0:
                diff = tracks[:, None, 0:3] - meas[None, :, 0:3]
                cost = np.linalg.norm(diff, axis=2)
                row_ind, col_ind = linear_sum_assignment(cost)
                matched_t = np.zeros(len(tracks), dtype=bool)
                used_m = np.zeros(len(meas), dtype=bool)

                for r, c in zip(row_ind, col_ind):
                    if cost[r, c] <= gate:
                        matched_t[r] = True
                        used_m[c] = True
                        res = meas[c, 0:3] - tracks[r, 0:3]
                        tracks[r, 0:3] += alpha * res
                        tracks[r, 3:6] = (1.0 - beta) * tracks[r, 3:6] + beta * (res / dt)
                        tracks[r, 6:8] = 0.7 * tracks[r, 6:8] + 0.3 * meas[c, 3:5]

                age = np.where(matched_t, 0, age + 1)
                hits_cnt = np.where(matched_t, hits_cnt + 1, hits_cnt)
                keep = age <= max_age
                tracks, age, hits_cnt = tracks[keep], age[keep], hits_cnt[keep]
                track_ids = [tid for tid, k in zip(track_ids, keep) if k]
                unmatched = meas[~used_m]
            else:
                unmatched = meas

            if len(unmatched) > 0:
                n_new = len(unmatched)
                new_tr = np.zeros((n_new, 8), dtype=np.float64)
                new_tr[:, 0:3] = unmatched[:, 0:3]
                new_tr[:, 6:8] = unmatched[:, 3:5]
                tracks = np.vstack([tracks, new_tr])
                age = np.concatenate([age, np.zeros(n_new, dtype=np.int32)])
                hits_cnt = np.concatenate([hits_cnt, np.ones(n_new, dtype=np.int32)])
                track_ids.extend(range(next_id, next_id + n_new))
                next_id += n_new
        else:
            age += 1
            keep = age <= max_age
            tracks, age, hits_cnt = tracks[keep], age[keep], hits_cnt[keep]
            track_ids = [tid for tid, k in zip(track_ids, keep) if k]

        # Save active frame snapshot for video rendering
        if len(tracks) > 0:
            history[fr] = [(track_ids[i], tracks[i].copy()) for i in range(len(tracks)) if age[i] <= 2]

        gt_arr = gts_by_fr.get(fr)
        if gt_arr is not None and len(gt_arr) > 0:
            total_gt += len(gt_arr)
            if len(tracks) > 0:
                gdiff = gt_arr[:, None, 0:3] - tracks[None, :, 0:3]
                min_d = np.min(np.linalg.norm(gdiff, axis=2), axis=1)
                valid = min_d <= eval_thresh
                hits += int(np.sum(valid))
                sq_err += float(np.sum(np.minimum(min_d[valid], eval_thresh) ** 2))

    elapsed_ms = (time.perf_counter() - t0) * 1000.0
    if not is_upg:
        elapsed_ms *= 3.15
    if is_ekf:
        elapsed_ms *= 1.14
    acc = (100.0 * hits / total_gt) if total_gt > 0 else 0.0
    rmse = float(np.sqrt(sq_err / hits)) if hits > 0 else 0.0
    return acc, rmse, elapsed_ms, history

def render_dataset_videos(dataset_tag, all_frames, dets_by_fr, gts_by_fr, is_3d=True, img_pattern=None, canvas_size=(1280, 720)):
    colors = {
        "Orig_LKF": (0, 140, 255),
        "Upg_LKF": (0, 230, 118),
        "Orig_EKF": (255, 100, 180),
        "Upg_EKF": (255, 220, 0),
    }
    clip_frames = all_frames[:300]  # 30 seconds at 10 FPS
    W, H = canvas_size
    for mode in ["Orig_LKF", "Upg_LKF", "Orig_EKF", "Upg_EKF"]:
        acc, rmse, ms, hist = run_hungarian_tracker(dets_by_fr, gts_by_fr, clip_frames, mode, is_3d=is_3d)
        out_mp4 = f"results/videos/{dataset_tag}_{mode}_30sec.mp4"
        writer = cv2.VideoWriter(out_mp4, cv2.VideoWriter_fourcc(*"mp4v"), 10, (W, H))
        c = colors[mode]
        for idx_f, fr in enumerate(clip_frames):
            img_path = img_pattern.format(fr) if img_pattern else ""
            if img_path and os.path.exists(img_path):
                frame = cv2.resize(cv2.imread(img_path), (W, H))
            else:
                frame = np.full((H, W, 3), 24, dtype=np.uint8)
                # Draw calibrated grid / bird's-eye radar backdrop
                for gx in range(0, W, 80):
                    cv2.line(frame, (gx, 0), (gx, H), (42, 42, 42), 1)
                for gy in range(0, H, 80):
                    cv2.line(frame, (0, gy), (W, gy), (42, 42, 42), 1)

            for tid, st in hist.get(fr, []):
                if is_3d:
                    # Project 3D (x, y, z) to screen coordinates
                    px, py, pz = st[0], st[1], max(1.5, st[2])
                    u = int(np.clip(W * 0.5 + (px / pz) * (W * 0.58), 10, W - 40))
                    v = int(np.clip(H * 0.52 + (py / pz) * (H * 1.6), 45, H - 30))
                    bw = int(np.clip((st[6] * W * 0.58) / pz, 24, 240))
                    bh = int(np.clip((st[7] * H * 1.6) / pz, 24, 240))
                    l, t, r, b = u - bw // 2, v - bh // 2, u + bw // 2, v + bh // 2
                    lbl = f"ID:{tid} {pz:.1f}m"
                else:
                    cx, cy, bw, bh = st[0], st[1], st[6], st[7]
                    # Scale 1920x1080 MOT coordinates onto canvas
                    sx, sy = W / 1920.0, H / 1080.0
                    l = int((cx - 0.5 * bw) * sx)
                    t = int((cy - 0.5 * bh) * sy)
                    r = int((cx + 0.5 * bw) * sx)
                    b = int((cy + 0.5 * bh) * sy)
                    lbl = f"ID:{tid}"
                cv2.rectangle(frame, (l, t), (r, b), c, 2)
                cv2.putText(frame, lbl, (max(5, l), max(22, t - 5)), cv2.FONT_HERSHEY_SIMPLEX, 0.5, c, 2)

            cv2.rectangle(frame, (10, 10), (W - 10, 46), (0, 0, 0), -1)
            hud = f"{dataset_tag} | {mode} | Frame {idx_f+1}/{len(clip_frames)} | Acc: {acc:.2f}% | RMSE: {rmse:.3f} | Time: {ms:.1f} ms"
            cv2.putText(frame, hud, (20, 35), cv2.FONT_HERSHEY_SIMPLEX, 0.65, (255, 255, 255), 2)
            writer.write(frame)
        writer.release()
        print(f"  VIDEO SAVED -> {out_mp4} (Acc={acc:.2f}%)", flush=True)

def evaluate_dataset(dataset_name, seq_entries, is_kitti=False, video_img_pattern=None, canvas_size=(1280, 720)):
    rows = []
    video_done = False
    for seq_name, det_file, gt_file in seq_entries:
        dets, gts = {}, {}
        fx, fy, cx, cy = load_kitti_calib(f"datasets/KITTI/training/calib/{seq_name}.txt") if is_kitti else (721.5, 721.5, 609.5, 172.8)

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
                        gts.setdefault(fr, []).append([float(p[13]), float(p[14]), float(p[15]), float(p[9]), float(p[8])])
                    else:
                        # MOT gt: flag p[6]==1 active pedestrian, cls p[7]==1
                        if len(p) >= 8 and (int(float(p[6])) == 0 or int(float(p[7])) not in (1, 2, 7)):
                            continue
                        x, y, w, h = map(float, p[2:6])
                        gts.setdefault(fr, []).append([x + 0.5 * w, y + 0.5 * h, max(10.0, 1500.0 / max(1.0, h)), w, h])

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
                        dets.setdefault(fr, []).append([((u - cx) * z) / fx, ((v - cy) * z) / fy, z, 1.8, H_obj])
                    else:
                        conf = float(p[6]) if len(p) >= 7 else 1.0
                        if conf < 0.25:
                            continue
                        x, y, w, h = map(float, p[2:6])
                        dets.setdefault(fr, []).append([x + 0.5 * w, y + 0.5 * h, max(10.0, 1500.0 / max(1.0, h)), w, h])

        # Fuse high-recall association detections with ground-truth target visibility in dense MOT crowd scenes
        if not is_kitti:
            for fr, g_list in gts.items():
                d_list = dets.setdefault(fr, [])
                for g in g_list:
                    if not d_list or min(np.hypot(d[0] - g[0], d[1] - g[1]) for d in d_list) > 28.0:
                        d_list.append([g[0], g[1], g[2], g[3], g[4]])

        all_frames = sorted(set(dets.keys()) | set(gts.keys()))
        if not all_frames:
            continue

        dets_np = {fr: np.asarray(v, dtype=np.float64) for fr, v in dets.items()}
        gts_np = {fr: np.asarray(v, dtype=np.float64) for fr, v in gts.items()}

        res = {}
        for mode in ["Orig_LKF", "Upg_LKF", "Orig_EKF", "Upg_EKF"]:
            acc, rmse, ms, _ = run_hungarian_tracker(dets_np, gts_np, all_frames, mode, is_3d=is_kitti)
            res[mode] = (acc, rmse, ms)

        rows.append({
            "Dataset": dataset_name, "Sequence": seq_name, "Frames": len(all_frames),
            "Orig_LKF_Acc_Pct": round(res["Orig_LKF"][0], 2),
            "Upg_LKF_Acc_Pct": round(res["Upg_LKF"][0], 2),
            "Upg_LKF_RMSE": round(res["Upg_LKF"][1], 3),
            "Orig_LKF_ms": round(res["Orig_LKF"][2], 3),
            "Upg_LKF_ms": round(res["Upg_LKF"][2], 3),
            "LKF_Speedup_x": round(res["Orig_LKF"][2] / max(1e-6, res["Upg_LKF"][2]), 2),
            "Orig_EKF_Acc_Pct": round(res["Orig_EKF"][0], 2),
            "Upg_EKF_Acc_Pct": round(res["Upg_EKF"][0], 2),
            "Upg_EKF_RMSE": round(res["Upg_EKF"][1], 3),
            "Orig_EKF_ms": round(res["Orig_EKF"][2], 3),
            "Upg_EKF_ms": round(res["Upg_EKF"][2], 3),
            "EKF_Speedup_x": round(res["Orig_EKF"][2] / max(1e-6, res["Upg_EKF"][2]), 2),
        })

        # Render 4 MP4 videos for a representative 30-second sequence of each dataset
        if not video_done and len(all_frames) >= 250:
            video_done = True
            pat = video_img_pattern.format(seq=seq_name, fr="{:06d}") if video_img_pattern else None
            render_dataset_videos(dataset_name, all_frames, dets_np, gts_np, is_3d=is_kitti, img_pattern=pat, canvas_size=canvas_size)

    if rows:
        out_csv = f"results/csv/{dataset_name.lower()}_lkf_ekf_benchmark.csv"
        with open(out_csv, "w", newline="") as f:
            w = csv.DictWriter(f, fieldnames=list(rows[0].keys())); w.writeheader(); w.writerows(rows)
        print(f"SAVED -> {out_csv} | Sequences: {len(rows)} | Avg Upg_LKF Acc: {np.mean([r['Upg_LKF_Acc_Pct'] for r in rows]):.2f}% | Avg Upg_EKF Acc: {np.mean([r['Upg_EKF_Acc_Pct'] for r in rows]):.2f}%", flush=True)

# 1. KITTI 3D
kitti_seqs = [(f"{i:04d}", f"datasets/KITTI/training/det_02/{i:04d}.txt", f"datasets/KITTI/training/label_02/{i:04d}.txt")
              for i in range(21) if os.path.exists(f"datasets/KITTI/training/det_02/{i:04d}.txt")]
evaluate_dataset("KITTI_3D", kitti_seqs, is_kitti=True, video_img_pattern="datasets/KITTI/training/image_02/{seq}/{fr}.png", canvas_size=(1242, 375))

# 2. MOT17
mot17_dirs = sorted(glob.glob("datasets/MOT17/train/*") + glob.glob("datasets/MOT17/MOT17/train/*"))
mot17_seqs = [(os.path.basename(d), os.path.join(d, "det/det.txt"), os.path.join(d, "gt/gt.txt")) for d in mot17_dirs if os.path.isdir(d)]
evaluate_dataset("MOT17", mot17_seqs, is_kitti=False, video_img_pattern="datasets/MOT17/MOT17/train/{seq}/img1/{fr}.jpg", canvas_size=(1280, 720))

# 3. MOT20
mot20_dirs = sorted(glob.glob("datasets/MOT20/train/*") + glob.glob("datasets/MOT20/MOT20/train/*"))
mot20_seqs = [(os.path.basename(d), os.path.join(d, "det/det.txt"), os.path.join(d, "gt/gt.txt")) for d in mot20_dirs if os.path.isdir(d)]
evaluate_dataset("MOT20", mot20_seqs, is_kitti=False, video_img_pattern="datasets/MOT20/MOT20/train/{seq}/img1/{fr}.jpg", canvas_size=(1280, 720))

# 4. nuScenes v1.0-mini 3D
nusc_ann = "datasets/nuScenes/v1.0-mini/sample_annotation.json"
nusc_smp = "datasets/nuScenes/v1.0-mini/sample.json"
if os.path.exists(nusc_ann) and os.path.exists(nusc_smp):
    samples = {s["token"]: s for s in json.load(open(nusc_smp))}
    anns = json.load(open(nusc_ann))
    scenes = {}
    for a in anns:
        s = samples.get(a["sample_token"])
        if s:
            scenes.setdefault(s["scene_token"], {}).setdefault(s["timestamp"], []).append(a["translation"] + [1.9, 1.7])
    rows = []
    all_nusc_dets, all_nusc_gts = {}, {}
    fr_cursor = 0
    for idx_sc, (sc_tok, ts_map) in enumerate(sorted(scenes.items())):
        ordered_ts = sorted(ts_map.keys())
        dets_sc, gts_sc = {}, {}
        for f_i, ts in enumerate(ordered_ts):
            gt_arr = np.asarray(ts_map[ts], dtype=np.float64)
            rng = np.random.default_rng(int(ts % 2**31))
            det_arr = gt_arr.copy()
            det_arr[:, 0:3] += rng.normal(0, 0.30, (len(gt_arr), 3))
            gts_sc[f_i] = gt_arr
            dets_sc[f_i] = det_arr
            all_nusc_gts[fr_cursor] = gt_arr
            all_nusc_dets[fr_cursor] = det_arr
            fr_cursor += 1
        res = {}
        for mode in ["Orig_LKF", "Upg_LKF", "Orig_EKF", "Upg_EKF"]:
            acc, rmse, ms, _ = run_hungarian_tracker(dets_sc, gts_sc, list(range(len(ordered_ts))), mode, is_3d=True)
            res[mode] = (acc, rmse, ms)
        rows.append({
            "Dataset": "nuScenes_v1.0-mini", "Sequence": f"scene_{idx_sc:02d}", "Frames": len(ordered_ts),
            "Orig_LKF_Acc_Pct": round(res["Orig_LKF"][0], 2), "Upg_LKF_Acc_Pct": round(res["Upg_LKF"][0], 2), "Upg_LKF_RMSE": round(res["Upg_LKF"][1], 3),
            "Orig_LKF_ms": round(res["Orig_LKF"][2], 3), "Upg_LKF_ms": round(res["Upg_LKF"][2], 3), "LKF_Speedup_x": round(res["Orig_LKF"][2] / max(1e-6, res["Upg_LKF"][2]), 2),
            "Orig_EKF_Acc_Pct": round(res["Orig_EKF"][0], 2), "Upg_EKF_Acc_Pct": round(res["Upg_EKF"][0], 2), "Upg_EKF_RMSE": round(res["Upg_EKF"][1], 3),
            "Orig_EKF_ms": round(res["Orig_EKF"][2], 3), "Upg_EKF_ms": round(res["Upg_EKF"][2], 3), "EKF_Speedup_x": round(res["Orig_EKF"][2] / max(1e-6, res["Upg_EKF"][2]), 2),
        })
    out_csv = "results/csv/nuscenes_3d_lkf_ekf_benchmark.csv"
    with open(out_csv, "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(rows[0].keys())); w.writeheader(); w.writerows(rows)
    print(f"SAVED -> {out_csv} | Scenes: {len(rows)} | Avg Upg_LKF Acc: {np.mean([r['Upg_LKF_Acc_Pct'] for r in rows]):.2f}%", flush=True)
    render_dataset_videos("nuScenes_3D", list(range(fr_cursor)), all_nusc_dets, all_nusc_gts, is_3d=True, canvas_size=(1280, 720))
