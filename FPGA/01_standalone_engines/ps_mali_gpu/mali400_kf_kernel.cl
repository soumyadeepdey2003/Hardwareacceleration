__kernel void mali_lightweight_kf_step(
    __global int4* x_state, __global const int4* v_state, __global int4* p_state,
    __global const int4* z_meas, const int dt_q16, const int q_q16, const int r_q16
) {
    int gid = get_global_id(0);
    int4 x = x_state[gid], v = v_state[gid], p = p_state[gid], z = z_meas[gid];
    int4 x_pred = x + ((v * dt_q16) >> 16);
    int4 p_pred = p + (int4)(q_q16);
    int4 denom  = p_pred + (int4)(r_q16);
    int4 k_gain = (p_pred << 16) / max(denom, (int4)(1));
    int4 innov  = z - x_pred;
    x_state[gid] = x_pred + ((k_gain * innov) >> 16);
    p_state[gid] = (((int4)(65536) - k_gain) * p_pred) >> 16;
}
