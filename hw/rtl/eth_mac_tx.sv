`timescale 1ns / 1ps

module eth_mac_tx (
  input logic       aclk,
  input logic       t_valid,
  input logic       t_last,
  input logic       areset_n,
  input logic [7:0] t_data,

  output logic       t_ready,
  output logic [3:0] tx_data,
  output logic       tx_ctl,
  output logic       tx_clk
);

  logic tx_en = 0;

  ODDR #(
    .DDR_CLK_EDGE("SAME_EDGE"),
    .INIT        (1'b0),
    .SRTYPE      ("SYNC")
  ) oddr_tx_ctl (
    .Q (tx_ctl),
    .C (aclk),
    .CE(1'b1),
    .D1(tx_en),
    .D2(tx_en),
    .R (1'b0),
    .S (1'b0)
  );

  ODDR #(
    .DDR_CLK_EDGE("SAME_EDGE"),
    .INIT        (1'b0),
    .SRTYPE      ("SYNC")
  ) oddr_tx_clk (
    .Q (tx_clk),
    .C (aclk),
    .CE(1'b1),
    .D1(1'b1),
    .D2(1'b0),
    .R (1'b0),
    .S (1'b0)
  );

  genvar i;
  generate
    for (i = 0; i < 4; i++) begin : gen_oddr_data
      ODDR #(
        .DDR_CLK_EDGE("SAME_EDGE"),
        .INIT        (1'b0),
        .SRTYPE      ("SYNC")
      ) oddr_tx_data (
        .Q (tx_data[i]),
        .C (aclk),
        .CE(1'b1),
        .D1(o_data[i]),
        .D2(o_data[4+i]),
        .R (1'b0),
        .S (1'b0)
      );
    end
  endgenerate


  typedef enum logic [2:0] {
    IDLE,
    PREAMBLE,
    DATA,
    PADDING,
    FCS,
    IFG
  } state_t;

  state_t        state = IDLE;
  state_t        next_state;

  logic   [10:0] byte_cnt = '0;
  logic   [ 2:0] preamble_cnt = '0;
  logic   [ 1:0] fcs_cnt = '0;
  logic   [ 3:0] ifg_cnt = '0;

  // verilog_format: off
  localparam [7:0] PREAMBLE_DATA [0:7] = '{
    8'h55, 8'h55, 8'h55, 8'h55, 8'h55, 8'h55, 8'h55, 8'hD5
  };
  // verilog_format: on

  logic [ 7:0] o_data = 8'h0;

  logic [31:0] i_fcs;
  logic [ 7:0] fcs           [0:3];

  crc32 u_crc32 (
    .aclk    (aclk),
    .t_valid (state == DATA && t_valid || state == PADDING),
    .areset_n(areset_n && state != IDLE),
    .t_data  (state == DATA ? t_data : 8'h00),
    .crc     (i_fcs)
  );

  always_comb begin
    next_state = state;
    fcs[0]     = i_fcs[7:0];
    fcs[1]     = i_fcs[15:8];
    fcs[2]     = i_fcs[23:16];
    fcs[3]     = i_fcs[31:24];

    t_ready    = (state == DATA);

    if (!areset_n) begin
      next_state = IDLE;
    end else begin
      case (state)
        IDLE:     next_state = t_valid ? PREAMBLE : IDLE;
        PREAMBLE: next_state = preamble_cnt == 7 ? DATA : PREAMBLE;
        DATA: begin
          if (t_valid && t_last) next_state = byte_cnt >= 59 ? FCS : PADDING;
          else next_state = DATA;
        end
        PADDING:  next_state = byte_cnt >= 59 ? FCS : PADDING;
        FCS:      next_state = fcs_cnt == 3 ? IFG : FCS;
        IFG:      next_state = ifg_cnt >= 11 ? IDLE : IFG;
        default:  next_state = IDLE;
      endcase
    end
  end

  always_ff @(posedge aclk) begin
    state <= next_state;
    if (!areset_n) begin
      o_data       <= 8'h0;
      byte_cnt     <= 0;
      preamble_cnt <= 0;
      fcs_cnt      <= 0;
      ifg_cnt      <= 0;
      tx_en        <= 0;
    end else begin
      case (state)
        IDLE: begin
          o_data       <= 8'h0;
          byte_cnt     <= 0;
          preamble_cnt <= 0;
          fcs_cnt      <= 0;
          ifg_cnt      <= 0;
          tx_en        <= 0;
        end
        PREAMBLE: begin
          preamble_cnt <= preamble_cnt + 1;
          o_data       <= PREAMBLE_DATA[preamble_cnt];
          tx_en        <= 1;
        end
        DATA: begin
          byte_cnt <= t_valid ? byte_cnt + 1 : byte_cnt;
          o_data   <= t_data;
          tx_en    <= 1;
        end
        PADDING: begin
          byte_cnt <= byte_cnt + 1;
          o_data   <= 8'h00;
          tx_en    <= 1;
        end
        FCS: begin
          fcs_cnt <= fcs_cnt + 1;
          o_data  <= fcs[fcs_cnt];
          tx_en   <= 1;
        end
        IFG: begin
          ifg_cnt <= ifg_cnt + 1;
          o_data  <= 8'h00;
          tx_en   <= 0;
        end
      endcase
    end
  end

endmodule
