// UART stimulus peer: streams a bounded independent wire-format fixture.
// This is not the MCU parser/encoder port. It is an FPGA-driven test source.
module telemetry_uart_peer #(
    parameter integer CLKS_PER_BIT = 868, // 100 MHz / 115200, nearest integer
    parameter integer DEBOUNCE_CYCLES = 500000 // 5 ms
)(
    input wire clk,
    input wire btnC,
    output wire tx,
    output wire led_busy,
    output wire led_done
);
    (* ASYNC_REG="TRUE" *) reg [1:0] button_sync = 0;
    reg button_state = 0, button_prev = 0;
    reg [31:0] debounce_count = 0;
    always @(posedge clk) begin
        button_sync <= {button_sync[0], btnC};
        button_prev <= button_state;
        if (button_sync[1] == button_state) debounce_count <= 0;
        else if (debounce_count == DEBOUNCE_CYCLES-1) begin
            button_state <= button_sync[1];
            debounce_count <= 0;
        end else debounce_count <= debounce_count + 1'b1;
    end
    wire launch = button_state && !button_prev;

    reg [7:0] index = 0;
    wire [7:0] data;
    wire last;
    telemetry_rom rom(index, data, last);

    reg running = 0, draining = 0, done = 0;
    wire ready;
    wire valid = running && !draining;
    telemetry_uart_tx #(.CLKS_PER_BIT(CLKS_PER_BIT)) transmitter(
        .clk(clk), .data(data), .valid(valid), .ready(ready), .tx(tx)
    );
    assign led_busy = running;
    assign led_done = done;
    always @(posedge clk) begin
        if (!running && launch) begin
            index <= 0;
            running <= 1;
            draining <= 0;
            done <= 0;
        end else if (running) begin
            if (valid && ready) begin
                if (last) draining <= 1;
                else index <= index + 1'b1;
            end
            if (draining && ready) begin
                running <= 0;
                done <= 1;
            end
        end
    end
endmodule

module telemetry_uart_tx #(parameter integer CLKS_PER_BIT = 868)(
    input wire clk,
    input wire [7:0] data,
    input wire valid,
    output wire ready,
    output wire tx
);
    reg [9:0] shifter = 10'h3ff;
    reg [31:0] ticks = 0;
    reg [3:0] remaining = 0;
    assign tx = shifter[0];
    assign ready = (remaining == 0);
    always @(posedge clk) begin
        if (ready) begin
            if (valid) begin
                shifter <= {1'b1, data, 1'b0};
                remaining <= 10;
                ticks <= CLKS_PER_BIT-1;
            end
        end else if (ticks == 0) begin
            shifter <= {1'b1, shifter[9:1]};
            remaining <= remaining-1'b1;
            ticks <= CLKS_PER_BIT-1;
        end else ticks <= ticks-1'b1;
    end
endmodule
