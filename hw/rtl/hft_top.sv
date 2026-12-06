`timescale 1ns / 1ps

module hft_top (
  input  logic       sys_clk_50m,   // Pin Y18 (50 MHz)
  output logic       phy_rst_n,     // Pin N15 (Reset PHY YT8531C)

  input  logic       rgmii_rxc,     // Pin V19 (125 MHz RX_CLK)
  input  logic       rgmii_rx_ctl,  // Pin R14 (RX_DV)
  input  logic [3:0] rgmii_rxd,     // Pins: P14, R16, R18, T18

  output logic rgmii_txc, // Pin V18 (125MHz TX_CLK)
  output logic rgmii_tx_ctl, // Pin P17 (TX_DV)
  output logic [3:0] rgmii_txd, // Pins: R17, N17, P16, P15

  output logic CH1,
  output logic CH2,
  output logic CH3,
  output logic CH4,
  output logic CH5
);

  // Wake up the PHY YT8531C-CA after it gets power (~20 ms)
  logic [19:0] rst_cnt = '0;
  always_ff @(posedge sys_clk_50m) begin
    if (rst_cnt != 20'hFFFFF) begin
      rst_cnt   <= rst_cnt + 1'b1;
      phy_rst_n <= 1'b0;
    end else begin
      phy_rst_n <= 1'b1;
    end
  end

  logic       aclk;
  
  logic [7:0] rx_data;
  logic       rx_valid;
  logic       rx_last;

  logic [7:0] tx_data;
  logic tx_valid;
  logic tx_last;
  logic tx_ready;

  eth_mac_rx u_eth_mac_rx (
    .rgmii_rxc   (rgmii_rxc),
    .rgmii_rx_ctl(rgmii_rx_ctl),
    .rgmii_rxd   (rgmii_rxd),
    .aclk        (aclk),
    .t_valid     (rx_valid),
    .t_data      (rx_data),
    .t_last      (rx_last),
    .areset_n    (phy_rst_n)
  );

  localparam [4:0] TX_TEST_DATA_LENGTH = 21;
  localparam [7:0] TX_TEST_DATA [0:TX_TEST_DATA_LENGTH - 1'b1] = {
    // verilog_format: off
    8'hFF, 8'hFF, 8'hFF, 8'hFF, 8'hFF, 8'hFF, // Destination MAC
    8'h02, 8'h00, 8'h00, 8'h00, 8'h00, 8'h01, // Source MAC
    8'h88, 8'hB5, // EtherType (Experimental EtherType 1)
    8'h48, 8'h45, 8'h4C, 8'h4C, 8'h4F, 8'h3B, 8'h29 // Payload: HELLO;)
    // verilog_format: on
  };

  logic tx_active = 0;
  logic [$clog2(TX_TEST_DATA_LENGTH):0] tx_count = '0;
  
  always_comb begin
    
  end
  
  always_ff @(posedge aclk) begin
    if(rx_last || tx_active) begin
      tx_valid <= 1;
      tx_active <= 1;
      tx_data <= TX_TEST_DATA[tx_count];
      tx_count <= tx_ready ? tx_count + 1 : tx_count;
      tx_last <= tx_count < TX_TEST_DATA_LENGTH - 2 ? 1'b0 : 1'b1;
      if(tx_count == TX_TEST_DATA_LENGTH - 1) begin
        tx_valid <= 0;
        tx_last <= 0;
        tx_active <= 0;
      end
    end else begin
      tx_active <= 0;
      tx_valid <= 0;
      tx_last <= 0;
      tx_count <= '0;
    end
  end
  
  eth_mac_tx u_eth_mac_tx (
    .aclk(aclk),
    .t_valid(tx_valid),
    .t_last(tx_last),
    .areset_n(phy_rst_n),
    .t_data(tx_data),
    .t_ready(tx_ready),
    .tx_data(rgmii_txd),
    .tx_ctl(rgmii_tx_ctl),
    .tx_clk(rgmii_txc)
  );

  digital_analyzer #(
    .MEMORY_SIZE(2048)
  ) u_digital_analyzer (
    .aclk    (aclk),
    .t_data  ({3'b0, tx_ready, tx_valid, tx_last, rx_valid, rx_last}),
    .t_valid (rx_valid || tx_valid || tx_active),
    .areset_n(phy_rst_n),

    .CH1(CH1),
    .CH2(CH2),
    .CH3(CH3),
    .CH4(CH4),
    .CH5(CH5)
  );

endmodule
