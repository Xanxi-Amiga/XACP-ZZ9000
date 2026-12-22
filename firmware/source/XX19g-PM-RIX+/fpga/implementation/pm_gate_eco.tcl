# Clock-enable ECO from the exact tested DRYRUN routed checkpoint.
# No synthesis, no RTL changes, no timing exceptions, no bitstream.
proc fail {s} {error "PM_GATE_ECO: $s"}
proc one {xs label} {if {[llength $xs] != 1} {fail "$label: expected 1 got [llength $xs] ($xs)"}; return [lindex $xs 0]}
proc pname {name} {return [one [get_pins -quiet -hierarchical -filter [format {NAME == "%s"} $name]] $name]}
proc leafs {p} {return [lsort -unique [get_property NAME [get_pins -quiet -leaf -of_objects [get_nets -quiet -segments -of_objects $p]]]]}
proc require_equal {a b label} {if {[lsort -unique $a] ne [lsort -unique $b]} {fail "$label mismatch"}}
proc readlist {path} {set f [open $path r]; set s [read $f]; close $f; return [split [string trim $s] \n]}
proc save {path s} {set f [open $path w]; puts $f $s; close $f}
proc verify {raw oldin oldout newin newout ce vcc gnd q before pkg} {
    set b zz9000_ps_i/pm_a2a_bufgce
    require_equal [leafs $raw] [list $raw $oldin $newin] FCLK0
    require_equal [leafs $oldout] [readlist [file join $pkg sys_leaf_routed.txt]] permanent_clock
    require_equal [leafs $newout] [concat [readlist [file join $pkg gpu_leaf_routed.txt]] [list $newout]] gpu_clock
    require_equal [leafs $ce] [concat $before [list $ce]] dynamic_CE
    require_equal [leafs $vcc] [list $vcc [pname $b/S0] [pname $b/I1] [pname $b/IGNORE1]] unchanged_high
    require_equal [leafs $gnd] [list $gnd [pname $b/CE1] [pname $b/S1] [pname $b/IGNORE0]] unchanged_low
    require_equal [leafs $q] [concat $before [list $ce]] CE_driver
    puts "CLOCK CONNECTIVITY PASS: only CE0 moved from VCC to controller Q"
}
proc main {} {
    global argv
    if {[llength $argv] != 3} {fail "usage checkpoint reviewed_report_dir output_dir"}
    lassign $argv dcp pkg out
    if {![string match 2025.2* [version -short]]} {fail "Vivado 2025.2 required"}
    open_checkpoint $dcp
    set ps zz9000_ps_i/processing_system7_0/inst
    set raw [pname "$ps/PS7_i/FCLKCLK\[0\]"]
    set oldin [pname "$ps/buffer_fclk_clk_0.FCLK_CLK_0_BUFG/I"]
    set oldout [pname "$ps/buffer_fclk_clk_0.FCLK_CLK_0_BUFG/O"]
    set b zz9000_ps_i/pm_a2a_bufgce
    set buffer [one [get_cells -quiet $b] BUFGCTRL]
    if {[get_property REF_NAME $buffer] ne "BUFGCTRL"} {fail "wrong primitive"}
    set loc [get_property LOC $buffer]
    if {$loc eq ""} {fail "unplaced BUFGCTRL"}
    set newin [pname $b/I0]; set newout [pname $b/O]; set ce [pname $b/CE0]
    set vcc [pname zz9000_ps_i/pm_a2a_vcc/P]; set gnd [pname zz9000_ps_i/pm_a2a_gnd/G]
    set q [pname zz9000_ps_i/xacp_sysctrl_0/inst/pm_ctrl/clock_ce_reg/Q]
    set c [pname zz9000_ps_i/xacp_sysctrl_0/inst/pm_ctrl/clock_ce_reg/C]
    require_equal [leafs $raw] [list $raw $oldin $newin] FCLK0_before
    require_equal [leafs $oldout] [readlist [file join $pkg sys_leaf_routed.txt]] permanent_before
    require_equal [leafs $newout] [concat [readlist [file join $pkg gpu_leaf_routed.txt]] [list $newout]] gpu_before
    if {[lsearch -exact [leafs $oldout] $c] < 0} {fail "CE register not in permanent domain"}
    require_equal [leafs $ce] [list $vcc $ce [pname $b/S0] [pname $b/I1] [pname $b/IGNORE1]] always_on_before
    require_equal [leafs $gnd] [list $gnd [pname $b/CE1] [pname $b/S1] [pname $b/IGNORE0]] unused_branch_before
    set before [leafs $q]
    if {[lsearch -exact $before $q] < 0 || [llength $before]<2} {fail "unexpected CE source fanout"}
    set drivers [get_pins -quiet -leaf -of_objects [get_nets -quiet -segments -of_objects $q] -filter {DIRECTION == OUT}]
    require_equal [get_property NAME $drivers] [list $q] CE_unique_driver
    save [file join $out CE_before.txt] [join $before \n]
    set oldnet [one [get_nets -quiet -of_objects $ce] old_CE_net]
    set newnet [one [get_nets -quiet -of_objects $q] controller_CE_net]
    disconnect_net -net $oldnet -objects [list $ce]
    connect_net -hierarchical -basename pm_a2_dynamic_ce -net $newnet -objects [list $ce]
    verify $raw $oldin $oldout $newin $newout $ce $vcc $gnd $q $before $pkg
    write_checkpoint -force [file join $out gate_connected.dcp]
    route_design -eco
    verify $raw $oldin $oldout $newin $newout $ce $vcc $gnd $q $before $pkg
    if {[get_property LOC $buffer] ne $loc} {fail "BUFGCTRL moved"}
    # AMD UG953: CE0 setup AND hold must be checked, not waived.
    # Require real timed paths from the permanent CE flip-flop to the enable pin.
    set ce_slacks {}
    foreach kind {max min} {
        report_timing -from $q -to $ce -delay_type $kind -max_paths 5 -file [file join $out CE_${kind}.rpt]
        set path [one [get_timing_paths -quiet -from $q -to $ce -delay_type $kind -max_paths 1] CE_${kind}_path]
        set slack [get_property SLACK $path]
        if {![string is double -strict $slack] || $slack < 0 || $slack > 100} {fail "CE $kind invalid slack: $slack"}
        lappend ce_slacks $slack
    }
    foreach kind {max min} {
        report_timing -delay_type $kind -max_paths 50 -nworst 1 -file [file join $out worst_${kind}_50.rpt]
    }
    report_timing_summary -report_unconstrained -file [file join $out timing_summary.rpt]
    report_route_status -file [file join $out route_status.rpt]
    report_drc -file [file join $out drc.rpt]
    report_cdc -file [file join $out cdc.rpt]
    report_bus_skew -file [file join $out bus_skew.rpt]
    report_clocks -file [file join $out clocks.rpt]
    report_clock_utilization -file [file join $out clock_utilization.rpt]
    report_clock_interaction -file [file join $out clock_interaction.rpt]
    check_timing -verbose -file [file join $out check_timing.rpt]
    report_utilization -hierarchical -file [file join $out utilization.rpt]
    set wns [get_property SLACK [one [get_timing_paths -delay_type max -max_paths 1] global_setup]]
    set whs [get_property SLACK [one [get_timing_paths -delay_type min -max_paths 1] global_hold]]
    if {$wns < 0 || $whs < 0} {fail "negative global timing"}
    write_xdc -force [file join $out constraints.xdc]
    write_checkpoint -force [file join $out gate_routed.dcp]
    save [file join $out RESULT.txt] "PM_GATE_ROUTED_REVIEW_REQUIRED\nWNS=$wns\nWHS=$whs\nCE_SETUP=[lindex $ce_slacks 0]\nCE_HOLD=[lindex $ce_slacks 1]\nNO_BITSTREAM\nNO_BOOT"
    puts [readlist [file join $out RESULT.txt]]
}
if {[catch {main} err opts]} {puts stderr $err; puts stderr [dict get $opts -errorinfo]; exit 2}
exit 0
