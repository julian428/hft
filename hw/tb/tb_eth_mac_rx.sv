`timescale 1ns / 1ps

module tb_eth_mac_rx ();
  logic       rgmii_rxc = 1'b0;
  logic       rgmii_rx_ctl = 1'b0;
  logic [3:0] rgmii_rxd = 4'h0;

  logic       aclk;
  logic       t_valid;
  logic [7:0] t_data;
  logic       t_last;
  logic       t_user;

  eth_mac_rx dut (
    .rgmii_rxc   (rgmii_rxc),
    .rgmii_rx_ctl(rgmii_rx_ctl),
    .rgmii_rxd   (rgmii_rxd),
    .aclk        (aclk),
    .t_valid     (t_valid),
    .t_data      (t_data),
    .t_last      (t_last),
    .t_user      (t_user),
    .areset_n    (1'b1)
  );

  always #4 rgmii_rxc = ~rgmii_rxc;

  // verilog_format: off
  logic [7:0] frame_correct[0:25] = '{
    8'h55, 8'h55, 8'h55, 8'h55, 8'h55, 8'h55, 8'h55, 8'hD5,
    8'h02, 8'h00, 8'h00, 8'h00, 8'h00, 8'h01,
    8'h00, 8'h0A, 8'hCD, 8'h00, 8'h0B, 8'h49,
    8'h08, 8'h00,
    8'h4B, 8'h40, 8'h3B, 8'h4E
  };

  logic [7:0] frame_wrong[0:25] = '{
    8'h55, 8'h55, 8'h55, 8'h55, 8'h55, 8'h55, 8'h55, 8'hD5,
    8'h02, 8'h00, 8'h00, 8'h00, 8'h00, 8'h01,
    8'h00, 8'h0A, 8'hCD, 8'h01, 8'h0B, 8'h49, // byte 9 has its LSB flipped from 0 to 1
    8'h08, 8'h00,
    8'h4B, 8'h40, 8'h3B, 8'h4E
  };
  // verilog_format: on

  // A task sending bytes in RGMII DDR (4 bits on posedge and 4 bits on negedge)
  task automatic send_rgmii_frame(logic [7:0] frame[]);
    for (int i = 0; i < frame.size(); i++) begin
      @(negedge rgmii_rxc);
      #2  // A delay to shift the data so that it settles when it is read.
      rgmii_rx_ctl <= 1'b1;
      rgmii_rxd <= frame[i][3:0];  // Lower half-byte

      @(posedge rgmii_rxc);
      #2  // same as above
      rgmii_rx_ctl <= 1'b1;
      rgmii_rxd <= frame[i][7:4];  // Upper half-byte
    end

    @(negedge rgmii_rxc);
    #2 rgmii_rx_ctl <= 1'b0;
    rgmii_rxd <= 4'h0;

    repeat (10) @(posedge rgmii_rxc);
  endtask

  int   rx_count = 0;
  logic t_user_expected = 0;
  always @(posedge aclk) begin
    if (t_valid) rx_count++;
    if (t_last && t_user != t_user_expected) $error("Unexpected crc sum.");
  end

  initial begin
    wait (dut.mmcm_locked == 1'b1);
    repeat (10) @(posedge rgmii_rxc);
    $display("--- START ETH_MAC_RX TEST ---");

    t_user_expected = 0;
    send_rgmii_frame(frame_correct);
    assert (rx_count == 18)
    else $error("Unexpected rx_count. Got %0d instead of 18.", rx_count);

    @(posedge rgmii_rxc);
    rx_count        = 0;

    t_user_expected = 1;
    send_rgmii_frame(frame_wrong);
    assert (rx_count == 18)
    else $error("Unexpected rx_count. Got %0d instead of 18.", rx_count);

    @(posedge rgmii_rxc);
    rx_count        = 0;

    // One more correct frame to check if everything resets correctly
    t_user_expected = 0;
    send_rgmii_frame(frame_correct);
    assert (rx_count == 18)
    else $error("Unexpected rx_count. Got %0d instead of 18.", rx_count);

    $display("--- END ETH_MAC_RX TEST ---");

    $finish;
  end

endmodule
