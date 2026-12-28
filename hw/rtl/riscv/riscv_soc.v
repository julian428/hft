module riscv_soc (
    input wire clk,
    input wire resetn,
    output reg [7:0] leds
);
    wire mem_valid;
    wire mem_ready;
    wire ram_ready;
    wire [31:0] ram_rdata;
    wire mem_instr;
    wire [31:0] mem_wdata;
    wire [31:0] mem_rdata;
    wire [31:0] mem_addr;
    wire [3:0] mem_wstrb;
    wire sel_led = (mem_addr == 32'h1000_0000);
    wire sel_ram = (mem_addr < 32'h0000_1000); //ram ma 4KB
    wire ram_valid = sel_ram && mem_valid;

    reg led_ready;

    riscv_ram memory (
        .clk (clk),
        .valid (ram_valid),
        .ready (ram_ready),
        .wdata (mem_wdata),
        .rdata (ram_rdata), // osobne dane dla ram bo czytałby śmieci przez ledy
        .wstrb (mem_wstrb),
        .addr (mem_addr)
    );

    picorv32 cpu (
        .clk (clk),
        .resetn (resetn),
        .mem_valid (mem_valid),
        .mem_ready (mem_ready),
        .mem_wdata (mem_wdata),
        .mem_rdata (mem_rdata),
        .mem_wstrb (mem_wstrb),
        .mem_addr (mem_addr),
        .mem_instr (mem_instr)
    );

    assign mem_ready = led_ready || ram_ready;
    assign mem_rdata = sel_ram ? ram_rdata : {24'h0, leds}; // multiplekser do wyboru skąd czytać

    always @(posedge clk) begin
        led_ready <= mem_valid && sel_led;
        if(led_ready)
            led_ready <= 0;

        if(!resetn) 
            leds <= 0;
        else if(mem_valid && sel_led && |mem_wstrb) // |szyna = or wszystkich bitów
            leds <= mem_wdata[7:0];

    end

endmodule