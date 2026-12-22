# A2a ECO revision 2: native 7-series BUFGCTRL, CE0 fixed high.
# Clock-only ECO; no RTL, BD, FSBL, firmware or bitstream edits.
proc fail {msg} {error "A2A_ECO: $msg"}
proc one {xs label} {if {[llength $xs] != 1} {fail "$label: expected 1, got [llength $xs] ($xs)"}; return [lindex $xs 0]}
proc pname {name} {return [one [get_pins -quiet -hierarchical -filter [format {NAME == "%s"} $name]] $name]}
proc leafs {p} {
    set nets [get_nets -quiet -segments -of_objects $p]
    if {![llength $nets]} {fail "no connected nets for $p"}
    return [lsort -unique [get_property NAME [get_pins -quiet -leaf -of_objects $nets]]]
}
proc savetext {p s} {set f [open $p w]; puts $f $s; close $f}
proc minus {a b} {set d [dict create]; foreach x $b {dict set d $x 1}; set r {}; foreach x $a {if {![dict exists $d $x]} {lappend r $x}}; return [lsort -unique $r]}
proc require_equal {a b label} {
    if {[lsort -unique $a] ne [lsort -unique $b]} {fail "$label differs: missing [llength [minus $b $a]], added [llength [minus $a $b]]"}
}
# Only the already diagnosed Vivado reset-register replication is permitted.
# No missing original leaf, no GPU change, and no unknown additions.
proc qualify_reset_replicas {actual original out} {
    set missing [minus $original $actual]
    set added [minus $actual $original]
    savetext [file join $out permanent_missing.txt] [join $missing \n]
    savetext [file join $out permanent_added.txt] [join $added \n]
    if {[llength $missing]} {fail "permanent clock lost pins: $missing"}
    foreach name $added {
        if {![regexp {^zz9000_ps_i/proc_sys_reset_0/U0/ACTIVE_LOW_PR_OUT_DFF\[0\]\.FDRE_PER_N_replica(_[0-9]+)?/C$} $name]} {fail "unreviewed permanent clock addition: $name"}
        set rp [pname $name]
        set rc [one [get_cells -quiet -of_objects $rp] reset_replica]
        if {[get_property REF_NAME $rc] ne "FDRE" || [get_property REF_PIN_NAME $rp] ne "C" || [get_property ORIG_CELL_NAME $rc] ne {ACTIVE_LOW_PR_OUT_DFF[0].FDRE_PER_N}} {fail "unreviewed reset replica metadata: $name"}
        puts "APPROVED_RESET_REPLICA $name"
    }
    return [lsort -unique $actual]
}
proc check_clocks {raw oldout newin newout newce vccout gndout highpins lowpins expected_gpu expected_sys expected_raw} {
    require_equal [leafs $raw] [concat $expected_raw [list $newin]] raw_clock
    require_equal [leafs $oldout] $expected_sys permanent_clock
    require_equal [leafs $newout] [concat $expected_gpu [list $newout]] gpu_clock
    require_equal [leafs $newce] [concat $highpins [list $vccout]] BUFGCTRL_high
    require_equal [leafs [lindex $lowpins 0]] [concat $lowpins [list $gndout]] BUFGCTRL_low
    puts "CLOCK CONNECTIVITY PASS: [llength $expected_gpu] GPU leaf pins, [expr {[llength $expected_sys]-1}] remaining permanent leaf pins"
}
proc main {} {
    global argv
    if {[llength $argv] != 4} {fail "usage: eco.tcl checkpoint report_dir place_directive route_directive"}
    lassign $argv dcp out pd rd
    if {$pd ni {Explore ExtraTimingOpt ExtraNetDelay_high WLDrivenBlockPlacement AltSpreadLogic_high ExtraPostPlacementOpt}} {fail "unsupported placer $pd"}
    if {$rd ni {Explore NoTimingRelaxation AlternateCLBRouting}} {fail "unsupported router $rd"}
    if {![string match 2025.2* [version -short]]} {fail "Vivado 2025.2 required"}
    open_checkpoint $dcp
    set prefix zz9000_ps_i/RasterIX_0/
    set ps zz9000_ps_i/processing_system7_0/inst
    set raw [pname "$ps/PS7_i/FCLKCLK\[0\]"]
    set oldin [pname "$ps/buffer_fclk_clk_0.FCLK_CLK_0_BUFG/I"]
    set oldout [pname "$ps/buffer_fclk_clk_0.FCLK_CLK_0_BUFG/O"]
    set gp [pname zz9000_ps_i/RasterIX_0/aclk]
    set parent [one [get_nets -quiet -boundary_type upper -of_objects $gp] gpu_parent_clock]
    set inner [one [get_nets -quiet -boundary_type lower -of_objects $gp] gpu_internal_clock]
    set rawnet [one [get_nets -quiet -of_objects $raw] FCLK0_raw_net]
    set raw_before [leafs $raw]
    require_equal $raw_before [list $raw $oldin] original_raw_clock
    set before [leafs $oldout]
    set gpu {}; set sys {}
    foreach p $before {if {[string match ${prefix}* $p]} {lappend gpu $p} else {lappend sys $p}}
    if {[llength $gpu] < 10000 || [llength $sys] < 1000} {fail "unexpected original clock fanout GPU=[llength $gpu] sys=[llength $sys]"}
    set management {}; foreach p $sys {if {[string match zz9000_ps_i/xacp_sysctrl_0/* $p]} {lappend management $p}}
    if {![llength $management]} {fail "SYSCTRL missing from permanent FCLK0 fanout"}
    savetext [file join $out sysctrl_leaf_before.txt] [join $management \n]
    set gpu_internal [lsort -unique [get_property NAME [get_pins -quiet -leaf -of_objects $inner]]]
    # The upper/lower net identification is logged; full leaf membership is verified after ECO.
    savetext [file join $out original_clock.txt] "raw=$rawnet\nupper=$parent\nlower=$inner\nGPU=[llength $gpu]\nSYS=[llength $sys]\ninternal_direct_leaf=[llength $gpu_internal]"
    savetext [file join $out gpu_leaf_before.txt] [join $gpu \n]
    savetext [file join $out sys_leaf_before.txt] [join $sys \n]
    report_clocks -file [file join $out clocks_before.rpt]
    set basecell zz9000_ps_i/pm_a2a_bufgce
    set vcccell zz9000_ps_i/pm_a2a_vcc
    set gated zz9000_ps_i/pm_a2a_gpu_clk
    set cenet zz9000_ps_i/pm_a2a_ce_high
    set gndcell zz9000_ps_i/pm_a2a_gnd
    set lownet zz9000_ps_i/pm_a2a_ctrl_low
    create_cell -reference BUFGCTRL $basecell
    set_property PRESELECT_I0 TRUE [get_cells $basecell]
    set_property PRESELECT_I1 FALSE [get_cells $basecell]
    set_property INIT_OUT 0 [get_cells $basecell]
    create_cell -reference VCC $vcccell
    create_cell -reference GND $gndcell
    create_net $gated
    create_net $cenet
    create_net $lownet
    set newin [pname $basecell/I0]; set newout [pname $basecell/O]
    set newce [pname $basecell/CE0]; set vccout [pname $vcccell/P]
    set gndout [pname $gndcell/G]
    set highpins [list $newce [pname $basecell/S0] [pname $basecell/I1] [pname $basecell/IGNORE1]]
    set lowpins [list [pname $basecell/S1] [pname $basecell/CE1] [pname $basecell/IGNORE0]]
    set_property DONT_TOUCH true [get_cells $basecell]
    connect_net -net [get_nets $cenet] -objects [concat $highpins [list $vccout]]
    connect_net -net [get_nets $lownet] -objects [concat $lowpins [list $gndout]]
    connect_net -hierarchical -basename pm_a2a_raw_fclk0 -net $rawnet -objects [list $newin]
    # Disconnect ONLY the upper side of the GPU input; leave its internal fanout intact.
    disconnect_net -net $parent -objects [list $gp]
    connect_net -net [get_nets $gated] -objects [list $newout]
    connect_net -hierarchical -net [get_nets $gated] -objects [list $gp]
    check_clocks $raw $oldout $newin $newout $newce $vccout $gndout $highpins $lowpins $gpu $sys $raw_before
    report_clocks -file [file join $out clocks_eco.rpt]
    write_checkpoint -force [file join $out A2a_eco_unplaced.dcp]
    savetext [file join $out STAGE.txt] "CLOCK_ECO_CONNECTED"
    # Original timing constraints retained; no false paths, CDC overrides or clock-routing overrides added.
    place_design -directive $pd
    write_checkpoint -force [file join $out A2a_eco_placed.dcp]
    savetext [file join $out STAGE.txt] "PLACED"
    set sys_placed [qualify_reset_replicas [leafs $oldout] $sys $out]
    check_clocks $raw $oldout $newin $newout $newce $vccout $gndout $highpins $lowpins $gpu $sys_placed $raw_before
    route_design -directive $rd
    write_checkpoint -force [file join $out A2a_eco_routed.dcp]
    savetext [file join $out STAGE.txt] "ROUTED"
    check_clocks $raw $oldout $newin $newout $newce $vccout $gndout $highpins $lowpins $gpu $sys_placed $raw_before
    savetext [file join $out sys_leaf_routed.txt] [join $sys_placed \n]
    savetext [file join $out gpu_leaf_routed.txt] [join $gpu \n]
    report_clocks -file [file join $out clocks_routed.rpt]
    report_clock_utilization -file [file join $out clock_utilization.rpt]
    report_clock_interaction -file [file join $out clock_interaction.rpt]
    report_timing_summary -report_unconstrained -file [file join $out timing_summary.rpt]
    report_route_status -file [file join $out route_status.rpt]
    report_drc -file [file join $out drc.rpt]
    report_utilization -hierarchical -file [file join $out utilization.rpt]
    report_cdc -file [file join $out cdc.rpt]
    report_bus_skew -file [file join $out bus_skew.rpt]
    check_timing -verbose -file [file join $out check_timing.rpt]
    set setup [one [get_timing_paths -delay_type max -max_paths 1] setup_path]
    set hold [one [get_timing_paths -delay_type min -max_paths 1] hold_path]
    set wns [get_property SLACK $setup]; set whs [get_property SLACK $hold]
    savetext [file join $out RESULT.txt] "ROUTED_REVIEW_REQUIRED\nWNS=$wns\nWHS=$whs\nNO_BITSTREAM\nNO_BOOT"
    puts "ROUTED_REVIEW_REQUIRED WNS=$wns WHS=$whs"
    if {$wns < 0 || $whs < 0} {fail "negative setup/hold slack: WNS=$wns WHS=$whs"}
}
if {[catch {main} err opts]} {puts stderr $err; puts stderr [dict get $opts -errorinfo]; exit 2}
exit 0
