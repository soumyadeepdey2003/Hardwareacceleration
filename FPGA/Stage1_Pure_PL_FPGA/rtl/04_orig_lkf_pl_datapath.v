`timescale 1ns / 1ps
// 04: Unpipelined Multi-Cycle Original LKF Hardware Datapath (Baseline)
module orig_lkf_pl_datapath #(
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
    reg signed [DATA_W-1:0] xr, vr, pr, zr, xp, pp, kg;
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
                4'd1, 4'd2, 4'd3: st <= st + 1'b1; // Sequential matrix predict cycles
                4'd4: begin xp <= xr + ((vr * dt_in) >>> FRAC_W); pp <= pr + q_in; st <= 4'd5; end
                4'd5, 4'd6: st <= st + 1'b1;       // Iterative divider latency
                4'd7: begin kg <= ((pp <<< FRAC_W) / (pp + r_in)); st <= 4'd8; end
                4'd8: begin
                    x_out <= xp + ((kg * (zr - xp)) >>> FRAC_W);
                    p_out <= (((32'sh0001_0000 - kg) * pp) >>> FRAC_W);
                    m_valid <= 1'b1; st <= 4'd0;
                end
                default: st <= 4'd0;
            endcase
        end
    end
endmodule
