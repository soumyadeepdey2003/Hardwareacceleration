// Mali-400 MP2 OpenCL Kernels: Upgraded Lightweight Q16.16 LKF & EKF
__kernel void mali_upg_lkf(__global int4* x, __global const int4* v, __global int4* p,
                           __global const int4* z, int dt_q16, int q_q16, int r_q16) {
    int gid = get_global_id(0);
    int4 xp = x[gid] + ((v[gid] * dt_q16) >> 16);
    int4 pp = p[gid] + (int4)(q_q16);
    int4 k  = (pp << 16) / max(pp + (int4)(r_q16), (int4)(1));
    x[gid] = xp + ((k * (z[gid] - xp)) >> 16);
    p[gid] = (((int4)(65536) - k) * pp) >> 16;
}
__kernel void mali_upg_ekf(__global int4* x, __global const int4* v, __global int4* p,
                           __global const int4* z, int dt_q16, int q_q16, int r_q16) {
    int gid = get_global_id(0);
    int4 xl = x[gid] + ((v[gid] * dt_q16) >> 16);
    int4 xp = xl - ((xl * xl) >> 20);
    int4 pp = p[gid] + (int4)(q_q16);
    int4 k  = (pp << 16) / max(pp + (int4)(r_q16), (int4)(1));
    x[gid] = xp + ((k * (z[gid] - xp)) >> 16);
    p[gid] = (((int4)(65536) - k) * pp) >> 16;
}
