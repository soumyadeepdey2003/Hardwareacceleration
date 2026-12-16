set proj_dir "$::env(HOME)/Desktop/Hardwareacceleration/FPGA/vivado_projects/zcu102_kf_rtl"
set rtl_dir  "$::env(HOME)/Desktop/Hardwareacceleration/FPGA/Stage1_Pure_PL_FPGA/rtl"
set sch_dir  "$::env(HOME)/Desktop/Hardwareacceleration/FPGA/Stage1_Pure_PL_FPGA/schematics"
set rpt_dir  "$::env(HOME)/Desktop/Hardwareacceleration/FPGA/FPGA_result/reports"

create_project -force zcu102_kf_rtl $proj_dir -part xczu9eg-ffvb1156-2-e
add_files [list "$rtl_dir/orig_fp32_kf_core.v" "$rtl_dir/upg_lightweight_q16_core.v" "$rtl_dir/zcu102_stage1_pl_top.v"]
set_property top zcu102_stage1_pl_top [current_fileset]

synth_design -rtl -name rtl_1
write_schematic -format pdf -orientation landscape -force "$sch_dir/zcu102_stage1_rtl_schematic.pdf"

create_clock -period 4.000 -name clk [get_ports clk]
synth_design -top zcu102_stage1_pl_top -part xczu9eg-ffvb1156-2-e -mode out_of_context

report_utilization -file "$rpt_dir/zcu102_pl_utilization.rpt"
report_timing_summary -file "$rpt_dir/zcu102_pl_timing.rpt"
report_power -file "$rpt_dir/zcu102_pl_power.rpt"
