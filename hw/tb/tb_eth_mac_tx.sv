`timescale 1ns / 1ps

module tb_eth_mac_tx ();
  logic [3:0] rgmii_txd = 4'h0;

  logic       aclk = 1'b1;
  logic       t_valid = 0;
  logic [7:0] t_data = 0;
  logic       t_last = 0;
  logic       t_ready;
  logic       rgmii_ctl;
  logic       rgmii_clk;

  eth_mac_tx dut (
    .aclk    (aclk),
    .t_valid (t_valid),
    .t_last  (t_last),
    .areset_n(1'b1),
    .t_data  (t_data),
    .t_ready (t_ready),
    .tx_data (rgmii_txd),
    .tx_ctl  (rgmii_ctl),
    .tx_clk  (rgmii_clk)
  );

  always #4 aclk = ~aclk;

  // verilog_format: off
  logic [7:0] frame_small[0:17] = '{
      // Bajty 0..5: Destination MAC
      8'h02, 8'h00, 8'h00, 8'h00, 8'h00, 8'h01,
      // Bajty 6..11: Source MAC
      8'h00, 8'h0A, 8'hCD, 8'h00, 8'h0B, 8'h49,
      // Bajty 12..13: EtherType (0x0800 = IPv4)
      8'h08, 8'h00,
      // Bajty 14..17: Przykładowy payload (4 bajty)
      8'hDE, 8'hAD, 8'hBE, 8'hEF
  };
  
  logic [7:0] frame_large [0:63] = '{
      // Bajty 0..5: Destination MAC
      8'h02, 8'h00, 8'h00, 8'h00, 8'h00, 8'h01,
      // Bajty 6..11: Source MAC
      8'h00, 8'h0A, 8'hCD, 8'h00, 8'h0B, 8'h49,
      // Bajty 12..13: EtherType (0x0800 = IPv4)
      8'h08, 8'h00,
      // Bajty 14..63: Payload (50 bajtów -> łącznie 64 bajty bez FCS)
      8'h00, 8'h01, 8'h02, 8'h03, 8'h04, 8'h05, 8'h06, 8'h07, 8'h08, 8'h09,
      8'h0A, 8'h0B, 8'h0C, 8'h0D, 8'h0E, 8'h0F, 8'h10, 8'h11, 8'h12, 8'h13,
      8'h14, 8'h15, 8'h16, 8'h17, 8'h18, 8'h19, 8'h1A, 8'h1B, 8'h1C, 8'h1D,
      8'h1E, 8'h1F, 8'h20, 8'h21, 8'h22, 8'h23, 8'h24, 8'h25, 8'h26, 8'h27,
      8'h28, 8'h29, 8'h2A, 8'h2B, 8'h2C, 8'h2D, 8'h2E, 8'h2F, 8'hDE, 8'hAD
  };
  // verilog_format: on

  task automatic send_rgmii_frame(logic [7:0] frame[]);
    t_valid <= 1;
    t_last  <= 0;
    t_data  <= frame[0];
    for (int i = 1; i < frame.size();) begin
      @(posedge aclk);
      if (t_ready) begin
        if (i == frame.size()-1) t_last <= 1;
        t_data <= frame[i++];
      end
    end

    @(posedge aclk);
    t_valid <= 0;
    t_last  <= 0;
    
    wait (rgmii_ctl === 1'b0);
  endtask

  int tx_count = 0;
  always @(posedge aclk or negedge aclk) begin
    #1
    if (rgmii_ctl) begin
      $display("[TB] wysłano pół Bajt %0d: 0x%01h", tx_count, rgmii_txd);
      tx_count++;
    end
  end

  initial begin
    repeat (20) @(posedge aclk);

    send_rgmii_frame(frame_small);
    assert (tx_count === 144)
    else $error("Small frame failed! Unexpected half-byte count. Got %0d instead of 144.", tx_count);

    tx_count = 0;
    @(posedge aclk);
    send_rgmii_frame(frame_large);
    assert (tx_count === 152)
    else $error("Large frame failed! Unexpected half-byte count. Got %0d instead of 152.", tx_count);

    $display("All tests passed.");

    repeat (100) @(posedge aclk);
    $finish;
  end

endmodule
