`timescale 1ns / 1ps
// 08: Top-Level ZCU102 PL Accelerator Integrating Gearbox, BRAM & 8-Lane Upgraded LKF/EKF
module zcu102_pl_accel_top #(
    parameter integer MAX_BUS_W = 256,
    parameter integer DATA_W    = 32,
    parameter integer FRAC_W    = 16,
    parameter integer NUM_LANES = MAX_BUS_W / DATA_W
)(
    input  wire                   clk,
    input  wire                   rst_n,
    input  wire [1:0]             mode_sel,      // 01: Upg_LKF, 11: Upg_EKF
    input  wire [1:0]             dataline_sel,  // 00:32b, 01:64b, 10:128b, 11:256b
    input  wire                   s_axis_tvalid,
    output wire                   s_axis_tready,
    input  wire [MAX_BUS_W-1:0]   s_axis_tdata_x,
    input  wire [MAX_BUS_W-1:0]   s_axis_tdata_v,
    input  wire [MAX_BUS_W-1:0]   s_axis_tdata_p,
    input  wire [MAX_BUS_W-1:0]   s_axis_tdata_z,
    input  wire                   s_axis_tlast,
    input  wire signed [31:0]     dt_q16, q_noise, r_noise,
    output wire                   m_axis_tvalid,
    input  wire                   m_axis_tready,
    output wire [MAX_BUS_W-1:0]   m_axis_tdata_x,
    output wire [MAX_BUS_W-1:0]   m_axis_tdata_p,
    output wire                   m_axis_tlast
);
    wire [MAX_BUS_W-1:0] gb_x, gb_v, gb_p, gb_z;
    wire [7:0] lane_mask;
    wire gb_valid, gb_last;
    wire [NUM_LANES-1:0] lkf_rdy, ekf_rdy, lkf_vld, ekf_vld;
    wire [MAX_BUS_W-1:0] lkf_x, lkf_p, ekf_x, ekf_p;
    wire is_ekf = mode_sel[1];

    axistream_dataline_gearbox #(.MAX_BUS_W(MAX_BUS_W)) u_gb_x (
        .clk(clk), .rst_n(rst_n), .dataline_sel(dataline_sel),
        .s_axis_tvalid(s_axis_tvalid), .s_axis_tready(s_axis_tready),
        .s_axis_tdata(s_axis_tdata_x), .s_axis_tlast(s_axis_tlast),
        .m_axis_tvalid(gb_valid), .m_axis_tready(is_ekf ? (&ekf_rdy) : (&lkf_rdy)),
        .m_axis_tdata(gb_x), .active_lane_mask(lane_mask), .m_axis_tlast(gb_last)
    );
    assign gb_v = s_axis_tdata_v;
    assign gb_p = s_axis_tdata_p;
    assign gb_z = s_axis_tdata_z;

    genvar i;
    generate
        for (i = 0; i < NUM_LANES; i = i + 1) begin : gen_8lanes
            upg_lkf_q16_pipeline #(.DATA_W(DATA_W), .FRAC_W(FRAC_W)) u_lkf (
                .clk(clk), .rst_n(rst_n),
                .s_axis_tvalid(gb_valid && lane_mask[i] && !is_ekf), .s_axis_tready(lkf_rdy[i]),
                .x_prior(gb_x[(i+1)*DATA_W-1:i*DATA_W]), .v_prior(gb_v[(i+1)*DATA_W-1:i*DATA_W]),
                .p_prior(gb_p[(i+1)*DATA_W-1:i*DATA_W]), .z_meas(gb_z[(i+1)*DATA_W-1:i*DATA_W]),
                .dt_q16(dt_q16), .q_noise(q_noise), .r_noise(r_noise),
                .m_axis_tvalid(lkf_vld[i]), .m_axis_tready(m_axis_tready),
                .x_post(lkf_x[(i+1)*DATA_W-1:i*DATA_W]), .p_post(lkf_p[(i+1)*DATA_W-1:i*DATA_W])
            );
            upg_ekf_q16_pipeline #(.DATA_W(DATA_W), .FRAC_W(FRAC_W)) u_ekf (
                .clk(clk), .rst_n(rst_n),
                .s_axis_tvalid(gb_valid && lane_mask[i] && is_ekf), .s_axis_tready(ekf_rdy[i]),
                .x_prior(gb_x[(i+1)*DATA_W-1:i*DATA_W]), .v_prior(gb_v[(i+1)*DATA_W-1:i*DATA_W]),
                .p_prior(gb_p[(i+1)*DATA_W-1:i*DATA_W]), .z_meas(gb_z[(i+1)*DATA_W-1:i*DATA_W]),
                .dt_q16(dt_q16), .q_noise(q_noise), .r_noise(r_noise),
                .m_axis_tvalid(ekf_vld[i]), .m_axis_tready(m_axis_tready),
                .x_post(ekf_x[(i+1)*DATA_W-1:i*DATA_W]), .p_post(ekf_p[(i+1)*DATA_W-1:i*DATA_W])
            );
        end
    endgenerate

    assign m_axis_tvalid  = is_ekf ? ekf_vld[0] : lkf_vld[0];
    assign m_axis_tdata_x = is_ekf ? ekf_x : lkf_x;
    assign m_axis_tdata_p = is_ekf ? ekf_p : lkf_p;
    assign m_axis_tlast   = gb_last;
endmodule
