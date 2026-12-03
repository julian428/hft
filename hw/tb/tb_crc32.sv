`timescale 1ns / 1ps

module tb_crc32 ();
  logic       aclk = 1'b0;
  logic       t_valid = 1'b0;
  logic       t_last = 1'b0;
  logic       areset_n = 1'b1;
  logic [7:0] t_data = '0;
  logic [31:0] crc;

  crc32 dut (
    .aclk    (aclk),
    .t_data  (t_data),
    .t_valid (t_valid),
    .areset_n(areset_n),
    .t_last(t_last),
    .crc(crc)
  );

  always #4 aclk = ~aclk;

  // verilog_format: off
  logic [7:0] test_frame[0:8] = '{
    8'h31, 8'h32, 8'h33, 8'h34, 8'h35, 8'h36, 8'h37, 8'h38, 8'h39
  };
  // verilog_format: on

  initial begin
    for (int i = 0; i < 8; i++) begin
      @(posedge aclk);
      t_data <= test_frame[i];
      t_valid <= 1;
    end
    @(posedge aclk);
    t_data <= test_frame[8];
    t_valid <= 1;
    t_last <= 1;

    @(posedge aclk);
    t_valid <= 0;
    t_data  <= '0;
    t_last <= 0;
    
    repeat (10) @(posedge aclk);
    areset_n <= 0;
  end

endmodule
