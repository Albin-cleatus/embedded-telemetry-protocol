# Run from repository root with Vivado; no vendor IP or external memory required.
set output build/basys3
file mkdir $output
set bitfile $output/telemetry_uart_peer.bit
file delete -force $bitfile
read_verilog {fpga/basys3/telemetry_rom.v fpga/basys3/telemetry_uart_peer.v}
read_xdc fpga/basys3/basys3.xdc
synth_design -top telemetry_uart_peer -part xc7a35tcpg236-1
opt_design
place_design
route_design
report_utilization -file $output/utilization.rpt
report_timing_summary -file $output/timing.rpt
report_drc -file $output/drc.rpt
foreach type {max min} {
    set paths [get_timing_paths -max_paths 1 -delay_type $type]
    if {[llength $paths] == 0} { error "No $type timing paths" }
    set slack [get_property SLACK [lindex $paths 0]]
    if {$slack < 0} { error "Timing failed ($type): $slack ns" }
}
write_bitstream -force $bitfile
