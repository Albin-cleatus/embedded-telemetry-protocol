set bitfile build/basys3/telemetry_uart_peer.bit
if {![file isfile $bitfile]} { error "Build a fresh bitstream first" }
open_hw_manager
connect_hw_server
open_hw_target
set devices [get_hw_devices xc7a35t*]
if {[llength $devices] != 1} { error "Expected exactly one XC7A35T device" }
set dev [lindex $devices 0]
current_hw_device $dev
set_property PROGRAM.FILE [file normalize $bitfile] $dev
program_hw_devices $dev
close_hw_manager
