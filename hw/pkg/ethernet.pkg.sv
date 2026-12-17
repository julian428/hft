package ethernet_pkg;
  typedef enum logic [15:0] {
    IPv4  = 16'h0800,
    ARP   = 16'h0806,
    LLDP  = 16'h88CC,
    FORBIDDEN = 16'h05FF
  } eth_type_t;

  typedef enum logic [7:0] {
    UDP = 8'h11,
    TCP = 8'h06,
    ICMP = 8'h01,
    RESERVED = 8'hFF
  } ip_protocol_t;
endpackage
