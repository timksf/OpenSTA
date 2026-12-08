`timescale 1ps/1ps
module bus_top (
    input  wire [3:0] a,
    input  wire [0:3] b,
    output wire [3:0] ya,
    output wire [0:3] yb
);
  INVx2_ASAP7_75t_R ua0 (.A(a[0]), .Y(ya[0]));
  INVx2_ASAP7_75t_R ua1 (.A(a[1]), .Y(ya[1]));
  INVx2_ASAP7_75t_R ua2 (.A(a[2]), .Y(ya[2]));
  INVx2_ASAP7_75t_R ua3 (.A(a[3]), .Y(ya[3]));
  INVx2_ASAP7_75t_R ub0 (.A(b[0]), .Y(yb[0]));
  INVx2_ASAP7_75t_R ub1 (.A(b[1]), .Y(yb[1]));
  INVx2_ASAP7_75t_R ub2 (.A(b[2]), .Y(yb[2]));
  INVx2_ASAP7_75t_R ub3 (.A(b[3]), .Y(yb[3]));
endmodule
