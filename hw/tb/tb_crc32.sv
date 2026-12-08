`timescale 1ns / 1ps

module tb_crc32 ();
  logic        aclk = 1'b0;
  logic        t_valid = 1'b0;
  logic        areset_n = 1'b1;
  logic [ 7:0] t_data = '0;
  logic [31:0] crc;

  crc32 dut (
    .aclk    (aclk),
    .t_data  (t_data),
    .t_valid (t_valid),
    .areset_n(areset_n),
    .crc     (crc)
  );

  always #4 aclk = ~aclk;

  // verilog_format: off
  localparam [7:0] test_frame1[0:8] = '{
    8'h31, 8'h32, 8'h33, 8'h34, 8'h35, 8'h36, 8'h37, 8'h38, 8'h39
  };
  
  localparam [7:0] test_frame2[0:8] = '{
    8'h02, 8'h00, 8'h00, 8'h00, 8'h00, 8'h01, 8'hAA, 8'hBB, 8'hCC
  };
  // verilog_format: on

  task automatic send_frame(logic [7:0] test_frame[0:8]);
    areset_n <= 0;
    @(posedge aclk);
    areset_n <= 1;
    for (int i = 0; i < 8; i++) begin
      @(posedge aclk);
      t_data  <= test_frame[i];
      t_valid <= 1;
    end
    @(posedge aclk);
    t_data  <= test_frame[8];
    t_valid <= 1;

    @(posedge aclk);
    t_valid <= 0;
    t_data  <= '0;

    repeat (10) @(posedge aclk);
  endtask

  initial begin
    repeat (10) @(posedge aclk);
    send_frame(test_frame1);
    @(posedge aclk);
    assert (crc === 32'hcbf43926)
    else $error("Unexpected crc. Expected 0xCBF43926 got %08h.", crc);

    repeat (10) @(posedge aclk);
    send_frame(test_frame2);
    @(posedge aclk);
    assert (crc === 32'h314f7a13)
    else $error("Unexpected crc. Expected 0x314F7A13 got %08h.", crc);

    $display("All tests passed.");

    repeat (10) @(posedge aclk);

    $finish;
  end

endmodule
