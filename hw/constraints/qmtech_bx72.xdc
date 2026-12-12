# Kompresja pliku bitstream
set_property BITSTREAM.GENERAL.COMPRESS TRUE [current_design]

# Zegar systemowy 50 MHz (U4)
set_property PACKAGE_PIN Y18 [get_ports sys_clk_50m]
set_property IOSTANDARD LVCMOS33 [get_ports sys_clk_50m]
create_clock -period 20.000 -name sys_clk_50m [get_ports sys_clk_50m]

# Zegar odbiorczy RGMII 125 MHz z układu PHY YT8531C-CA (Pin V19)
set_property PACKAGE_PIN V19 [get_ports rgmii_rxc]
set_property IOSTANDARD LVCMOS33 [get_ports rgmii_rxc]
create_clock -period 8.000 -name rgmii_rx_clk [get_ports rgmii_rxc]
set_property CLOCK_DEDICATED_ROUTE FALSE [get_nets -of_objects [get_ports rgmii_rxc]]

set_clock_groups -asynchronous -group [get_clocks sys_clk_50m] -group [get_clocks -include_generated_clocks rgmii_rx_clk]

# kanały analizatora do testów
set_property PACKAGE_PIN F13 [get_ports CH1]
set_property IOSTANDARD LVCMOS33 [get_ports CH1]
set_property PACKAGE_PIN E13 [get_ports CH2]
set_property IOSTANDARD LVCMOS33 [get_ports CH2]
set_property PACKAGE_PIN D14 [get_ports CH3]
set_property IOSTANDARD LVCMOS33 [get_ports CH3]
set_property PACKAGE_PIN F16 [get_ports CH4]
set_property IOSTANDARD LVCMOS33 [get_ports CH4]
set_property PACKAGE_PIN D20 [get_ports CH5]
set_property IOSTANDARD LVCMOS33 [get_ports CH5]
set_property PACKAGE_PIN A18 [get_ports CH6]
set_property IOSTANDARD LVCMOS33 [get_ports CH6]

# Sygnały sterujące i dane RGMII RX (Bank 14 - LVCMOS33)
set_property PACKAGE_PIN N15 [get_ports phy_rst_n]
set_property IOSTANDARD LVCMOS33 [get_ports phy_rst_n]

set_property PACKAGE_PIN R14 [get_ports rgmii_rx_ctl]
set_property IOSTANDARD LVCMOS33 [get_ports rgmii_rx_ctl]

set_property PACKAGE_PIN T18 [get_ports {rgmii_rxd[0]}]
set_property IOSTANDARD LVCMOS33 [get_ports {rgmii_rxd[0]}]

set_property PACKAGE_PIN R18 [get_ports {rgmii_rxd[1]}]
set_property IOSTANDARD LVCMOS33 [get_ports {rgmii_rxd[1]}]

set_property PACKAGE_PIN R16 [get_ports {rgmii_rxd[2]}]
set_property IOSTANDARD LVCMOS33 [get_ports {rgmii_rxd[2]}]

set_property PACKAGE_PIN P14 [get_ports {rgmii_rxd[3]}]
set_property IOSTANDARD LVCMOS33 [get_ports {rgmii_rxd[3]}]

# Sygnały sterujące i dane RGMII TX (Bank 14 - LVCMOS33)
set_property PACKAGE_PIN V18 [get_ports rgmii_txc]
set_property IOSTANDARD LVCMOS33 [get_ports rgmii_txc]

set_property PACKAGE_PIN P17 [get_ports rgmii_tx_ctl]
set_property IOSTANDARD LVCMOS33 [get_ports rgmii_tx_ctl]

set_property PACKAGE_PIN R17 [get_ports {rgmii_txd[0]}]
set_property IOSTANDARD LVCMOS33 [get_ports {rgmii_txd[0]}]

set_property PACKAGE_PIN N17 [get_ports {rgmii_txd[1]}]
set_property IOSTANDARD LVCMOS33 [get_ports {rgmii_txd[1]}]

set_property PACKAGE_PIN P16 [get_ports {rgmii_txd[2]}]
set_property IOSTANDARD LVCMOS33 [get_ports {rgmii_txd[2]}]

set_property PACKAGE_PIN P15 [get_ports {rgmii_txd[3]}]
set_property IOSTANDARD LVCMOS33 [get_ports {rgmii_txd[3]}]
