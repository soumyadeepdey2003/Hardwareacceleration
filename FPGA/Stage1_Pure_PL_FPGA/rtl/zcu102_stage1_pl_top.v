`timescale 1ns / 1ps
// Parameterizable AXI4-Stream Data-Line Width Packer & Multi-Lane Top Module
// Supports DATALINE_BITS = 32 (1 lane), 64 (2 lanes), 128 (4 lanes), 256 (8 lanes)
module zcu102_stage1_pl_top #(
    parameter integer DATALINE_BITS = 128,
    parameter integer DATA_W        = 32,
    parameter integer FRAC_W        = 16,
    parameter integer NUM_LANES     = DATALINE_BITS / DATA_W
)(
    input  wire                        clk,
    input  wire                        rst_n,
    input  wire                        is_ekf,
    input  wire                        s_axis_tvalid,
    output wire                        s_axis_tready,
    input  wire [DATALINE_BITS-1:0]    s_axis_tdata_x,
    input  wire [DATALINE_BITS-1:0]    s_axis_tdata_v,
    input  wire [DATALINE_BITS-1:0]    s_axis_tdata_p,
    input  wire [DATALINE_BITS-1:0]    s_axis_tdata_z,
    input  wire                        s_axis_tlast,
    input  wire signed [DATA_W-1:0]    dt_q16,
    input  wire signed [DATA_W-1:0]    q_noise,
    input  wire signed [DATA_W-1:0]    r_noise,
    output wire                        m_axis_tvalid,
    input  wire                        m_axis_tready,
    output wire [DATALINE_BITS-1:0]    m_axis_tdata_x,
    output wire [DATALINE_BITS-1:0]    m_axis_tdata_p,
    output reg                         m_axis_tlast
);
    wire [NUM_LANES-1:0] lane_s_ready, lane_m_valid;
    assign s_axis_tready = &lane_s_ready;
    assign m_axis_tvalid = &lane_m_valid;

    reg tlast_s1, tlast_s2;
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            tlast_s1 <= 0; tlast_s2 <= 0; m_axis_tlast <= 0;
        end else if (m_axis_tready || !m_axis_tvalid) begin
            tlast_s1     <= s_axis_tlast && s_axis_tvalid;
            tlast_s2     <= tlast_s1;
            m_axis_tlast <= tlast_s2;
        end
    end

    genvar i;
    generate
        for (i = 0; i < NUM_LANES; i = i + 1) begin : gen_dataline_lanes
            upg_lightweight_q16_core #(.DATA_W(DATA_W), .FRAC_W(FRAC_W)) u_lane (
                .clk(clk), .rst_n(rst_n), .is_ekf(is_ekf),
                .s_axis_tvalid(s_axis_tvalid), .s_axis_tready(lane_s_ready[i]),
                .x_prior(s_axis_tdata_x[(i+1)*DATA_W-1 : i*DATA_W]),
                .v_prior(s_axis_tdata_v[(i+1)*DATA_W-1 : i*DATA_W]),
                .p_prior(s_axis_tdata_p[(i+1)*DATA_W-1 : i*DATA_W]),
                .z_meas(s_axis_tdata_z[(i+1)*DATA_W-1 : i*DATA_W]),
                .dt_q16(dt_q16), .q_noise(q_noise), .r_noise(r_noise),
                .m_axis_tvalid(lane_m_valid[i]), .m_axis_tready(m_axis_tready),
                .x_post(m_axis_tdata_x[(i+1)*DATA_W-1 : i*DATA_W]),
                .p_post(m_axis_tdata_p[(i+1)*DATA_W-1 : i*DATA_W])
            );
        end
    endgenerate
endmodule
