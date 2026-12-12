`timescale 1ns / 1ps

module eth_mac_rx (
  // RGMII input from PHY YT8531C-CA
  input logic       rgmii_rxc,     // 125 MHz clock from PHY (Pin V19)
  input logic       rgmii_rx_ctl,  // RX_DV signal (Pin R14)
  input logic [3:0] rgmii_rxd,     // DDR 4-bit data (Pins P14, R16, R18, T18)

  output logic aclk,  // Buffored output clock (125MHz) for next modules
  output logic t_valid,  // data valid
  output logic [7:0] t_data,  // data
  output logic t_last,
  output logic t_user,  // bad frame: 0 when crc correct, 1 when incorrect; valid only on t_last = 1
  input logic areset_n
);

  logic aclk_local;

  IBUF u_ibuf (
    .I(rgmii_rxc),
    .O(aclk_local)
  );

  logic aclk_unbuf;
  logic clk_fb_unbuf;
  logic clk_fb;

  logic mmcm_locked;

  MMCME2_BASE #(
    .BANDWIDTH       ("OPTIMIZED"),
    .CLKIN1_PERIOD   (8.0),
    .CLKFBOUT_MULT_F (8),
    .CLKOUT0_DIVIDE_F(8),
    .CLKOUT0_PHASE   (0.0),
    .DIVCLK_DIVIDE   (1)
  ) u_mmcm_rx (
    .CLKIN1  (aclk_local),
    .CLKFBIN (clk_fb),
    .CLKFBOUT(clk_fb_unbuf),
    .CLKOUT0 (aclk_unbuf),
    .LOCKED  (mmcm_locked),
    .PWRDWN  (1'b0),
    .RST     (~areset_n)
  );

  BUFG u_bufg_fb (
    .I(clk_fb_unbuf),
    .O(clk_fb)
  );

  BUFG u_bufg_aclk (
    .I(aclk_unbuf),
    .O(aclk)
  );

  logic ctl_dv, ctl_q2;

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
  logic [3:0] q1, q2;

  genvar i;
  generate
    for (i = 0; i < 4; i++) begin : gen_iddr_data
      IDDR #(
        .DDR_CLK_EDGE("SAME_EDGE_PIPELINED")
      ) iddr_d (
        .Q1(q1[i]),
        .Q2(q2[i]),
        .C (aclk),
        .CE(1'b1),
        .D (rgmii_rxd[i]),
        .R (1'b0),
        .S (1'b0)
      );
    end
  endgenerate

  logic [31:0] crc;
  localparam [31:0] valid_sum = 32'h2144DF1C;

  typedef enum logic [1:0] {
    WAITING,
    SFD,
    RECEIVING
  } state_t;

  state_t       next_state;
  state_t       state = WAITING;
  logic   [7:0] t_data_next;

  crc32 u_crc32 (
    .aclk    (aclk),
    .t_valid (ctl_ok && state != WAITING),
    .areset_n(state != WAITING),
    .t_data  (t_data_next),
    .crc     (crc)
  );

  always_comb begin
    t_data_next = {q2, q1};
    ctl_er      = ctl_dv ^ ctl_q2;
    ctl_ok      = ctl_dv && ~ctl_er;
    t_valid     = mmcm_locked && areset_n && state == RECEIVING;
    t_last      = t_valid && ~ctl_ok;

    t_user      = t_last && (crc != valid_sum || ctl_er);

    if (!mmcm_locked || !areset_n) next_state = WAITING;
    else if (state == WAITING && t_data_next == 8'hD5 && ctl_ok) next_state = SFD;
    else if (state == SFD && ctl_ok)
      next_state =
          RECEIVING;  // this delays the t_valid signal so that it doesn't go high on the SFD byte.
    else if (state == RECEIVING && ctl_ok) next_state = RECEIVING;
    else next_state = WAITING;
  end

  always_ff @(posedge aclk) begin
    state  <= !mmcm_locked || !areset_n ? WAITING : next_state;
    t_data <= t_data_next;
  end

endmodule
