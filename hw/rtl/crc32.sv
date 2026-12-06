`timescale 1ns / 1ps

module crc32 #(
  parameter [31:0] CRCPOLY = 32'hEDB88320
) (
  input logic       aclk,
  input logic       t_valid,
  input logic       areset_n,
  input logic [7:0] t_data,

  output logic [31:0] crc
);

  logic [31:0] crc_reg = 32'hFFFFFFFF;
  logic [31:0] crc_next;

  always_comb begin
    crc_next = crc_reg;
    if (t_valid) begin
      crc_next = crc_reg ^ {24'h0, t_data};
      for (int i = 0; i < 8; i = i + 1) begin
        if (crc_next & 1) crc_next = (crc_next >> 1) ^ CRCPOLY;
        else crc_next = crc_next >> 1;
      end
    end else crc_next = crc_reg;
    crc = ~crc_reg;
  end

  always_ff @(posedge aclk) begin
    if (!areset_n) crc_reg <= 32'hFFFFFFFF;
    else if (t_valid) crc_reg <= crc_next;
  end

endmodule
