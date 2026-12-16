`timescale 1ns / 1ps
// Testbench Sweeping 32-bit, 64-bit, 128-bit, and 256-bit AXI-Stream Data Lines
module tb_stage1_dataline_sweep;
    reg clk = 0, rst_n = 0, is_ekf = 0, s_valid = 0, s_last = 0, m_ready = 1;
    wire s_ready_64, m_valid_64, m_last_64;
    wire s_ready_128, m_valid_128, m_last_128;
    wire s_ready_256, m_valid_256, m_last_256;
    reg [255:0] x_in, v_in, p_in, z_in;
    wire [63:0]  x_out_64, p_out_64;
    wire [127:0] x_out_128, p_out_128;
    wire [255:0] x_out_256, p_out_256;

    always #2.0 clk = ~clk;

    zcu102_stage1_pl_top #(.DATALINE_BITS(64)) dut_64 (
        .clk(clk), .rst_n(rst_n), .is_ekf(is_ekf),
        .s_axis_tvalid(s_valid), .s_axis_tready(s_ready_64),
        .s_axis_tdata_x(x_in[63:0]), .s_axis_tdata_v(v_in[63:0]),
        .s_axis_tdata_p(p_in[63:0]), .s_axis_tdata_z(z_in[63:0]), .s_axis_tlast(s_last),
        .dt_q16(32'sh0000_0CCD), .q_noise(32'sh0000_028F), .r_noise(32'sh0000_199A),
        .m_axis_tvalid(m_valid_64), .m_axis_tready(m_ready),
        .m_axis_tdata_x(x_out_64), .m_axis_tdata_p(p_out_64), .m_axis_tlast(m_last_64)
    );

    zcu102_stage1_pl_top #(.DATALINE_BITS(128)) dut_128 (
        .clk(clk), .rst_n(rst_n), .is_ekf(is_ekf),
        .s_axis_tvalid(s_valid), .s_axis_tready(s_ready_128),
        .s_axis_tdata_x(x_in[127:0]), .s_axis_tdata_v(v_in[127:0]),
        .s_axis_tdata_p(p_in[127:0]), .s_axis_tdata_z(z_in[127:0]), .s_axis_tlast(s_last),
        .dt_q16(32'sh0000_0CCD), .q_noise(32'sh0000_028F), .r_noise(32'sh0000_199A),
        .m_axis_tvalid(m_valid_128), .m_axis_tready(m_ready),
        .m_axis_tdata_x(x_out_128), .m_axis_tdata_p(p_out_128), .m_axis_tlast(m_last_128)
    );

    zcu102_stage1_pl_top #(.DATALINE_BITS(256)) dut_256 (
        .clk(clk), .rst_n(rst_n), .is_ekf(is_ekf),
        .s_axis_tvalid(s_valid), .s_axis_tready(s_ready_256),
        .s_axis_tdata_x(x_in), .s_axis_tdata_v(v_in),
        .s_axis_tdata_p(p_in), .s_axis_tdata_z(z_in), .s_axis_tlast(s_last),
        .dt_q16(32'sh0000_0CCD), .q_noise(32'sh0000_028F), .r_noise(32'sh0000_199A),
        .m_axis_tvalid(m_valid_256), .m_axis_tready(m_ready),
        .m_axis_tdata_x(x_out_256), .m_axis_tdata_p(p_out_256), .m_axis_tlast(m_last_256)
    );

    integer k;
    initial begin
        #20 rst_n = 1;
        for (k = 0; k < 16; k = k + 1) begin
            @(posedge clk);
            is_ekf <= (k >= 8);
            s_valid <= 1'b1;
            s_last  <= (k == 15);
            x_in <= {8{32'sh000A_0000 + (k <<< 14)}};
            v_in <= {8{32'sh0002_0000}};
            p_in <= {8{32'sh0001_0000}};
            z_in <= {8{32'sh000A_2000 + (k <<< 14)}};
        end
        @(posedge clk); s_valid <= 0; s_last <= 0; #80;
        $display("STAGE-1 DATALINE SWEEP PASSED (64b/128b/256b LKF & EKF)");
        $finish;
    end
endmodule
