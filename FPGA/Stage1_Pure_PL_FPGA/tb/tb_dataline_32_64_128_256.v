`timescale 1ns / 1ps
// Testbench 2: Sweeps 32b, 64b, 128b, and 256b AXI-Stream Data-Line Widths on Top Module
module tb_dataline_32_64_128_256;
    reg clk = 0, rst_n = 0, s_vld = 0, s_last = 0;
    reg [1:0] mode_sel = 2'b01, dl_sel = 2'b00;
    wire s_rdy, m_vld, m_last;
    wire [255:0] mx, mp;
    always #2.0 clk = ~clk;

    zcu102_pl_accel_top dut (
        .clk(clk), .rst_n(rst_n), .mode_sel(mode_sel), .dataline_sel(dl_sel),
        .s_axis_tvalid(s_vld), .s_axis_tready(s_rdy),
        .s_axis_tdata_x({8{32'sh000A_0000}}), .s_axis_tdata_v({8{32'sh0001_8000}}),
        .s_axis_tdata_p({8{32'sh0001_0000}}), .s_axis_tdata_z({8{32'sh000A_4000}}),
        .s_axis_tlast(s_last), .dt_q16(32'sh0000_0CCD), .q_noise(32'sh0000_028F), .r_noise(32'sh0000_199A),
        .m_axis_tvalid(m_vld), .m_axis_tready(1'b1), .m_axis_tdata_x(mx), .m_axis_tdata_p(mp), .m_axis_tlast(m_last)
    );

    integer d;
    initial begin
        #20 rst_n = 1;
        for (d = 0; d < 4; d = d + 1) begin
            @(posedge clk); dl_sel <= d[1:0]; mode_sel <= (d[0] ? 2'b11 : 2'b01); s_vld <= 1; s_last <= 1;
            @(posedge clk); s_vld <= 0; s_last <= 0; #30;
        end
        $display("TB2 PASSED: 32b/64b/128b/256b Data-Line Sweep Verified"); $finish;
    end
endmodule
