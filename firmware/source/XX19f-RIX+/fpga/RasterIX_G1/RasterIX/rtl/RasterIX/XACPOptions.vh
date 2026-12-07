// XACP RasterIX configuration for XX19f-RIX+.
// These definitions select the firmware's hardware optimizations.
// XACP_P1_LA requires XACP_P1; disabling options is intended for testing.
//
// XACP_P1     - edge walker using neighbouring pixel tests
// XACP_P1_LA  - registered edge look-ahead
// XACP_P2     - framebuffer clear using AXI bursts
// XACP_P3     - dedicated DDR command-list reader
// XACP_G      - wait for framebuffer writes before state changes
// XACP_RC     - read credits for colour and depth framebuffer readers
`ifndef XACP_OPTIONS_VH
`define XACP_OPTIONS_VH
`define XACP_P1
`define XACP_P1_LA
`define XACP_P2
`define XACP_P3
`define XACP_G
`define XACP_RC
`endif
