`timescale 1ns / 1ps
// 03: Dual-Port BRAM Ping-Pong State & Covariance Buffer (Zero-Stall Streaming)
module bram_pingpong_state_buf #(
    parameter integer DATA_W = 256,
    parameter integer DEPTH  = 1024,
    parameter integer ADDR_W = 10
)(
    input  wire              clk,
    input  wire              bank_swap,
    input  wire              we_a,
    input  wire [ADDR_W-1:0] addr_a,
    input  wire [DATA_W-1:0] din_a,
    input  wire [ADDR_W-1:0] addr_b,
    output reg  [DATA_W-1:0] dout_b
);
    (* ram_style = "block" *) reg [DATA_W-1:0] bank0 [0:DEPTH-1];
    (* ram_style = "block" *) reg [DATA_W-1:0] bank1 [0:DEPTH-1];

    always @(posedge clk) begin
        if (!bank_swap) begin
            if (we_a) bank0[addr_a] <= din_a;
            dout_b <= bank1[addr_b];
        end else begin
            if (we_a) bank1[addr_a] <= din_a;
            dout_b <= bank0[addr_b];
        end
    end
endmodule
