# Digilent Basys 3 master XDC (W5, U18, A18, U16, E19).
# UART direction: A18 is FPGA TX -> FT2232 RXD (PC receives).
set_property -dict {PACKAGE_PIN W5 IOSTANDARD LVCMOS33} [get_ports clk]
create_clock -name clk100 -period 10.000 [get_ports clk]
set_property -dict {PACKAGE_PIN U18 IOSTANDARD LVCMOS33} [get_ports btnC]
set_property -dict {PACKAGE_PIN A18 IOSTANDARD LVCMOS33} [get_ports tx]
set_property -dict {PACKAGE_PIN U16 IOSTANDARD LVCMOS33} [get_ports led_busy]
set_property -dict {PACKAGE_PIN E19 IOSTANDARD LVCMOS33} [get_ports led_done]
# Human input is synchronized; UART/LED outputs are asynchronous to their sinks.
set_false_path -from [get_ports btnC]
set_false_path -to [get_ports {tx led_busy led_done}]
