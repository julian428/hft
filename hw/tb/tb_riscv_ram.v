`timescale 1ns / 1ps

module tb_riscv_ram;
    reg         clk   = 0;
    reg         valid = 0;
    reg  [31:0] addr  = 0;
    reg  [31:0] wdata = 0;
    reg  [ 3:0] wstrb = 0;

    wire        ready;
    wire [31:0] rdata;

    // 100 MHz
    always #5 clk = ~clk;

    riscv_ram dut (
        .clk(clk), .valid(valid), .ready(ready),
        .addr(addr), .wdata(wdata), .wstrb(wstrb), .rdata(rdata)
    );

    task write_word(input [31:0] a, input [31:0] d, input [3:0] s);
    begin
        @(negedge clk);
        addr = a; wdata = d; wstrb = s; valid = 1; 
        @(posedge clk);
        wait (ready); 
        @(negedge clk);
        valid = 0; 
        wstrb = 0;
        $display("ZAPIS  adres=%h dane=%h wstrb=%b", a, d, s);
    end
    endtask

    task read_word(input [31:0] a);
    begin
        @(negedge clk);
        addr = a; wstrb = 4'b0000; valid = 1;
        @(posedge clk); 
        wait (ready);
        @(negedge clk);
        $display("ODCZYT adres=%h dane=%h", addr, rdata);
        valid = 0;
    end
    endtask

    initial begin
        #20;

        write_word(32'h0000_0000, 32'h1234_5678, 4'b1111);
        read_word (32'h0000_0000);                    // 12345678

        write_word(32'h0000_0004, 32'hAABB_CCDD, 4'b1111);
        read_word (32'h0000_0004);                    // aabbccdd

        write_word(32'h0000_0000, 32'h0000_0041, 4'b0001);
        read_word (32'h0000_0000);                    // 12345641 (zmienione ostatnie 2 bajty)

        #20;
        $finish;
    end

endmodule