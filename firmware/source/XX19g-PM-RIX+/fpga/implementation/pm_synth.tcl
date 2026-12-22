# Original shared-clock B2, add one management slave. No gating or synthesis.
proc fail {s} {error "SYSCTRL: $s"}
proc one {xs label} {if {[llength $xs] != 1} {fail "$label: expected 1, got $xs"};return [lindex $xs 0]}
proc dump {path value} {set f [open $path w];puts $f $value;close $f}
proc config {cell} {set d [dict create];foreach p [lsort [list_property $cell]] {if {[string match CONFIG.* $p]} {dict set d $p [get_property $p $cell]}};return $d}
proc endpoints {n isintf} {
 if {$isintf} {set p [concat [get_bd_intf_pins -quiet -of_objects $n] [get_bd_intf_ports -quiet -of_objects $n]]} else {set p [concat [get_bd_pins -quiet -of_objects $n] [get_bd_ports -quiet -of_objects $n]]}
 return [lsort -unique $p]
}
proc topology {isintf} {set d [dict create];if {$isintf} {set ns [get_bd_intf_nets -quiet]} else {set ns [get_bd_nets -quiet]};foreach n $ns {dict set d $n [endpoints $n $isintf]};return $d}
proc compare_old {before after allowed label} {
 dict for {n pins} $before {
  if {![dict exists $after $n]} {fail "$label lost net $n"}
  set filtered {};foreach p [dict get $after $n] {if {[lsearch -exact $allowed [string trimleft $p /]] < 0} {lappend filtered $p}}
  if {[lsort $filtered] ne [lsort $pins]} {fail "$label existing net changed $n: $pins -> $filtered"}
 }
}
proc addrmap {space} {set d [dict create];foreach s [get_bd_addr_segs -quiet -of_objects $space] {dict set d $s [list [get_property OFFSET $s] [get_property RANGE $s]]};return $d}
proc main {} {
 global argv
 lassign $argv root pkg out
 if {[llength $argv]!=3 || ![string match 2025.2* [version -short]]} {fail "usage/version"}
 open_project [file join $root fpga XACPGPU_G4C ZZ9000_proto ZZ9000_proto.xpr]
 if {[get_property PART [current_project]] ne "xc7z020clg400-1"} {fail "part mismatch"}
 set_property ip_repo_paths [list [file join $root fpga XACPGPU_G4C ip_repo]] [current_project]
 update_ip_catalog
 set bd [one [get_files -quiet zz9000_ps.bd] BD]
 if {![string match "[file normalize $root]/*" [file normalize $bd]]} {fail "BD outside copy"}
 add_files -norecurse -fileset sources_1 [list [file join $root xacp_sysctrl.v] [file join $root rix_pm_controller.sv] [file join $root rix_pm_axi_guard.sv] [file join $root rix_pm_gpu_agent.sv]]
 foreach n {rix_pm_controller.sv rix_pm_axi_guard.sv rix_pm_gpu_agent.sv} {
  set_property FILE_TYPE SystemVerilog [one [get_files -quiet [file join $root $n]] $n]
 }
 update_compile_order -fileset sources_1
 open_bd_design $bd
 set ps [one [get_bd_cells processing_system7_0] PS7]
 set rx [one [get_bd_cells RasterIX_0] RasterIX]
 set xbar [one [get_bd_cells ps7_0_axi_periph] GP1_interconnect]
 set ps0 [config $ps];set rx0 [config $rx]
 if {[get_property CONFIG.NUM_MI $xbar] ne "9"} {fail "not B2 nine-port GP1"}
 set space [one [get_bd_addr_spaces processing_system7_0/Data] address_space]
 set map0 [addrmap $space];set n0 [topology 0];set i0 [topology 1]
 dump [file join $out address_before.txt] $map0
 dump [file join $out nets_before.txt] $n0
 dump [file join $out interfaces_before.txt] $i0
 set clknet [one [get_bd_nets -of_objects [get_bd_pins ps7_0_axi_periph/M08_ACLK]] existing_clock]
 set rstnet [one [get_bd_nets -of_objects [get_bd_pins ps7_0_axi_periph/M08_ARESETN]] existing_reset]
 if {[lsearch -exact [endpoints $clknet 0] [get_bd_pins RasterIX_0/aclk]]<0} {fail "original common clock required"}
 set_property CONFIG.NUM_MI 10 $xbar
 create_bd_cell -type module -reference xacp_sysctrl xacp_sysctrl_0
 connect_bd_intf_net [get_bd_intf_pins ps7_0_axi_periph/M09_AXI] [get_bd_intf_pins xacp_sysctrl_0/S_AXI]
 connect_bd_net -net [get_property NAME $clknet] [get_bd_pins ps7_0_axi_periph/M09_ACLK] [get_bd_pins xacp_sysctrl_0/aclk]
 connect_bd_net -net [get_property NAME $rstnet] [get_bd_pins ps7_0_axi_periph/M09_ARESETN] [get_bd_pins xacp_sysctrl_0/aresetn]
 foreach {a b} {perfBusy rix_busy perfTriangleRendering rix_triangle perfRasterizerStall rix_stall} {
  set p [one [get_bd_pins RasterIX_0/$a] $a]
  if {[llength [get_bd_nets -quiet -of_objects $p]]} {fail "expected unused performance pin $a"}
  connect_bd_net $p [get_bd_pins xacp_sysctrl_0/$b]
 }
 # Two existing modules exchange local PM signals only. No new GP/HP/IRQ resource.
 foreach p {pm_diag pm_axi_raw pm_heartbeat pm_fifo_valid pm_live pm_ack pm_idle pm_probe_ack pm_cmd_open pm_axi_open pm_park_req pm_wake_probe} {
  set a [one [get_bd_pins -quiet RasterIX_0/$p] GPU_$p]
  set b [one [get_bd_pins -quiet xacp_sysctrl_0/$p] SYSCTRL_$p]
  connect_bd_net $a $b
 }
 set segs [get_bd_addr_segs -quiet -of_objects [get_bd_intf_pins xacp_sysctrl_0/S_AXI]]
 if {[llength $segs]!=1} {set segs [get_bd_addr_segs -quiet xacp_sysctrl_0/S_AXI/*]}
 set seg [one $segs system_controller_segment]
 assign_bd_address -offset 0x83C80000 -range 64K -target_address_space $space $seg
 validate_bd_design
 set map1 [addrmap $space];set n1 [topology 0];set i1 [topology 1]
 dump [file join $out address_after.txt] $map1
 dump [file join $out nets_after.txt] $n1
 dump [file join $out interfaces_after.txt] $i1
 if {$ps0 ne [config $ps] || $rx0 ne [config $rx]} {fail "PS7 or RasterIX parameters changed"}
 dict for {s v} $map0 {if {![dict exists $map1 $s] || [dict get $map1 $s] ne $v} {fail "existing mapping changed $s"}}
 if {[dict size $map1] != [expr {[dict size $map0]+1}]} {fail "unexpected address map size"}
 set newcount 0;dict for {s v} $map1 {if {![dict exists $map0 $s]} {if {[lindex $v 0] != 0x83C80000} {fail "incorrect address $s $v"};incr newcount;dump [file join $out new_segment.txt] "$s $v"}}
 if {$newcount!=1} {fail "new address segment count"}
 compare_old $n0 $n1 {ps7_0_axi_periph/M09_ACLK ps7_0_axi_periph/M09_ARESETN xacp_sysctrl_0/aclk xacp_sysctrl_0/aresetn} scalar
 compare_old $i0 $i1 {} interface
 # Compare exact existing SYSCTRL address map and interface topology.
 foreach {label actual filename} [list addresses $map1 address_after.txt interfaces $i1 interfaces_after.txt] {
  set f [open [file join $pkg expected $filename] r]
  set expected [read $f];close $f
  if {[dict size $actual]!=[dict size $expected]} {fail "SYSCTRL A1 $label count"}
  dict for {k v} $expected {if {![dict exists $actual $k] || [dict get $actual $k] ne $v} {fail "SYSCTRL A1 $label mismatch $k"}}
 }
 save_bd_design
 write_bd_tcl -force [file join $out new_bd.tcl]
 dump [file join $out STAGE.txt] "PASS_PM_A2_BD"
 generate_target all $bd
 update_compile_order -fileset sources_1
 reset_run impl_1
 reset_run synth_1
 launch_runs synth_1 -jobs 4
 wait_on_run synth_1
 set st [get_property STATUS [get_runs synth_1]]
 puts "SYNTH_STATUS $st"
 if {![string match "*synth_design Complete*" $st]} {fail "synthesis incomplete: $st"}
 dump [file join $out STAGE.txt] "SYNTH_PASS"
 launch_runs impl_1 -to_step opt_design -jobs 4
 wait_on_run impl_1
 set st [get_property STATUS [get_runs impl_1]]
 puts "OPT_STATUS $st"
 if {![string match "*opt_design Complete*" $st] && $st ne "Not started place_design"} {fail "optimization incomplete: $st"}
 set dcp [file join [get_property DIRECTORY [get_runs impl_1]] zz9000_ps_wrapper_opt.dcp]
 if {![file isfile $dcp] || [file size $dcp]<1000000} {fail "optimized checkpoint missing"}
 dump [file join $out OPT_PATH.txt] [file normalize $dcp]
 dump [file join $out STAGE.txt] "OPT_PASS"
 close_project
}
if {[catch {main} err opts]} {puts stderr $err;puts stderr [dict get $opts -errorinfo];exit 2}
exit 0
