`timescale 1ns / 1ps
// 07: Upgraded Lightweight 4-Stage Pipelined Q16.16 EKF Core (II = 1 cycle/lane)
module upg_ekf_q16_pipeline #(
    parameter integer DATA_W = 32,
    parameter integer FRAC_W = 16
)(
    input  wire                      clk,
    input  wire                      rst_n,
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

    // Stage 1: Linear Motion + Shift-Add Quadratic Nonlinear Term
    reg v1; reg signed [DATA_W-1:0] x1, jac1, p1, z1, r1;
    wire signed [DATA_W-1:0] x_lin = x_prior + ((v_prior * dt_q16) >>> FRAC_W);
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin v1 <= 0; x1 <= 0; jac1 <= ONE_Q16; p1 <= 0; z1 <= 0; r1 <= 0; end
        else if (pipe_en) begin
            v1   <= s_axis_tvalid;
            x1   <= x_lin - ((x_lin * x_lin) >>> (FRAC_W + 4));
            jac1 <= ONE_Q16 - (x_lin >>> 3);
            p1   <= p_prior; z1 <= z_meas; r1 <= r_noise;
        end
    end

    // Stage 2: Fast Jacobian Covariance Propagation F*P*F^T + Q
    reg v2; reg signed [DATA_W-1:0] x2, p2, z2, r2;
    wire signed [DATA_W-1:0] fp = (jac1 * p1) >>> FRAC_W;
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin v2 <= 0; x2 <= 0; p2 <= 0; z2 <= 0; r2 <= 0; end
        else if (pipe_en) begin
            v2 <= v1; x2 <= x1; z2 <= z1; r2 <= r1;
            p2 <= ((fp * jac1) >>> FRAC_W) + q_noise;
        end
    end

    // Stage 3: Innovation & Kalman Gain
    reg v3; reg signed [DATA_W-1:0] x3, p3, inn3, k3;
    wire signed [DATA_W-1:0] den = p2 + r2;
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin v3 <= 0; x3 <= 0; p3 <= 0; inn3 <= 0; k3 <= 0; end
        else if (pipe_en) begin
            v3 <= v2; x3 <= x2; p3 <= p2; inn3 <= z2 - x2;
            k3 <= (den != 0) ? (({{DATA_W{p2[DATA_W-1]}}, p2} <<< FRAC_W) / den) : ONE_Q16;
        end
    end

    // Stage 4: Posterior State & Covariance Update
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin m_axis_tvalid <= 0; x_post <= 0; p_post <= 0; end
        else if (pipe_en) begin
            m_axis_tvalid <= v3;
            x_post <= x3 + ((k3 * inn3) >>> FRAC_W);
            p_post <= ((ONE_Q16 - k3) * p3) >>> FRAC_W;
        end
    end
endmodule
