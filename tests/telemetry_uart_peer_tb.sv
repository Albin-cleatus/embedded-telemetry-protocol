`timescale 1ns/1ps
module telemetry_uart_peer_tb;
    localparam integer BIT_CYCLES = 868;
    reg clk = 0, btnC = 0;
    always #5 clk = ~clk;
    wire tx, led_busy, led_done;
    telemetry_uart_peer #(.CLKS_PER_BIT(BIT_CYCLES), .DEBOUNCE_CYCLES(4)) dut(
        clk, btnC, tx, led_busy, led_done
    );
    integer count;
    task automatic receive_byte(output reg [7:0] value);
        integer bit_index;
        begin
            @(negedge tx);
            repeat(BIT_CYCLES/2) @(posedge clk);
            #1;
            if (tx !== 1'b0) $fatal(1, "bad start bit");
            if (led_busy !== 1'b1 || led_done !== 1'b0)
                $fatal(1, "bad LED status during transmission");
            for (bit_index = 0; bit_index < 8; bit_index = bit_index+1) begin
                repeat(BIT_CYCLES) @(posedge clk); #1;
                if (tx !== 1'b0 && tx !== 1'b1) $fatal(1, "unknown UART bit=%b bit_index=%0d time=%0t index=%0d remaining=%0d shifter=%b data=%b", tx, bit_index, $time, dut.index, dut.transmitter.remaining, dut.transmitter.shifter, dut.data);
                value[bit_index] = tx;
            end
            repeat(BIT_CYCLES) @(posedge clk); #1;
            if (tx !== 1'b1) $fatal(1, "bad stop bit");
        end
    endtask
    task automatic receive_burst(input string filename);
        reg [7:0] value;
        integer f, n, waitcycles;
        begin
            f = $fopen(filename, "wb");
            if (!f) $fatal(1, "cannot open capture");
            for (n=0; n<count; n=n+1) begin
                receive_byte(value);
                $fwrite(f, "%c", value);
            end
            $fclose(f);
            waitcycles=0;
            while (led_done !== 1'b1 && waitcycles < 2*BIT_CYCLES) begin
                @(posedge clk); #1;
                if (tx !== 1'b1) $fatal(1, "extra UART data after expected burst");
                waitcycles=waitcycles+1;
            end
            if (led_done !== 1'b1 || led_busy !== 1'b0)
                $fatal(1, "missing terminal LED status");
            // Held button must not retrigger; idle UART remains high.
            repeat(12*BIT_CYCLES) begin
                @(posedge clk); #1;
                if (tx !== 1'b1 || led_busy !== 1'b0 || led_done !== 1'b1)
                    $fatal(1, "unexpected repeat or non-sticky done");
            end
        end
    endtask
    initial begin
        if (!$value$plusargs("count=%d", count) || count <= 0)
            $fatal(1, "independent oracle byte count required");
        repeat(20) @(posedge clk);
        if (tx !== 1 || led_busy !== 0 || led_done !== 0)
            $fatal(1, "power-on idle");
        @(negedge clk); btnC=1;
        receive_burst("build/fpga_capture.bin");
        @(negedge clk); btnC=0;
        repeat(20) @(posedge clk);
        @(negedge clk); btnC=1;
        receive_burst("build/fpga_repeat.bin");
        $display("PASS: pin-level 100 MHz UART, 8N1, two identical bursts, hold and rerun");
        $finish;
    end
    initial begin
        #100000000;
        $fatal(1, "UART timeout");
    end
endmodule
