`timescale 1ns / 1ps
module zcu102_lkf_ekf_accel_top #(
    parameter integer NUM_LANES = 4,
    parameter integer DATA_W    = 32,
    parameter integer FRAC_W    = 16
)(
    input  wire                        clk,
    input  wire                        rst_n,
    input  wire                        s_axis_tvalid,
    output wire                        s_axis_tready,
    input  wire [NUM_LANES*DATA_W-1:0] x_prior_vec,
    input  wire [NUM_LANES*DATA_W-1:0] v_prior_vec,
    input  wire [NUM_LANES*DATA_W-1:0] p_prior_vec,
    input  wire [NUM_LANES*DATA_W-1:0] z_meas_vec,
    input  wire signed [DATA_W-1:0]    dt_q16,
    input  wire signed [DATA_W-1:0]    q_noise,
    input  wire signed [DATA_W-1:0]    r_noise,
    output wire                        m_axis_tvalid,
    input  wire                        m_axis_tready,
    output wire [NUM_LANES*DATA_W-1:0] x_post_vec,
    output wire [NUM_LANES*DATA_W-1:0] p_post_vec
);
    wire [NUM_LANES-1:0] lane_s_ready, lane_m_valid;
    assign s_axis_tready = &lane_s_ready;
    assign m_axis_tvalid = &lane_m_valid;

    genvar i;
    generate
        for (i = 0; i < NUM_LANES; i = i + 1) begin : gen_kf_lanes
            lightweight_kf_core #(.DATA_W(DATA_W), .FRAC_W(FRAC_W)) u_kf_lane (
                .clk(clk), .rst_n(rst_n),
                .s_axis_tvalid(s_axis_tvalid), .s_axis_tready(lane_s_ready[i]),
                .x_prior(x_prior_vec[(i+1)*DATA_W-1 : i*DATA_W]),
                .v_prior(v_prior_vec[(i+1)*DATA_W-1 : i*DATA_W]),
                .p_prior(p_prior_vec[(i+1)*DATA_W-1 : i*DATA_W]),
                .z_meas(z_meas_vec[(i+1)*DATA_W-1 : i*DATA_W]),
                .dt_q16(dt_q16), .q_noise(q_noise), .r_noise(r_noise),
                .m_axis_tvalid(lane_m_valid[i]), .m_axis_tready(m_axis_tready),
                .x_post(x_post_vec[(i+1)*DATA_W-1 : i*DATA_W]),
                .p_post(p_post_vec[(i+1)*DATA_W-1 : i*DATA_W])
            );
        end
    endgenerate
endmodule
