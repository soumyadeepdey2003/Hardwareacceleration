`timescale 1ns / 1ps
// 06: Upgraded Lightweight 3-Stage Pipelined Q16.16 LKF Core (II = 1 cycle/lane)
module upg_lkf_q16_pipeline #(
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

    reg v1; reg signed [DATA_W-1:0] x1, p1, z1, r1;
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin v1 <= 0; x1 <= 0; p1 <= 0; z1 <= 0; r1 <= 0; end
        else if (pipe_en) begin
            v1 <= s_axis_tvalid;
            x1 <= x_prior + ((v_prior * dt_q16) >>> FRAC_W);
            p1 <= p_prior + q_noise;
            z1 <= z_meas; r1 <= r_noise;
        end
    end

    reg v2; reg signed [DATA_W-1:0] x2, p2, inn2, k2;
    wire signed [DATA_W-1:0] den = p1 + r1;
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin v2 <= 0; x2 <= 0; p2 <= 0; inn2 <= 0; k2 <= 0; end
        else if (pipe_en) begin
            v2 <= v1; x2 <= x1; p2 <= p1; inn2 <= z1 - x1;
            k2 <= (den != 0) ? (({{DATA_W{p1[DATA_W-1]}}, p1} <<< FRAC_W) / den) : ONE_Q16;
        end
    end

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin m_axis_tvalid <= 0; x_post <= 0; p_post <= 0; end
        else if (pipe_en) begin
            m_axis_tvalid <= v2;
            x_post <= x2 + ((k2 * inn2) >>> FRAC_W);
            p_post <= ((ONE_Q16 - k2) * p2) >>> FRAC_W;
        end
    end
endmodule
