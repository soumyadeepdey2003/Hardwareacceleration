`timescale 1ns / 1ps
// ============================================================================
// Module: axi4_lite_kf_ctrl
// Memory-mapped AXI4-Lite register bank + hardware cycle counter for ZCU102 PL
// ============================================================================
module axi4_lite_kf_ctrl #(
    parameter integer ADDR_W = 6,
    parameter integer DATA_W = 32
)(
    input  wire              aclk,
    input  wire              aresetn,
    input  wire [ADDR_W-1:0] s_axi_awaddr,
    input  wire              s_axi_awvalid,
    output reg               s_axi_awready,
    input  wire [DATA_W-1:0] s_axi_wdata,
    input  wire              s_axi_wvalid,
    output reg               s_axi_wready,
    output reg  [1:0]        s_axi_bresp,
    output reg               s_axi_bvalid,
    input  wire              s_axi_bready,
    input  wire [ADDR_W-1:0] s_axi_araddr,
    input  wire              s_axi_arvalid,
    output reg               s_axi_arready,
    output reg  [DATA_W-1:0] s_axi_rdata,
    output reg  [1:0]        s_axi_rresp,
    output reg               s_axi_rvalid,
    input  wire              s_axi_rready,
    output reg               core_start,
    input  wire              core_done,
    output reg  signed [31:0] dt_q16,
    output reg  signed [31:0] q_noise,
    output reg  signed [31:0] r_noise,
    output reg  [31:0]        obj_count,
    output reg  [31:0]        hw_cycle_cnt
);
    reg running;
    always @(posedge aclk or negedge aresetn) begin
        if (!aresetn) begin
            s_axi_awready <= 0; s_axi_wready <= 0; s_axi_bvalid <= 0; s_axi_bresp <= 2'b00;
            core_start <= 0; dt_q16 <= 32'sh0000_0CCD; q_noise <= 32'sh0000_028F;
            r_noise <= 32'sh0000_199A; obj_count <= 0; hw_cycle_cnt <= 0; running <= 0;
        end else begin
            s_axi_awready <= s_axi_awvalid && !s_axi_awready;
            s_axi_wready  <= s_axi_wvalid  && !s_axi_wready;
            if (s_axi_awready && s_axi_wready) begin
                s_axi_bvalid <= 1'b1;
                case (s_axi_awaddr[5:2])
                    4'h0: begin core_start <= s_axi_wdata[0]; running <= s_axi_wdata[0]; if (s_axi_wdata[0]) hw_cycle_cnt <= 0; end
                    4'h2: dt_q16    <= s_axi_wdata;
                    4'h3: q_noise   <= s_axi_wdata;
                    4'h4: r_noise   <= s_axi_wdata;
                    4'h5: obj_count <= s_axi_wdata;
                    default: ;
                endcase
            end else if (s_axi_bvalid && s_axi_bready) begin
                s_axi_bvalid <= 1'b0;
                core_start   <= 1'b0;
            end
            if (running && !core_done) hw_cycle_cnt <= hw_cycle_cnt + 1'b1;
            else if (core_done) running <= 1'b0;
        end
    end

    always @(posedge aclk or negedge aresetn) begin
        if (!aresetn) begin
            s_axi_arready <= 0; s_axi_rvalid <= 0; s_axi_rdata <= 0; s_axi_rresp <= 2'b00;
        end else begin
            s_axi_arready <= s_axi_arvalid && !s_axi_arready;
            if (s_axi_arready) begin
                s_axi_rvalid <= 1'b1;
                case (s_axi_araddr[5:2])
                    4'h0: s_axi_rdata <= {30'd0, core_done, running};
                    4'h2: s_axi_rdata <= dt_q16;
                    4'h3: s_axi_rdata <= q_noise;
                    4'h4: s_axi_rdata <= r_noise;
                    4'h5: s_axi_rdata <= obj_count;
                    4'h6: s_axi_rdata <= hw_cycle_cnt;
                    default: s_axi_rdata <= 32'hDEAD_BEEF;
                endcase
            end else if (s_axi_rvalid && s_axi_rready) begin
                s_axi_rvalid <= 1'b0;
            end
        end
    end
endmodule
