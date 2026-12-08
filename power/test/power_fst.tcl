# read_fst with FST files from iverilog, Verilator and vcd2fst
# Bus bit order, the SystemVerilog logic type, gzip wrapped FST files
# and -begin_time/-end_time (FstParse.cc). power_fst_bus_tb.v writes the
# bus FST files.

proc report_pin_activities { pins } {
  foreach pin [lsort [lmap p $pins {get_full_name $p}]] {
    set activity [get_property [get_pins $pin] activity]
    puts [format "%-7s %.3e %.2f %s" $pin [lindex $activity 0] \
            [lindex $activity 1] [lindex $activity 2]]
  }
}

proc pin_activities { } {
  set activities {}
  foreach pin [get_pins -hierarchical *] {
    dict set activities [get_full_name $pin] [get_property $pin activity]
  }
  return $activities
}

proc compare_vcd_fst { vcd fst args } {
  sta::clear_power
  read_vcd -scope gcd_tb/gcd1 {*}$args $vcd
  set vcd_activities [pin_activities]
  sta::clear_power
  read_fst -scope gcd_tb/gcd1 {*}$args $fst
  set fst_activities [pin_activities]
  set diff_count 0
  dict for {pin activity} $vcd_activities {
    if { [dict get $fst_activities $pin] != $activity } {
      puts "$pin vcd $activity fst [dict get $fst_activities $pin]"
      incr diff_count
    }
  }
  set window [expr {$args eq {} ? "full" : $args}]
  puts "$window: [dict size $vcd_activities] pins, $diff_count differences"
}

puts "--- vcd2fst matches vcd ---"
read_liberty ../../test/sky130hd/sky130_fd_sc_hd__tt_025C_1v80.lib
read_verilog ../../examples/gcd_sky130hd.v.gz
link_design gcd
read_sdc ../../examples/gcd_sky130hd.sdc
set vcd ../../examples/gcd_sky130hd.vcd.gz
compare_vcd_fst $vcd power_fst_gcd.fst
compare_vcd_fst $vcd power_fst_gcd.fst -begin_time 20000 -end_time 80000
compare_vcd_fst $vcd power_fst_gcd.fst -begin_time 50000
report_activity_annotation
report_power

puts "--- wrong file format ---"
catch {read_fst -scope gcd_tb/gcd1 $vcd} msg
puts $msg

puts "--- bus bit order ---"
# Bit 0 of a[3:0] and b[0:3] toggles fastest.
read_liberty ../../test/asap7_invbuf.lib.gz
read_verilog power_fst_bus.v
link_design bus_top
create_clock -name vclk -period 10

puts "iverilog"
read_fst -scope tb/dut power_fst_bus_iverilog.fst
report_pin_activities [get_pins */A]

puts "verilator"
sta::clear_power
read_fst -scope TOP/tb/dut power_fst_bus_verilator.fst
report_pin_activities [get_pins */A]
