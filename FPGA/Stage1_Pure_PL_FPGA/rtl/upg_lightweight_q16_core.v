`timescale 1ns / 1ps
// Upgraded Lightweight 3-Stage Pipelined Q16.16 LKF/EKF Core (II = 1 cycle/lane)
module upg_lightweight_q16_core #(
    parameter integer DATA_W = 32,
    parameter integer FRAC_W = 16
)(
    input  wire                      clk,
    input  wire                      rst_n,
    input  wire                      is_ekf,
    input  wire                      s_axis_tvalid,
    output wire                      s_axis_tready,
    input  wire signed [DATA_W-1:0]  x_prior, v_prior, p_prior, z_meas,
    input  wire signed [DATA_W-1:0]  dt_q16, q_noise, r_noise,
    output reg                       m_axis_tvalid,
    input  wire                      m_axis_tready,
    output reg  signed [DATA_W-1:0]  x_post, p_post
);
    localparam signed [DATA_W-1:0] ONE_Q16 = 32'sh0001_0000;
    wire pipe_en = m_axis_tready || !m_axis_tvalid;
    assign s_axis_tready = pipe_en;

    // Stage 1: State & Covariance Prediction (+ lightweight EKF Taylor Jacobian term)
    reg vld_s1;
    reg signed [DATA_W-1:0] x_s1, p_s1, z_s1, r_s1;
    wire signed [2*DATA_W-1:0] v_dt_full = v_prior * dt_q16;
    wire signed [DATA_W-1:0]   x_lin     = x_prior + (v_dt_full >>> FRAC_W);
    wire signed [2*DATA_W-1:0] ekf_quad  = x_lin * x_lin;
    wire signed [DATA_W-1:0]   x_pred_w  = is_ekf ? (x_lin - (ekf_quad >>> (FRAC_W + 4))) : x_lin;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            vld_s1 <= 0; x_s1 <= 0; p_s1 <= 0; z_s1 <= 0; r_s1 <= 0;
        end else if (pipe_en) begin
            vld_s1 <= s_axis_tvalid;
            x_s1   <= x_pred_w;
            p_s1   <= p_prior + q_noise;
            z_s1   <= z_meas;
            r_s1   <= r_noise;
        end
    end

    // Stage 2: Innovation & Kalman Gain
    reg vld_s2;
    reg signed [DATA_W-1:0] x_s2, p_s2, innov_s2, k_s2;
    wire signed [DATA_W-1:0]   denom   = p_s1 + r_s1;
    wire signed [2*DATA_W-1:0] num_ext = {{DATA_W{p_s1[DATA_W-1]}}, p_s1} <<< FRAC_W;
    wire signed [DATA_W-1:0]   k_calc  = (denom != 0) ? (num_ext / denom) : ONE_Q16;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            vld_s2 <= 0; x_s2 <= 0; p_s2 <= 0; innov_s2 <= 0; k_s2 <= 0;
        end else if (pipe_en) begin
            vld_s2   <= vld_s1;
            x_s2     <= x_s1;
            p_s2     <= p_s1;
            innov_s2 <= z_s1 - x_s1;
            k_s2     <= k_calc;
        end
    end

    // Stage 3: Joseph-Stabilized Posterior Update
    wire signed [2*DATA_W-1:0] k_inn = k_s2 * innov_s2;
    wire signed [2*DATA_W-1:0] p_upd = (ONE_Q16 - k_s2) * p_s2;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            m_axis_tvalid <= 0; x_post <= 0; p_post <= 0;
        end else if (pipe_en) begin
            m_axis_tvalid <= vld_s2;
            x_post        <= x_s2 + (k_inn >>> FRAC_W);
            p_post        <= p_upd >>> FRAC_W;
        end
    end
endmodule
