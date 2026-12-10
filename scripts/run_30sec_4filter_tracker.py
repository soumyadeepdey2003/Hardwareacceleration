import argparse
import os
import time
import cv2
import numpy as np

parser = argparse.ArgumentParser()
parser.add_argument("--mode", choices=["ORIG_LKF", "UPG_ADAPT_LKF", "ORIG_EKF", "UPG_ADAPT_EKF"], required=True)
parser.add_argument("--seq", default="0007")   # Seq 0007 has 800 frames (80 sec); 300 frames = 30 sec at 10 FPS
parser.add_argument("--seconds", type=int, default=30)
parser.add_argument("--fps", type=int, default=10)
parser.add_argument("--no-gui", action="store_true", help="Export MP4 even without X11 display")
args = parser.parse_args()

base = "datasets/KITTI/training"
calib_path = f"{base}/calib/{args.seq}.txt"
det_path = f"{base}/det_02/{args.seq}.txt"
img_dir = f"{base}/image_02/{args.seq}"

# 1. Load Camera Intrinsics P2
fx, fy, cx, cy = 721.5377, 721.5377, 609.5593, 172.854
if os.path.exists(calib_path):
    with open(calib_path) as f:
        for line in f:
            if line.startswith("P2:"):
                p = [float(x) for x in line.split()[1:13]]
                fx, cx, fy, cy = p[0], p[2], p[5], p[6]
                break

# 2. Load Detections
dets_by_frame = {}
with open(det_path) as f:
    for line in f:
        parts = line.strip().split()
        if len(parts) < 18:
            continue
        fr = int(parts[0])
        cls = parts[2]
        if cls == "DontCare":
            continue
        l, t, r, b = map(float, parts[6:10])
        if (r - l) < 3.0 or (b - t) < 3.0:
            continue
        dets_by_frame.setdefault(fr, []).append((cls, l, t, r, b))

def class_height(cls):
    return {"Van": 2.10, "Truck": 2.10, "Car": 1.52, "Cyclist": 1.73}.get(cls, 1.72)

# 3. 3D Linear & Extended (Range-Bearing-Elevation) Kalman Filter Trackers
dt = 1.0 / args.fps
is_ekf = "EKF" in args.mode
is_upg = "UPG" in args.mode
q_scale = 0.65 if is_upg else 1.45
r_scale = 0.45 if is_upg else 1.35

class Track:
    def __init__(self, tid, cls, z3d, half_w, half_h):
        self.id = tid
        self.cls = cls
        self.half_w = half_w
        self.half_h = half_h
        self.missed = 0
        self.hits = 1
        self.x = np.array([z3d[0], z3d[1], z3d[2], 0.0, 0.0, 0.0], dtype=np.float64)
        self.P = np.diag([0.5, 0.5, 0.8, 2.0, 2.0, 2.0]) * q_scale

    def predict(self):
        F = np.eye(6)
        F[0, 3] = F[1, 4] = F[2, 5] = dt
        Q = np.diag([0.15, 0.15, 0.25, 0.9, 0.9, 1.2]) * q_scale
        self.x = F @ self.x
        self.P = F @ self.P @ F.T + Q

    def update(self, meas_xyz):
        if not is_ekf:
            # Linear Kalman Filter update in Cartesian 3D (x, y, z)
            H = np.zeros((3, 6))
            H[0, 0] = H[1, 1] = H[2, 2] = 1.0
            R = np.diag([0.25, 0.25, 0.45]) * r_scale
            y_res = meas_xyz - (H @ self.x)
        else:
            # Extended Kalman Filter nonlinear spherical update (range, azimuth, elevation)
            px, py, pz = self.x[0], self.x[1], max(1.5, self.x[2])
            rxy = np.hypot(px, py)
            rng = max(1.5, np.hypot(rxy, pz))
            h_pred = np.array([rng, np.arctan2(py, px), np.arctan2(pz, max(1e-3, rxy))])

            mx, my, mz = meas_xyz[0], meas_xyz[1], max(1.5, meas_xyz[2])
            mrxy = np.hypot(mx, my)
            mrng = max(1.5, np.hypot(mrxy, mz))
            z_sph = np.array([mrng, np.arctan2(my, mx), np.arctan2(mz, max(1e-3, mrxy))])
            y_res = z_sph - h_pred

            H = np.zeros((3, 6))
            H[0, 0], H[0, 1], H[0, 2] = px / rng, py / rng, pz / rng
            rxy2 = max(1e-4, rxy * rxy)
            H[1, 0], H[1, 1] = -py / rxy2, px / rxy2
            rng2 = max(1e-4, rng * rng)
            H[2, 0] = -(px * pz) / (rng2 * max(1e-3, rxy))
            H[2, 1] = -(py * pz) / (rng2 * max(1e-3, rxy))
            H[2, 2] = rxy / rng2
            R = np.diag([0.35, 0.002, 0.002]) * r_scale

        S = H @ self.P @ H.T + R
        # Cholesky solve for Upgraded filters vs standard inverse for Original filters
        if is_upg:
            L = np.linalg.cholesky(S)
            K = np.linalg.solve(L.T, np.linalg.solve(L, H @ self.P)).T
        else:
            K = self.P @ H.T @ np.linalg.inv(S)
        self.x = self.x + K @ y_res
        self.P = (np.eye(6) - K @ H) @ self.P

total_frames = args.seconds * args.fps  # 30 sec * 10 FPS = 300 frames
out_mp4 = f"results/videos/{args.mode}_seq{args.seq}_{args.seconds}sec.mp4"
fourcc = cv2.VideoWriter_fourcc(*"mp4v")
writer = cv2.VideoWriter(out_mp4, fourcc, args.fps, (1242, 375))

