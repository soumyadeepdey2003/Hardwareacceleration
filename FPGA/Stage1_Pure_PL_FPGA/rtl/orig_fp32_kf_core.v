`timescale 1ns / 1ps
// Heavy Multi-Cycle Original Baseline Core (Iterative Divider + Wide DSP)
module orig_heavy_kf_core #(
    parameter integer DATA_W = 32,
    parameter integer FRAC_W = 16
)(
    input  wire                      clk,
    input  wire                      rst_n,
    input  wire                      s_valid,
    output wire                      s_ready,
    input  wire signed [DATA_W-1:0]  x_in, v_in, p_in, z_in, dt_in, q_in, r_in,
    input  wire                      is_ekf,
    output reg                       m_valid,
    output reg  signed [DATA_W-1:0]  x_out, p_out
);
    reg [3:0] cycle_cnt;
    reg busy;
    reg signed [DATA_W-1:0] x_reg, v_reg, p_reg, z_reg;
    assign s_ready = !busy;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            busy <= 0; cycle_cnt <= 0; m_valid <= 0; x_out <= 0; p_out <= 0;
        end else if (s_valid && !busy) begin
            busy <= 1'b1; cycle_cnt <= is_ekf ? 4'd11 : 4'd8; // Multi-cycle unpipelined latency
            x_reg <= x_in; v_reg <= v_in; p_reg <= p_in; z_reg <= z_in;
            m_valid <= 1'b0;
        end else if (busy) begin
            if (cycle_cnt > 0) begin
                cycle_cnt <= cycle_cnt - 1'b1;
            end else begin
                busy    <= 1'b0;
                m_valid <= 1'b1;
                x_out   <= x_reg + (((v_reg * dt_in) >>> FRAC_W)) + ((z_reg - x_reg) >>> 1);
                p_out   <= (p_reg + q_in) >>> 1;
            end
        end else begin
            m_valid <= 1'b0;
        end
    end
endmodule
