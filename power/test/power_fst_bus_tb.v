// Test bench for power_fst_bus.v that writes the power_fst test FST files.
//   iverilog -o simv power_fst_bus_tb.v power_fst_bus.v
//   vvp -n simv -fst && mv sim.vcd power_fst_bus_iverilog.fst
//   verilator --binary --timing --trace-fst -DDUMP_FST --top-module tb \
//     power_fst_bus_tb.v power_fst_bus.v
//   obj_dir/Vtb && mv sim.fst power_fst_bus_verilator.fst
// power_fst_gcd.fst is ../../examples/gcd_sky130hd.vcd.gz converted with
// GTKWave's vcd2fst -c (gzip wrapped).
`timescale 1ps/1ps
module tb;
  reg [3:0] a = 4'b0000;
  reg [0:3] b = 4'b0000;
  wire [3:0] ya;
  wire [0:3] yb;
  bus_top dut (.a(a), .b(b), .ya(ya), .yb(yb));
  // Bit i toggles every 10*(i+1) ps, so bit 0 has the highest activity.
  always #10 a[0] = ~a[0];
  always #20 a[1] = ~a[1];
  always #40 a[2] = ~a[2];
  always #80 a[3] = ~a[3];
  always #10 b[0] = ~b[0];
  always #20 b[1] = ~b[1];
  always #40 b[2] = ~b[2];
  always #80 b[3] = ~b[3];
  initial begin
`ifdef DUMP_FST
    $dumpfile("sim.fst");
`else
    $dumpfile("sim.vcd");
`endif
    $dumpvars(0, tb);
    #1000 $finish;
  end
endmodule

// Simulation model of the liberty cell.
module INVx2_ASAP7_75t_R (input A, output Y);
  assign Y = ~A;
endmodule
