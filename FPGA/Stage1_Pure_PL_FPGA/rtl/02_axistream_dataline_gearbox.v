`timescale 1ns / 1ps
// 02: AXI4-Stream Multi-Width Data-Line Gearbox (32b, 64b, 128b, 256b)
module axistream_dataline_gearbox #(
    parameter integer MAX_BUS_W = 256,
    parameter integer LANE_W    = 32
)(
    input  wire                  clk,
    input  wire                  rst_n,
    input  wire [1:0]            dataline_sel, // 00:32b(1), 01:64b(2), 10:128b(4), 11:256b(8)
    input  wire                  s_axis_tvalid,
    output wire                  s_axis_tready,
    input  wire [MAX_BUS_W-1:0]  s_axis_tdata,
    input  wire                  s_axis_tlast,
    output reg                   m_axis_tvalid,
    input  wire                  m_axis_tready,
    output reg  [MAX_BUS_W-1:0]  m_axis_tdata,
    output reg  [7:0]            active_lane_mask,
    output reg                   m_axis_tlast
);
    assign s_axis_tready = m_axis_tready || !m_axis_tvalid;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            m_axis_tvalid <= 0; m_axis_tdata <= 0; active_lane_mask <= 8'h0F; m_axis_tlast <= 0;
        end else if (s_axis_tready) begin
            m_axis_tvalid <= s_axis_tvalid;
            m_axis_tlast  <= s_axis_tlast;
            case (dataline_sel)
                2'b00: begin active_lane_mask <= 8'b0000_0001; m_axis_tdata <= {224'd0, s_axis_tdata[31:0]}; end
                2'b01: begin active_lane_mask <= 8'b0000_0011; m_axis_tdata <= {192'd0, s_axis_tdata[63:0]}; end
                2'b10: begin active_lane_mask <= 8'b0000_1111; m_axis_tdata <= {128'd0, s_axis_tdata[127:0]}; end
                2'b11: begin active_lane_mask <= 8'b1111_1111; m_axis_tdata <= s_axis_tdata; end
            endcase
        end
    end
endmodule
