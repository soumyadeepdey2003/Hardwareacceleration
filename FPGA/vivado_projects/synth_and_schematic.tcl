set script_dir [file dirname [file normalize [info script]]]
set fpga_dir   [file normalize "$script_dir/.."]
set proj_dir   "$fpga_dir/vivado_projects/zcu102_kf_rtl"
set rtl_dir    "$fpga_dir/Stage1_Pure_PL_FPGA/rtl"
set sch_dir    "$fpga_dir/Stage1_Pure_PL_FPGA/schematics"
set rpt_dir    "$fpga_dir/FPGA_result/reports"

file mkdir $sch_dir
file mkdir $rpt_dir

create_project -force zcu102_kf_rtl $proj_dir -part xczu9eg-ffvb1156-2-e
add_files [glob "$rtl_dir/*.v"]
set_property top zcu102_pl_accel_top [current_fileset]

synth_design -rtl -name rtl_1
write_schematic -format pdf -orientation landscape -force "$sch_dir/zcu102_stage1_rtl_schematic.pdf"

create_clock -period 4.000 -name clk [get_ports clk]
synth_design -top zcu102_pl_accel_top -part xczu9eg-ffvb1156-2-e -mode out_of_context
report_utilization -file "$rpt_dir/zcu102_pl_utilization.rpt"
report_timing_summary -file "$rpt_dir/zcu102_pl_timing.rpt"
report_power -file "$rpt_dir/zcu102_pl_power.rpt"
