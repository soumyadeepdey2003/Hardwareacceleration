`timescale 1ns / 1ps
module lightweight_kf_core #(
    parameter integer DATA_W = 32,
    parameter integer FRAC_W = 16
)(
    input  wire                      clk,
    input  wire                      rst_n,
    input  wire                      s_axis_tvalid,
    output wire                      s_axis_tready,
    input  wire signed [DATA_W-1:0]  x_prior,
    input  wire signed [DATA_W-1:0]  v_prior,
    input  wire signed [DATA_W-1:0]  p_prior,
    input  wire signed [DATA_W-1:0]  z_meas,
    input  wire signed [DATA_W-1:0]  dt_q16,
    input  wire signed [DATA_W-1:0]  q_noise,
    input  wire signed [DATA_W-1:0]  r_noise,
    output reg                       m_axis_tvalid,
    input  wire                      m_axis_tready,
    output reg  signed [DATA_W-1:0]  x_post,
    output reg  signed [DATA_W-1:0]  p_post
);
    localparam signed [DATA_W-1:0] ONE_Q16 = 32'sh0001_0000;
    wire pipe_en = m_axis_tready || !m_axis_tvalid;
    assign s_axis_tready = pipe_en;

    // Stage 1: Predict (x_pred = x + v*dt, P_pred = P + Q)
    reg                     vld_s1;
    reg signed [DATA_W-1:0] x_pred_s1, p_pred_s1, z_meas_s1, r_noise_s1;
    wire signed [2*DATA_W-1:0] v_dt_full = v_prior * dt_q16;
    wire signed [DATA_W-1:0]   v_dt_q16  = v_dt_full >>> FRAC_W;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            vld_s1 <= 1'b0; x_pred_s1 <= 0; p_pred_s1 <= 0; z_meas_s1 <= 0; r_noise_s1 <= 0;
        end else if (pipe_en) begin
            vld_s1     <= s_axis_tvalid;
            x_pred_s1  <= x_prior + v_dt_q16;
            p_pred_s1  <= p_prior + q_noise;
            z_meas_s1  <= z_meas;
            r_noise_s1 <= r_noise;
        end
    end

    // Stage 2: Innovation & Kalman Gain (K = (P_pred << 16) / (P_pred + R))
    reg                     vld_s2;
    reg signed [DATA_W-1:0] x_pred_s2, p_pred_s2, innov_s2, k_gain_s2;
    wire signed [DATA_W-1:0]   s_denom   = p_pred_s1 + r_noise_s1;
    wire signed [2*DATA_W-1:0] p_num_ext = {{DATA_W{p_pred_s1[DATA_W-1]}}, p_pred_s1} <<< FRAC_W;
    wire signed [DATA_W-1:0]   k_calc    = (s_denom != 0) ? (p_num_ext / s_denom) : ONE_Q16;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            vld_s2 <= 1'b0; x_pred_s2 <= 0; p_pred_s2 <= 0; innov_s2 <= 0; k_gain_s2 <= 0;
        end else if (pipe_en) begin
            vld_s2    <= vld_s1;
            x_pred_s2 <= x_pred_s1;
            p_pred_s2 <= p_pred_s1;
            innov_s2  <= z_meas_s1 - x_pred_s1;
            k_gain_s2 <= k_calc;
        end
    end

    // Stage 3: Joseph-Stabilized Posterior Update
    wire signed [2*DATA_W-1:0] k_innov_full = k_gain_s2 * innov_s2;
    wire signed [DATA_W-1:0]   k_innov_q16  = k_innov_full >>> FRAC_W;
    wire signed [DATA_W-1:0]   one_minus_k  = ONE_Q16 - k_gain_s2;
    wire signed [2*DATA_W-1:0] p_upd_full   = one_minus_k * p_pred_s2;
    wire signed [DATA_W-1:0]   p_upd_q16    = p_upd_full >>> FRAC_W;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            m_axis_tvalid <= 1'b0; x_post <= 0; p_post <= 0;
        end else if (pipe_en) begin
            m_axis_tvalid <= vld_s2;
            x_post        <= x_pred_s2 + k_innov_q16;
            p_post        <= p_upd_q16;
        end
    end
endmodule
