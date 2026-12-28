module riscv_ram (
    input wire clk,
    input wire valid, 
    output reg ready,
    input wire [31:0] addr,
    input wire [31:0] wdata,
    input wire [ 3:0] wstrb,
    output reg [31:0] rdata
);

    reg [31:0] mem [0:1023];          // 1024 słowa = 4KB
    initial $readmemh("program.mem", mem);

    wire [9:0] index = addr[11:2];

    always @(posedge clk) begin
        ready <= valid && !ready;
        if(ready)
            ready <= 0;

        rdata <= mem[index];
        

        // zapis bajtów osobno, tylko gdy jest zlecenie i bit wstrb = 1
        if (valid && wstrb[0]) mem[index][7:0]   <= wdata[7:0];
        if (valid && wstrb[1]) mem[index][15:8]  <= wdata[15:8];
        if (valid && wstrb[2]) mem[index][23:16] <= wdata[23:16];
        if (valid && wstrb[3]) mem[index][31:24] <= wdata[31:24];
    end

endmodule