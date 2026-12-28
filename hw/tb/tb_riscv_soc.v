`timescale 1ns / 1ps

module tb_riscv_soc;
    reg clk = 0;
    reg resetn = 0;
    wire [7:0] leds;

    always #5 clk = ~clk;

    riscv_soc soc_mod (
        .clk (clk),
        .resetn (resetn),
        .leds (leds)
    );

    initial begin
        resetn = 0;
        #100;
        resetn = 1;
        #2000;
        $finish;
    end

endmodule