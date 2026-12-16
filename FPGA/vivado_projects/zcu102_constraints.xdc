# AMD Zynq UltraScale+ ZCU102 (xczu9eg-ffvb1156-2-e) Timing Constraints
create_clock -period 4.000 -name pl_clk0 [get_ports clk]
set_input_delay  -clock pl_clk0 0.800 [all_inputs]
set_output_delay -clock pl_clk0 0.800 [all_outputs]
