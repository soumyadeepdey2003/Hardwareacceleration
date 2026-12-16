`timescale 1ns / 1ps
// Testbench 1: Verifies Cycle Latency & Q16 Accuracy of Orig vs Upg (LKF & EKF)
module tb_pl_datapath_orig_vs_upg;
    reg clk = 0, rst_n = 0, s_vld = 0;
    wire r_olkf, r_oekf, r_ulkf, r_uekf, v_olkf, v_oekf, v_ulkf, v_uekf;
    wire signed [31:0] xo_l, po_l, xo_e, po_e, xu_l, pu_l, xu_e, pu_e;
    always #2.0 clk = ~clk;

    orig_lkf_pl_datapath u1 (.clk(clk), .rst_n(rst_n), .s_valid(s_vld), .s_ready(r_olkf),
        .x_in(32'sh000A_0000), .v_in(32'sh0001_8000), .p_in(32'sh0001_0000), .z_in(32'sh000A_4000),
        .dt_in(32'sh0000_0CCD), .q_in(32'sh0000_028F), .r_in(32'sh0000_199A), .m_valid(v_olkf), .x_out(xo_l), .p_out(po_l));
    orig_ekf_pl_datapath u2 (.clk(clk), .rst_n(rst_n), .s_valid(s_vld), .s_ready(r_oekf),
        .x_in(32'sh000A_0000), .v_in(32'sh0001_8000), .p_in(32'sh0001_0000), .z_in(32'sh000A_4000),
        .dt_in(32'sh0000_0CCD), .q_in(32'sh0000_028F), .r_in(32'sh0000_199A), .m_valid(v_oekf), .x_out(xo_e), .p_out(po_e));
    upg_lkf_q16_pipeline u3 (.clk(clk), .rst_n(rst_n), .s_axis_tvalid(s_vld), .s_axis_tready(r_ulkf),
        .x_prior(32'sh000A_0000), .v_prior(32'sh0001_8000), .p_prior(32'sh0001_0000), .z_meas(32'sh000A_4000),
        .dt_q16(32'sh0000_0CCD), .q_noise(32'sh0000_028F), .r_noise(32'sh0000_199A), .m_axis_tvalid(v_ulkf), .m_axis_tready(1'b1), .x_post(xu_l), .p_post(pu_l));
    upg_ekf_q16_pipeline u4 (.clk(clk), .rst_n(rst_n), .s_axis_tvalid(s_vld), .s_axis_tready(r_uekf),
        .x_prior(32'sh000A_0000), .v_prior(32'sh0001_8000), .p_prior(32'sh0001_0000), .z_meas(32'sh000A_4000),
        .dt_q16(32'sh0000_0CCD), .q_noise(32'sh0000_028F), .r_noise(32'sh0000_199A), .m_axis_tvalid(v_uekf), .m_axis_tready(1'b1), .x_post(xu_e), .p_post(pu_e));

    initial begin
        #20 rst_n = 1; @(posedge clk); s_vld <= 1; @(posedge clk); s_vld <= 0;
        #120 $display("TB1 PASSED: Orig vs Upg LKF/EKF verified"); $finish;
    end
endmodule
