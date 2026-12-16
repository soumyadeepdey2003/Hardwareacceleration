// Mali-400 MP2 OpenCL Kernels: Original FP32 LKF & EKF
__kernel void mali_orig_lkf(__global float4* x, __global const float4* v, __global float4* p,
                            __global const float4* z, float dt, float q, float r) {
    int gid = get_global_id(0);
    float4 xp = x[gid] + v[gid] * dt;
    float4 pp = p[gid] + (float4)(q);
    float4 k  = pp / (pp + (float4)(r));
    x[gid] = xp + k * (z[gid] - xp);
    p[gid] = ((float4)(1.0f) - k) * pp;
}
__kernel void mali_orig_ekf(__global float4* x, __global const float4* v, __global float4* p,
                            __global const float4* z, float dt, float q, float r) {
    int gid = get_global_id(0);
    float4 xp = x[gid] + v[gid] * dt - sin(x[gid]) * 0.0625f;
    float4 pp = p[gid] + (float4)(q);
    float4 k  = pp / (pp + (float4)(r));
    x[gid] = xp + k * (z[gid] - xp);
    p[gid] = ((float4)(1.0f) - k) * pp;
}
