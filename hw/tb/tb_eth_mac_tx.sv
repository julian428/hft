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
  logic [7:0] frame[0:17] = '{
      // Bajty 0..5: Destination MAC
      8'h02, 8'h00, 8'h00, 8'h00, 8'h00, 8'h01,
      // Bajty 6..11: Source MAC
      8'h00, 8'h0A, 8'hCD, 8'h00, 8'h0B, 8'h49,
      // Bajty 12..13: EtherType (0x0800 = IPv4)
      8'h08, 8'h00,
      // Bajty 14..17: Przykładowy payload (4 bajty)
      8'hDE, 8'hAD, 8'hBE, 8'hEF
  };
  // verilog_format: on

  task automatic recieve_rgmii_frame();
    t_valid <= 1;
    t_last  <= 0;
    t_data  <= frame[0];
    for (int i = 1; i < 18;) begin
      @(posedge aclk);
      if (t_ready) begin
        if (i == 17) t_last <= 1;
        t_data <= frame[i++];
      end
    end

    @(posedge aclk);
    t_valid <= 0;
    t_last  <= 0;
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

    recieve_rgmii_frame();

    repeat (100) @(posedge aclk);
    $finish;
  end

endmodule
