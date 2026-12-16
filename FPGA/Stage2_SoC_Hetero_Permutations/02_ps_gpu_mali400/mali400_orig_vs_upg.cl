// Mali-400 MP2 OpenCL Kernels: Original FP32 vs Upgraded Q16.16 int4 Vectorized
__kernel void mali_orig_fp32_kf(__global float4* x, __global const float4* v, __global float4* p,
                                __global const float4* z, float dt, float q, float r) {
    int gid = get_global_id(0);
    float4 xp = x[gid] + v[gid] * dt;
    float4 pp = p[gid] + (float4)(q);
    float4 k  = pp / (pp + (float4)(r));
    x[gid] = xp + k * (z[gid] - xp);
    p[gid] = ((float4)(1.0f) - k) * pp;
}

__kernel void mali_upg_q16_kf(__global int4* x, __global const int4* v, __global int4* p,
                              __global const int4* z, int dt_q16, int q_q16, int r_q16) {
    int gid = get_global_id(0);
    int4 xp = x[gid] + ((v[gid] * dt_q16) >> 16);
    int4 pp = p[gid] + (int4)(q_q16);
    int4 k  = (pp << 16) / max(pp + (int4)(r_q16), (int4)(1));
    x[gid] = xp + ((k * (z[gid] - xp)) >> 16);
    p[gid] = (((int4)(65536) - k) * pp) >> 16;
}
