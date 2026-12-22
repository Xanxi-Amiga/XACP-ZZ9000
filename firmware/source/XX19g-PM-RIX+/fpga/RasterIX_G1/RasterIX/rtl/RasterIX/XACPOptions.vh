// XACP RasterIX performance options, XX19f-RIX.
//
// One `define per optimisation.  Each one is independent of the others: comment a line out (or let
// Build-XX19f-RIX.ps1 regenerate this file with -Disable) and the corresponding logic is replaced by
// the original XX19d-RIX logic.  With every line commented out the core is the original core, clock
// for clock.  This file is included by every source file that tests one of these names.
//
//   XACP_P1     edge walker without search clocks (the attribute interpolator is untouched)
//   XACP_P1_LA  look-ahead registers for XACP_P1: same clocks and pixels, shorter combinational paths,
//               about 430 flip-flops more.  Has no effect without XACP_P1.
//   XACP_P2     framebuffer clear by full AXI bursts
//   XACP_P3     dedicated reader for the DDR command lists
//   XACP_G      write guard: state changes wait until every framebuffer write is acknowledged
//   XACP_RC     read credit on the colour and depth framebuffer readers
`ifndef XACP_OPTIONS_VH
`define XACP_OPTIONS_VH
`define XACP_P1
`define XACP_P1_LA
`define XACP_P2
`define XACP_P3
`define XACP_G
`define XACP_RC
`endif
