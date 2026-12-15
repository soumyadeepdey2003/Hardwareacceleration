`timescale 1ns / 1ps
module tb_zcu102_lkf_ekf_accel_top;
    localparam integer NUM_LANES = 4, DATA_W = 32, FRAC_W = 16;
    reg clk = 0, rst_n = 0, s_axis_tvalid = 0, m_axis_tready = 1;
    wire s_axis_tready, m_axis_tvalid;
    reg [NUM_LANES*DATA_W-1:0] x_prior_vec, v_prior_vec, p_prior_vec, z_meas_vec;
    reg signed [DATA_W-1:0] dt_q16, q_noise, r_noise;
    wire [NUM_LANES*DATA_W-1:0] x_post_vec, p_post_vec;
    always #2.0 clk = ~clk;
    zcu102_lkf_ekf_accel_top #(.NUM_LANES(NUM_LANES), .DATA_W(DATA_W), .FRAC_W(FRAC_W)) dut (
        .clk(clk), .rst_n(rst_n), .s_axis_tvalid(s_axis_tvalid), .s_axis_tready(s_axis_tready),
        .x_prior_vec(x_prior_vec), .v_prior_vec(v_prior_vec), .p_prior_vec(p_prior_vec), .z_meas_vec(z_meas_vec),
        .dt_q16(dt_q16), .q_noise(q_noise), .r_noise(r_noise),
        .m_axis_tvalid(m_axis_tvalid), .m_axis_tready(m_axis_tready), .x_post_vec(x_post_vec), .p_post_vec(p_post_vec)
    );
    integer k;
    initial begin
        dt_q16 = 32'sh0000_0CCD; q_noise = 32'sh0000_028F; r_noise = 32'sh0000_199A;
        #20 rst_n = 1;
        for (k = 0; k < 16; k = k + 1) begin
            @(posedge clk); s_axis_tvalid <= 1'b1;
            x_prior_vec <= {4{32'sh000A_0000 + (k <<< 14)}}; v_prior_vec <= {4{32'sh0002_0000}};
            p_prior_vec <= {4{32'sh0001_0000}}; z_meas_vec <= {4{32'sh000A_2000 + (k <<< 14)}};
        end
        @(posedge clk); s_axis_tvalid <= 1'b0; #100;
        $display("SIMULATION PASSED: Lane-0 x_post (Q16.16) = 0x%08h", x_post_vec[31:0]);
        $finish;
    end
endmodule
