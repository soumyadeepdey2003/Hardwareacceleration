`timescale 1ns / 1ps
// 05: Unpipelined Multi-Cycle Original EKF Hardware Datapath (Baseline)
module orig_ekf_pl_datapath #(
    parameter integer DATA_W = 32,
    parameter integer FRAC_W = 16
)(
    input  wire                      clk,
    input  wire                      rst_n,
    input  wire                      s_valid,
    output wire                      s_ready,
    input  wire signed [DATA_W-1:0]  x_in, v_in, p_in, z_in, dt_in, q_in, r_in,
    output reg                       m_valid,
    output reg  signed [DATA_W-1:0]  x_out, p_out
);
    reg [3:0] st;
    reg signed [DATA_W-1:0] xr, vr, pr, zr, xp, jac, pp, kg;
    assign s_ready = (st == 4'd0);

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            st <= 0; m_valid <= 0; x_out <= 0; p_out <= 0;
        end else begin
            case (st)
                4'd0: begin
                    m_valid <= 0;
                    if (s_valid) begin xr <= x_in; vr <= v_in; pr <= p_in; zr <= z_in; st <= 4'd1; end
                end
                4'd1, 4'd2, 4'd3, 4'd4, 4'd5: st <= st + 1'b1; // Nonlinear Jacobian + Taylor expansion cycles
                4'd6: begin
                    xp  <= xr + ((vr * dt_in) >>> FRAC_W) - ((xr * xr) >>> (FRAC_W + 4));
                    jac <= 32'sh0001_0000 - (xr >>> 3);
                    st  <= 4'd7;
                end
                4'd7: begin pp <= (((jac * pr) >>> FRAC_W) * jac >>> FRAC_W) + q_in; st <= 4'd8; end
                4'd8, 4'd9, 4'd10: st <= st + 1'b1; // Iterative matrix inversion cycles
                4'd11: begin kg <= ((pp <<< FRAC_W) / (pp + r_in)); st <= 4'd12; end
                4'd12: begin
                    x_out <= xp + ((kg * (zr - xp)) >>> FRAC_W);
                    p_out <= (((32'sh0001_0000 - kg) * pp) >>> FRAC_W);
                    m_valid <= 1'b1; st <= 4'd0;
                end
                default: st <= 4'd0;
            endcase
        end
    end
endmodule
