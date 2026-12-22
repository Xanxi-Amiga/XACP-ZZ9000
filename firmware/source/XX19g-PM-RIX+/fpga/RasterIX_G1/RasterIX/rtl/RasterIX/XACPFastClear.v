// SPDX-License-Identifier: GPL-3.0-or-later
// XACP P2: framebuffer memset written as full AXI beats in bursts of up to 16.
// Writes exactly the bytes FramebufferWriterClear -> FramebufferScissor -> FramebufferWriterStrobeGen ->
// FramebufferMMU -> FramebufferPacker would write: rows ystart..yend-1, pixels xstart..xend-1,
// index = (yres-1-y)*xres + x, byte strobes = confMask per pixel.  The configuration is latched when
// the command starts; applied returns only when every write response has been received.
module XACPFastClear #(
    parameter DATA_WIDTH = 64,
    parameter ADDR_WIDTH = 32,
    parameter STRB_WIDTH = DATA_WIDTH / 8,
    parameter X_BIT_WIDTH = 11,
    parameter Y_BIT_WIDTH = 11,
    parameter PIXEL_WIDTH = 16,
    localparam PB = PIXEL_WIDTH / 8,
    localparam PB_LG = $clog2(PIXEL_WIDTH / 8),
    localparam BEAT_LG = $clog2(DATA_WIDTH / 8),
    localparam INDEX_WIDTH = X_BIT_WIDTH + Y_BIT_WIDTH
) (
    input  wire                         aclk,
    input  wire                         resetn,
    input  wire [ADDR_WIDTH - 1 : 0]    confAddr,
    input  wire                         confEnableScissor,
    input  wire [X_BIT_WIDTH - 1 : 0]   confScissorStartX,
    input  wire [Y_BIT_WIDTH - 1 : 0]   confScissorStartY,
    input  wire [X_BIT_WIDTH - 1 : 0]   confScissorEndX,
    input  wire [Y_BIT_WIDTH - 1 : 0]   confScissorEndY,
    input  wire [X_BIT_WIDTH - 1 : 0]   confXResolution,
    input  wire [Y_BIT_WIDTH - 1 : 0]   confYResolution,
    input  wire [PB - 1 : 0]            confMask,
    input  wire [PIXEL_WIDTH - 1 : 0]   confClearColor,
    input  wire                         apply,
    output reg                          applied,
    input  wire                         quiet,      // the pixel write path holds nothing and has no response outstanding
    output reg                          busy,       // this module owns the AXI write channels
    output reg  [ADDR_WIDTH - 1 : 0]    awaddr,
    output reg  [ 7 : 0]                awlen,
    output reg                          awvalid,
    input  wire                         awready,
    output wire [DATA_WIDTH - 1 : 0]    wdata,
    output wire [STRB_WIDTH - 1 : 0]    wstrb,
    output wire                         wlast,
    output reg                          wvalid,
    input  wire                         wready,
    input  wire                         bvalid
);
    localparam S_IDLE = 0, S_WAIT = 1, S_ROW0 = 2, S_ROW1 = 3, S_AW = 4, S_NEXT = 6, S_DRAIN = 7, S_DONE = 8,
               S_END = 9, S_LAST = 10, S_INIT = 11;
    reg  [ 3 : 0]               state;
    reg  [X_BIT_WIDTH - 1 : 0]  xs, xe, xres;
    reg  [Y_BIT_WIDTH - 1 : 0]  ys, ye, yres, y;
    reg  [PB - 1 : 0]           mask;
    reg  [PIXEL_WIDTH - 1 : 0]  color;
    reg  [ADDR_WIDTH - 1 : 0]   base, startb, endb, cur, aptr;
    reg  [ 4 : 0]               q0, q1;
    reg  [ 1 : 0]               qn;
    reg                         aDone;
    reg  [INDEX_WIDTH - 1 : 0]  idx, len;
    reg                         whole;
    reg  [ 4 : 0]               cnt;
    reg  [ 7 : 0]               outstanding;
    wire [ADDR_WIDTH - 1 : 0]   endm1 = endb - 1;
    wire [ADDR_WIDTH - BEAT_LG - 1 : 0] curBeat = aptr[ADDR_WIDTH - 1 : BEAT_LG];
    // B2: row setup, burst planning and address advancement use separate registers.
    reg [ADDR_WIDTH - BEAT_LG - 1 : 0] lastBeat;
    reg [ADDR_WIDTH - BEAT_LG - 1 : 0] remBeats; // beats after aptr, valid until final burst
    reg [4:0] plannedBurst;
    reg plannedLast, planValid;
    wire popBurst = !wvalid && (qn != 0) && (cnt == 0);
    wire [12 - BEAT_LG : 0]             to4k = { 1'b1, { (12 - BEAT_LG) { 1'b0 } } } - { 1'b0, aptr[11 : BEAT_LG] };   // beats up to the 4 KiB boundary
    wire [ 4 : 0] nA = (remBeats >= 15) ? 5'd16 : (remBeats[4 : 0] + 5'd1);
    wire [ 4 : 0] nBurst = (to4k < { { (8 - BEAT_LG) { 1'b0 } }, nA }) ? to4k[4 : 0] : nA;
    wire [Y_BIT_WIDTH - 1 : 0]  ypos = (yres - { { (Y_BIT_WIDTH - 1) { 1'b0 } }, 1'b1 }) - y;
    genvar i;
    generate
        for (i = 0; i < STRB_WIDTH; i = i + 1)
        begin : lanes
            wire [ADDR_WIDTH - 1 : 0] a = { cur[ADDR_WIDTH - 1 : BEAT_LG], { BEAT_LG { 1'b0 } } } + i;
            assign wstrb[i] = (a >= startb) && (a < endb) && mask[i % PB];
            assign wdata[i * 8 +: 8] = color[(i % PB) * 8 +: 8];
        end
    endgenerate
    assign wlast = (cnt == 1);   // cnt = beats left in the burst being written
    always @(posedge aclk)
    begin
        if (!resetn)
        begin
            state <= S_IDLE; applied <= 1; busy <= 0; awvalid <= 0; wvalid <= 0; outstanding <= 0;
        end
        else
        begin
            outstanding <= outstanding + ((awvalid && awready) ? 8'd1 : 8'd0) - ((bvalid && busy && (outstanding != 0)) ? 8'd1 : 8'd0);
            case (state)
            S_IDLE:
                if (apply)
                begin
                    applied <= 0;
                    xs <= confEnableScissor ? confScissorStartX : { X_BIT_WIDTH { 1'b0 } };
                    xe <= confEnableScissor ? confScissorEndX : confXResolution;
                    ys <= confEnableScissor ? confScissorStartY : { Y_BIT_WIDTH { 1'b0 } };
                    ye <= confEnableScissor ? confScissorEndY : confYResolution;
                    xres <= confXResolution; yres <= confYResolution; mask <= confMask; color <= confClearColor; base <= confAddr;
                    state <= S_WAIT;
                end
            S_WAIT:
                if (quiet)
                begin
                    // full-width rows inside the buffer are one contiguous range, lowest address = row ye-1
                    whole <= (xs == 0) && (xe == xres) && (ye <= yres);
                    y <= ((xs == 0) && (xe == xres) && (ye <= yres)) ? (ye - { { (Y_BIT_WIDTH - 1) { 1'b0 } }, 1'b1 }) : ys;
                    if ((xe <= xs) || (ye <= ys) || (mask == 0)) state <= S_DRAIN;
                    else begin busy <= 1; state <= S_ROW0; end
                end
            S_ROW0:
                begin
                    idx <= (ypos * xres) + { { (INDEX_WIDTH - X_BIT_WIDTH) { 1'b0 } }, xs };
                    len <= whole ? ((ye - ys) * xres) : { { (INDEX_WIDTH - X_BIT_WIDTH) { 1'b0 } }, (xe - xs) };
                    state <= S_ROW1;
                end
            S_ROW1:
                begin : row1
                    reg [ADDR_WIDTH - 1 : 0] s;
                    s = ({ { (ADDR_WIDTH - INDEX_WIDTH) { 1'b0 } }, idx } << PB_LG) + base;
                    startb <= s;
                    cur <= { s[ADDR_WIDTH - 1 : BEAT_LG], { BEAT_LG { 1'b0 } } };
                    aptr <= { s[ADDR_WIDTH - 1 : BEAT_LG], { BEAT_LG { 1'b0 } } };
                    aDone <= 0; qn <= 0; cnt <= 0;
                    planValid <= 0;
                    state <= S_END;
                end
            S_END:
                begin
                    endb <= startb + ({ { (ADDR_WIDTH - INDEX_WIDTH) { 1'b0 } }, len } << PB_LG);
                    state <= S_LAST;
                end
            S_LAST:
                begin
                    lastBeat <= endm1[ADDR_WIDTH - 1 : BEAT_LG];
                    state <= S_INIT;
                end
            S_INIT:
                begin
                    remBeats <= lastBeat - curBeat;
                    state <= S_AW;
                end
            S_AW:   // S_AW = run: addresses are issued up to two bursts ahead of the data
                begin : run
                    reg [ 1 : 0] q;
                    q = qn;
                    if (awvalid && awready) awvalid <= 0;
                    if (!aDone && !planValid)
                    begin
                        plannedBurst <= nBurst;
                        plannedLast <= ({ { (ADDR_WIDTH - BEAT_LG - 5) { 1'b0 } }, nBurst } > remBeats);
                        planValid <= 1;
                    end
                    // Do not push and pop the two-entry queue on the same edge.
                    // A simultaneous push at qn=1 in B1 could copy stale q1 into q0.
                    if ((!awvalid || awready) && !aDone && planValid && (qn != 2) && !popBurst)
                    begin
                        awaddr <= aptr; awlen <= { 3'b0, plannedBurst } - 8'd1; awvalid <= 1;
                        if (qn == 0) q0 <= plannedBurst; else q1 <= plannedBurst;
                        q = q + 2'd1;
                        aptr <= aptr + ({ { (ADDR_WIDTH - 5) { 1'b0 } }, plannedBurst } << BEAT_LG);
                        if (!plannedLast)
                            remBeats <= remBeats - {{(ADDR_WIDTH - BEAT_LG - 5){1'b0}}, plannedBurst};
                        aDone <= plannedLast;
                        planValid <= 0;
                    end
                    if (popBurst)
                    begin
                        cnt <= q0; q0 <= q1; q = q - 2'd1; wvalid <= 1;
                    end
                    else if (wvalid && wready)
                    begin
                        cur <= cur + (1 << BEAT_LG);
                        cnt <= cnt - 5'd1;
                        if (cnt == 1) wvalid <= 0;
                    end
                    qn <= q;
                    if (aDone && (qn == 0) && (cnt == 0) && !wvalid && !awvalid) state <= S_NEXT;
                end
            S_NEXT:
                if (whole || ((y + { { (Y_BIT_WIDTH - 1) { 1'b0 } }, 1'b1 }) == ye)) state <= S_DRAIN;
                else begin y <= y + { { (Y_BIT_WIDTH - 1) { 1'b0 } }, 1'b1 }; state <= S_ROW0; end
            S_DRAIN:
                if ((outstanding == 0) && !awvalid && !wvalid)
                begin
                    busy <= 0; state <= S_DONE;
                end
            S_DONE:
                if (!apply)
                begin
                    applied <= 1; state <= S_IDLE;
                end
            default: state <= S_IDLE;
            endcase
        end
    end
endmodule
