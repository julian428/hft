`timescale 1ns / 1ps

module crc32 #(
  parameter [31:0] CRCPOLY = 32'hEDB88320
) (
  input logic aclk,
  input logic t_valid,
  input logic t_last,
  input logic areset_n,
  input logic [7:0] t_data,

  output logic [31:0] crc = 32'hFFFFFFFF
);

logic odd = 1'b1;

always_comb begin
  if(t_valid) begin
    crc = crc ^ t_data;
    for(int i = 0; i < 8; i = i + 1) begin
      odd = crc & 1;
      crc = crc >> 1;
      crc = odd ? crc ^ CRCPOLY : crc;      
    end
  end
end

always_ff @(posedge aclk) begin
  if(!areset_n) crc <= 32'hFFFFFFFF;
  else if(t_last) crc <= ~crc;
end

endmodule
