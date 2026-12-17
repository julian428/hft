`timescale 1ns / 1ps

import decision_path_pkg::*;
import ethernet_pkg::*;

module eth_packet_filter #(
  parameter [31:0] MY_IP,
  parameter [31:0] MY_MCAST_IP,
  parameter [47:0] MY_MAC,
  parameter [47:0] MY_MCAST_MAC,
  parameter [15:0] MY_ITCH_PORT
) (
  input logic       aclk,
  input logic       areset_n,

  input logic [7:0] t_data,
  input logic t_valid
);

logic [7:0] shift_reg [0:34];
logic [10:0] byte_cnt = 11'b0;

dpath_t current_path = UNKNOWN;
eth_type_t eth_type = FORBIDDEN; // try to implement link local discovery with LLDP type either in rtl or in the softcore.
ip_protocol_t ip_protocol = RESERVED;

always_ff @(posedge aclk) begin
  if(!areset_n || !t_valid) begin
    byte_cnt <= 11'b0;
    current_path <= UNKNOWN;
    shift_reg <= {0};
  end else begin
    byte_cnt <= byte_cnt + 1'b1;
    shift_reg <= {t_data, shift_reg[0:33]};
    
    if (current_path == DROP) begin
      // DROP procedure
    end else begin
      if(byte_cnt < 14) begin
        if (byte_cnt == 5) current_path <= (MY_MAC == shift_reg[0:5] || MY_MCAST_MAC == shift_reg[0:5] || MY_MCAST_MAC == 48'hFFFFFFFFFFFF) ? UNKNOWN : DROP;
        else if (byte_cnt == 13) begin
          current_path <= shift_reg[0:1] == IPv4 ? UNKNOWN : shift_reg[0:1] == ARP ? SLOW : DROP;
          eth_type <= shift_reg[0:1];
        end else current_path <= current_path;
      end else if(eth_type == IPv4 && byte_cnt < 34) begin
        case(byte_cnt)
          11'd14: current_path <= shift_reg[0] == 8'h45 ? UNKNOWN : DROP; // We only accept 20B IPv4 frames
          11'd21: current_path <= shift_reg[0:1] == 16'h0000 ? UNKNOWN : DROP; // Drop fragmented frames
          11'd23: begin
            current_path <= (shift_reg[0] == TCP || shift_reg[0] == ICMP) ? SLOW : shift_reg[0] == UDP ? FAST : DROP;
            ip_protocol <= shift_reg[0];
          end
          11'd33: current_path <= (shift_reg[0:3] == MY_IP || shift_reg[0:3] = MY_MCAST_IP) ? current_path : DROP; // Accept frames only with our IP as the destination IP
          default: current_path <= current_path;
        endcase
      end else if (eth_type == ARP && byte_cnt < 42) begin
        case(byte_cnt)
          11'd15: current_path <= shift_reg[1] == 8'd1 ? SLOW : DROP; // Accept only Ethernet hardware type
          11'd17: current_path <= shift_reg[0:1] == IPv4 ? SLOW : DROP; // Accept only IPv4 protocols
          11'd18: current_path <= shift_reg[0] == 8'd6 ? SLOW : DROP; // Accept only hardware length of 6 (6B MAC address)
          11'd19: current_path <= shift_reg[0] == 8'd4 ? SLOW : DROP; // Accept only protocol length of 4 (4B IP address)
          11'd21: current_path <= shift_reg[1] == 8'd1 ? SLOW : DROP; // Accept only ARP requests
          11'd41: current_path <= shift_reg[0:3] == MY_IP ? SLOW : DROP; // Accept only requests sent to us
          default: current_path <= SLOW;
        endcase
      end else if (byte_cnt == 37 && ip_protocol == UDP) current_path <= shift_reg[0:1] == MY_ITCH_PORT ? FAST : DROP;
      else current_path <= DROP;
    end
  end
end

endmodule
