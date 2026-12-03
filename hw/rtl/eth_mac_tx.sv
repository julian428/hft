`timescale 1ns / 1ps

module eth_mac_tx (
  input logic       rgmii_rxc,     // Zegar 125 MHz z PHY (Pin V19)
  input logic       rgmii_rx_ctl,  // Sygnał RX_DV (Pin R14)
  input logic [3:0] rgmii_rxd,     // Dane DDR 4-bit (Piny P14, R16, R18, T18)

  // Są takie śmieszne nazwy bo jednak bedziemy używać AXI4-Stream
  output logic aclk,  // wyjściowy zbuforowany zegar 125MHz dla kolejnych modułów, pewnie FIFO.
  output logic t_valid,  // data valid
  output logic [7:0] t_data,  // dane
  output logic t_last,
  input logic areset_n
);

  logic aclk_local;

  IBUF u_ibuf (
    .I(rgmii_rxc),
    .O(aclk_local)
  );

  IDDR #(
    .DDR_CLK_EDGE("SAME_EDGE_PIPELINED")
  ) iddr_ctl (
    .Q1(ctl_dv),
    .Q2(ctl_q2),
    .C (aclk),
    .CE(1'b1),
    .D (rgmii_rx_ctl),
    .R (1'b0),
    .S (1'b0)
  );

  logic ctl_er, ctl_ok;
  assign ctl_er = ctl_dv ^ ctl_q2;
  assign ctl_ok = ctl_dv && ~ctl_er;
  assign t_last = t_valid && ~ctl_ok;

  logic [3:0] q1, q2;

  genvar i;
  generate
    for (i = 0; i < 4; i++) begin : gen_iddr_data
      IDDR #(
        .DDR_CLK_EDGE("SAME_EDGE_PIPELINED")
      ) iddr_d (
        .Q1(q1[i]),         // Dolny półbajt (bity 3:0)
        .Q2(q2[i]),         // Górny półbajt (bity 7:4)
        .C (aclk),
        .CE(1'b1),
        .D (rgmii_rxd[i]),
        .R (1'b0),
        .S (1'b0)
      );
    end
  endgenerate

  localparam [7:0] SFD = 8'hD5;
  always_ff @(posedge aclk) begin
    t_data <= {q2, q1};

    if (!mmcm_locked || !areset_n) t_valid <= 1'b0;
    else if (ctl_ok && (t_data == SFD || t_valid)) t_valid <= 1'b1;
    else t_valid <= 1'b0;
  end

endmodule