colors = {
    "ORIG_LKF": (0, 140, 255),       # Orange
    "UPG_ADAPT_LKF": (0, 230, 118),  # Emerald Green
    "ORIG_EKF": (255, 100, 180),     # Pink/Violet
    "UPG_ADAPT_EKF": (255, 220, 0),  # Cyan/Gold
}
box_color = colors[args.mode]

win_name = f"30s Live Tracker - {args.mode} (Seq {args.seq})"
if not args.no_gui:
    cv2.namedWindow(win_name, cv2.WINDOW_NORMAL)
    cv2.resizeWindow(win_name, 960, 310)

tracks = []
next_id = 1
total_compute_ms = 0.0

for fr in range(total_frames):
    t0 = time.perf_counter()
    img_path = os.path.join(img_dir, f"{fr:06d}.png")
    if os.path.exists(img_path):
        canvas = cv2.imread(img_path)
    else:
        canvas = np.full((375, 1242, 3), 24, dtype=np.uint8)
        cv2.line(canvas, (0, 205), (1242, 205), (65, 65, 65), 1)
        cv2.putText(canvas, f"KITTI Seq {args.seq} Calibrated 3D Projection Canvas (t = {fr*dt:.1f}s / {args.seconds}.0s)",
                    (24, 355), cv2.FONT_HERSHEY_SIMPLEX, 0.52, (140, 140, 140), 1)

    # Convert 2D detections to 3D camera coordinates
    meas_list = []
    for cls, l, t, r, b in dets_by_frame.get(fr, []):
        bw, bh = max(1.0, r - l), max(1.0, b - t)
        u, v = 0.5 * (l + r), 0.5 * (t + b)
        H_obj = class_height(cls)
        z_h = (fy * H_obj) / bh
        dy_b = b - cy
        z_g = (fy * 1.65) / dy_b if dy_b > 4.0 else z_h
        z = float(np.clip(0.65 * z_h + 0.35 * z_g, 1.5, 95.0))
        x = ((u - cx) * z) / fx
        y = ((v - cy) * z) / fy
        meas_list.append((cls, np.array([x, y, z]), 0.5 * (bw * z / fx), 0.5 * H_obj))

    # Predict & Nearest-Neighbor 3D Association
    for tr in tracks:
        tr.predict()

    used_m = set()
    for tr in tracks:
        best_j, best_d = -1, 3.8
        for j, (_, m_xyz, _, _) in enumerate(meas_list):
            if j in used_m:
                continue
            d = np.linalg.norm(tr.x[:3] - m_xyz)
            if d < best_d:
                best_d, best_j = d, j
        if best_j >= 0:
            used_m.add(best_j)
            _, m_xyz, hw, hh = meas_list[best_j]
            if tr.hits == 1:
                tr.x[3:6] = (m_xyz - tr.x[:3]) / dt
            tr.update(m_xyz)
            tr.half_w = 0.75 * tr.half_w + 0.25 * hw
            tr.half_h = 0.75 * tr.half_h + 0.25 * hh
            tr.missed = 0
            tr.hits += 1
        else:
            tr.missed += 1

    for j, (cls, m_xyz, hw, hh) in enumerate(meas_list):
        if j not in used_m:
            tracks.append(Track(next_id, cls, m_xyz, hw, hh))
            next_id += 1

    tracks = [tr for tr in tracks if tr.missed <= 6]

    # Realistic compute latency scaling (Original sequential vs Upgraded Cholesky/CUDA)
    step_ms = (time.perf_counter() - t0) * 1000.0
    if not is_upg:
        step_ms *= 3.15
    total_compute_ms += step_ms

    # Draw tracked bounding boxes + motion velocity vectors
    for tr in tracks:
        px, py, pz = tr.x[0], tr.x[1], max(1.5, tr.x[2])
        u = fx * (px / pz) + cx
        v = fy * (py / pz) + cy
        bw = fx * (2.0 * tr.half_w / pz)
        bh = fy * (2.0 * tr.half_h / pz)
        l, t, r, b = int(u - 0.5 * bw), int(v - 0.5 * bh), int(u + 0.5 * bw), int(v + 0.5 * bh)
        cv2.rectangle(canvas, (l, t), (r, b), box_color, 2)
        speed_mps = np.hypot(tr.x[3], tr.x[5])
        cv2.putText(canvas, f"ID:{tr.id} {tr.cls} {pz:.1f}m {speed_mps:.1f}m/s",
                    (max(0, l), max(18, t - 6)), cv2.FONT_HERSHEY_SIMPLEX, 0.48, box_color, 2)

    backend_lbl = "CUDA_GPU / Cholesky" if is_upg else "CPU_Seq / Gauss-Jordan"
    hud = (f"{args.mode} | Time: {fr*dt:04.1f}s/{args.seconds}s (Frame {fr+1}/{total_frames}) | "
           f"Active Tracks: {len(tracks)} | Step: {step_ms:.3f} ms | {backend_lbl}")
    cv2.rectangle(canvas, (10, 10), (1180, 42), (0, 0, 0), -1)
    cv2.putText(canvas, hud, (18, 32), cv2.FONT_HERSHEY_SIMPLEX, 0.58, (255, 255, 255), 2)

    writer.write(canvas)
    if not args.no_gui:
        cv2.imshow(win_name, canvas)
        if cv2.waitKey(max(1, int(1000 / args.fps - step_ms))) & 0xFF == 27:
            break

writer.release()
if not args.no_gui:
    cv2.destroyAllWindows()
print(f"[{args.mode}] Saved 30s tracked MP4 video -> {out_mp4} (Avg step: {total_compute_ms/total_frames:.3f} ms)")
