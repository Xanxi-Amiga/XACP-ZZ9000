// SPDX-License-Identifier: GPL-3.0-or-later
// XACP P3: dedicated reader for DDR display lists (FrameStreamingCore operation MEM -> ST1).
// Sits in front of the FrameStreamingCore command input.  Every other operation is passed through
// untouched; a MEM -> ST1 operation is taken out of the stream and served here: the same 64-byte
// read bursts at the same addresses, but issued ahead of the data instead of one at a time.
// The reads go through XACPCommandReadCredit unchanged, so every beat is reserved before its
// address is issued and RREADY of the shared read channel never depends on the parser (G4C C1).
module XACPListReader #(
    parameter ADDR_WIDTH = 32
) (
    input  wire                         aclk,
    input  wire                         resetn,
    output wire pm_diag_list,
    // command words from the FIFO
    input  wire                         s_tvalid,
    output wire                         s_tready,
    input  wire [31 : 0]                s_tdata,
    input  wire                         s_tlast,
    // to the FrameStreamingCore command input
    output wire                         f_tvalid,
    input  wire                         f_tready,
    output wire [31 : 0]                f_tdata,
    output wire                         f_tlast,
    input  wire                         fsc_out_hs,     // a word left the FrameStreamingCore towards the parser
    // list words to the parser
    output reg                          sel,
    output wire                         c_tvalid,
    input  wire                         c_tready,
    output wire [31 : 0]                c_tdata,
    output wire                         c_tlast,
    // 64-bit read requester (in front of XACPCommandReadCredit)
    output reg                          active,
    output reg  [ADDR_WIDTH - 1 : 0]    araddr,
    output wire                         arvalid,
    input  wire                         arready,
    input  wire [63 : 0]                rdata,
    input  wire                         rvalid,
    output wire                         rready
);
    localparam H = 0, PA = 1, PP = 2, LA = 3, LW = 4, LR = 5;
    reg  [ 2 : 0]   state;
    reg  [25 : 0]   pay, st1w, wordsLeft;
    reg  [27 : 0]   bytes;
    reg  [21 : 0]   burstsLeft;
    reg  [24 : 0]   beatsLeft;
    reg  [27 : 0]   pending;
    reg  [63 : 0]   hold;
    reg  [ 1 : 0]   have;
    reg             settle;
    wire isNop  = (s_tdata[31 : 28] == 4'h0);
    wire isList = (s_tdata[31 : 30] == 2'h2) && (s_tdata[29 : 28] == 2'h3) && (s_tdata[27 : 2] != 0);
    wire pass   = ((state == H) && !isList) || (state == PA) || (state == PP);
    assign f_tvalid = pass && s_tvalid;
    assign f_tdata  = s_tdata;
    assign f_tlast  = s_tlast;
    assign s_tready = pass ? f_tready : ((state == H) || (state == LA));
    wire s_hs = s_tvalid && s_tready;
    assign arvalid  = (state == LR) && (burstsLeft != 0);
    wire outHs      = c_tvalid && c_tready;
    assign c_tvalid = (state == LR) && (have != 0) && (wordsLeft != 0);
    assign c_tdata  = (have == 2) ? hold[31 : 0] : hold[63 : 32];
    assign c_tlast  = (wordsLeft == 1);
    assign rready   = (state == LR) && ((have == 0) || ((have == 1) && (outHs || (wordsLeft == 0))));
    wire rHs        = rvalid && rready;
    always @(posedge aclk)
    begin
        if (!resetn)
        begin
            state <= H; sel <= 0; active <= 0; pending <= 0; have <= 0; settle <= 0;
        end
        else
        begin : fsm
            reg [27 : 0] p;
            p = pending - (fsc_out_hs ? 28'd1 : 28'd0);
            case (state)
            H:
                if (s_hs)
                begin
                    bytes <= s_tdata[27 : 0];
                    pay   <= (s_tdata[29 : 28] == 2'h1) ? s_tdata[27 : 2] : 26'd0;
                    st1w  <= (s_tdata[31 : 30] == 2'h2) ? s_tdata[27 : 2] : 26'd0;
                    if (isList) state <= LA;
                    else if (!isNop) state <= PA;
                end
            PA:
                if (s_hs)
                begin
                    p = p + { 2'b0, st1w };
                    state <= (pay != 0) ? PP : H;
                end
            PP:
                if (s_hs)
                begin
                    pay <= pay - 26'd1;
                    if (pay == 1) state <= H;
                end
            LA:
                if (s_hs)
                begin
                    araddr <= s_tdata[ADDR_WIDTH - 1 : 0];
                    settle <= 0;
                    state <= LW;
                end
            LW:     // everything queued before the list has left the FrameStreamingCore, which waits for a command
                begin
                    settle <= (pending == 0) && f_tready && !fsc_out_hs;
                    if (settle && (pending == 0) && f_tready && !fsc_out_hs)
                    begin
                        wordsLeft <= bytes[27 : 2];
                        burstsLeft <= (bytes + 28'd63) >> 6;
                        beatsLeft <= { ((bytes + 28'd63) >> 6), 3'b000 };
                        have <= 0; sel <= 1; active <= 1;
                        state <= LR;
                    end
                end
            LR:
                begin
                    if (arvalid && arready)
                    begin
                        araddr <= araddr + 64;
                        burstsLeft <= burstsLeft - 22'd1;
                    end
                    if (outHs) wordsLeft <= wordsLeft - 26'd1;
                    if (rHs)
                    begin
                        hold <= rdata; have <= 2; beatsLeft <= beatsLeft - 25'd1;
                    end
                    else if (outHs || ((have != 0) && (wordsLeft == 0))) have <= have - 2'd1;
                    if ((wordsLeft == 0) && (beatsLeft == 0) && (burstsLeft == 0) && (have == 0))
                    begin
                        sel <= 0; active <= 0; state <= H;
                    end
                end
            default: state <= H;
            endcase
            pending <= p;
        end
    end

    // XACP PM A1 passive diagnostics (NOT a sleep qualification).
    assign pm_diag_list = (state == H) && !active && !sel && (pending == 0)
        && (have == 0) && !s_tvalid && !arvalid && !c_tvalid && !rvalid;
endmodule
