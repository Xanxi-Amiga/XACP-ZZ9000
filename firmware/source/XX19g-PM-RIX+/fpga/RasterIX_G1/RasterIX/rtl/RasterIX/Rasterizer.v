// RasterIX
// https://github.com/ToNi3141/RasterIX
// Copyright (c) 2023 ToNi3141

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

// Rasterizes a triangle by using increments and an edge walking algorithm.
// The edge walker searches for the left edge. When it is found, the position of the left edge is stored (push).
// Then the edge walker walks to the right edge.
// When the right edge is found, the increments are reset (pop) to the start of the edge.
// Then the y increment is applied.
// Then the left edge is searched again.
// When it starts from the beginning again, the edge walker searches for the right edge and so on...
// Note: Normally we can assume that after the y increment, we are inside or left of the triangle.
//      When inside: We walk to the left till the left edge is found
//      When outside: We walk to the right till the left edge is found
// But sometimes: We are after a y increment on the right side of the triangle. Therefore, when no edge is found when walking,
// the edge walker tries the other direction from the stored position, just to make sure we find
// the triangle. If still no triangle is found, a additional y increment is applied.

// The output is a stream of pixels and commands.
// m_rr_tlast: Is true when the algorithm terminates.
// m_rr_tready: Stalls the rasterizer when it is false.
// m_rr_tvalid: Is true when the algorithm runs and streams data. True does not mean, that it is inside a triangle, true 
//      only means that the rasterizer streams meaningful data.
// m_rr_tpixel: It is only true, when the edge walker is inside a triangle and false outside except for the last pixel.
//      The last pixel can be outside of the bounding box and is used, together with m_rr_tkeep to flush the pipeline.
// m_rr_tkeep: Marks a hidden pixel. When m_rr_tkeep and m_rr_tpixel are true, a pixel must be drawn. If m_rr_tkeep is false,
//      then the pixel must not be written to the framebuffer. It is used to flush the pipeline.
// m_rr_tbbx: x position in the bounding box.
// m_rr_tbby: y position in the bounding box.
// m_rr_tspx: x position on the screen.
// m_rr_tspy: y position on the screen.
// m_rr_tindex: Pixel address in the framebuffer.
// m_rr_tcmd: Command to an incremental interpolator. When calculating the attributes (color, tex coords, ...) via increments,
//      then this cmd can be used. It informs the interpolator to do a x inc/dec or a y inc. It needs to be synchronous
//      with the rasterizer.
//      Typically when m_rr_tpixel and m_rr_tvalid is true, a pixel can be drawn. It is expected that the the current attributes
//      can be used. The attributes of the current m_rr_tcmd a needed for the attributes in the next cycle. So a single cycle
//      interpolator can run in parallel to the perspective correction.
`include "XACPOptions.vh"

module Rasterizer
#(
    `include "RasterizerCommands.vh"

    // The maximum size of the screen in power of two
    parameter X_BIT_WIDTH = 11,
    parameter Y_BIT_WIDTH = 11,

    parameter INDEX_WIDTH = 14,

    parameter LINE_MODE = 0,

    localparam ATTRIBUTE_SIZE = 32,

    localparam KEEP_WIDTH = 1
)
(
    input wire                              clk,
    input wire                              reset,
    
    // Rasterizer Control
    output reg                              rasterizerRunning,
    input  wire                             startRendering,

    // Rasterizer config
    input  wire [Y_BIT_WIDTH - 1 : 0]       yOffset,
    input  wire [X_BIT_WIDTH - 1 : 0]       xResolution,
    input  wire [Y_BIT_WIDTH - 1 : 0]       yResolution,

    // Triangle Attributes
    input  wire [ATTRIBUTE_SIZE - 1 : 0]    bbStart,
    input  wire [ATTRIBUTE_SIZE - 1 : 0]    bbEnd,
    input  wire [ATTRIBUTE_SIZE - 1 : 0]    w0,
    input  wire [ATTRIBUTE_SIZE - 1 : 0]    w1,
    input  wire [ATTRIBUTE_SIZE - 1 : 0]    w2,
    input  wire [ATTRIBUTE_SIZE - 1 : 0]    w0IncX,
    input  wire [ATTRIBUTE_SIZE - 1 : 0]    w1IncX,
    input  wire [ATTRIBUTE_SIZE - 1 : 0]    w2IncX,
    input  wire [ATTRIBUTE_SIZE - 1 : 0]    w0IncY,
    input  wire [ATTRIBUTE_SIZE - 1 : 0]    w1IncY,
    input  wire [ATTRIBUTE_SIZE - 1 : 0]    w2IncY,

    // Fragment Stream
    output reg                              m_rr_tvalid,
    input  wire                             m_rr_tready,
    output reg                              m_rr_tlast,
    output reg                              m_rr_tpixel,
    output reg  [X_BIT_WIDTH - 1 : 0]       m_rr_tbbx,
    output reg  [Y_BIT_WIDTH - 1 : 0]       m_rr_tbby,
    output reg  [X_BIT_WIDTH - 1 : 0]       m_rr_tspx,
    output reg  [Y_BIT_WIDTH - 1 : 0]       m_rr_tspy,
    output reg  [INDEX_WIDTH - 1 : 0]       m_rr_tindex,
    output reg  [KEEP_WIDTH - 1 : 0]        m_rr_tkeep,
    output reg  [RR_CMD_SIZE - 1 : 0]       m_rr_tcmd
);
    localparam BB_X_POS = 0;
    localparam BB_Y_POS = 16;

    // Rasterizer main state machine
    localparam RASTERIZER_WAITFORCOMMAND = 0;
    localparam RASTERIZER_INIT = 1;
    localparam RASTERIZER_TEST = 2;

    // Rasterizer edge walker state machine
    localparam RASTERIZER_EDGEWALKER_SEARCH_LEFT_EDGE = 0;
    localparam RASTERIZER_EDGEWALKER_WALK_OUT = 1;
    localparam RASTERIZER_EDGEWALKER_WALK = 2;
    localparam RASTERIZER_EDGEWALKER_YINC = 3;
    localparam RASTERIZER_EDGEWALKER_INIT = 4;
    localparam RASTERIZER_EDGEWALKER_SEARCH_RIGHT_EDGE = 5;

    // Rasterizer variables
    reg  [ 5 : 0]                   rasterizerState;
    reg  [Y_BIT_WIDTH - 1 : 0]      y;
    reg  [Y_BIT_WIDTH - 1 : 0]      yScreen;
    reg  [Y_BIT_WIDTH - 1 : 0]      yScreenEnd;
    reg  [Y_BIT_WIDTH - 1 : 0]      lineBBStart;
    reg  [X_BIT_WIDTH - 1 : 0]      x;
    reg  [X_BIT_WIDTH - 1 : 0]      xStack;
    reg  [ATTRIBUTE_SIZE - 1 : 0]   regW0;
    reg  [ATTRIBUTE_SIZE - 1 : 0]   regW1;
    reg  [ATTRIBUTE_SIZE - 1 : 0]   regW2;
    reg  [ATTRIBUTE_SIZE - 1 : 0]   regW0Stack;
    reg  [ATTRIBUTE_SIZE - 1 : 0]   regW1Stack;
    reg  [ATTRIBUTE_SIZE - 1 : 0]   regW2Stack;

    wire isInTriangle = !(regW0[31] | regW1[31] | regW2[31]);
    wire isInTriangleAndInBounds = isInTriangle && (x < bbEnd[BB_X_POS +: X_BIT_WIDTH]) && (x >= bbStart[BB_X_POS +: X_BIT_WIDTH]);
    
    // Edge walker variables
    reg  [ 5 : 0] edgeWalkingState;
`ifdef XACP_P1
    // XACP P1: the same test one pixel to the left and to the right, and the direction an outside position asks for
    localparam EW2_LINE = 0;
    localparam EW2_WALK = 1;
    localparam EW2_YINC = 2;
    reg  [ 1 : 0] lineDir;      // 0: nothing yet on this line, 1: searching to the right, 2: to the left
    reg  [X_BIT_WIDTH - 1 : 0] lineLeftX, finX;
    reg  [Y_BIT_WIDTH - 1 : 0] finY;
    reg  lineHasPix, anyLine;
`ifdef XACP_P1_LA
    // XACP P1_LA: the edge functions and the column one pixel to the right (P) and to the left (M) are kept
    // in registers, updated with the position, so that the walker decides from register outputs and not
    // through the 32 bit adders.  Invariant in RASTERIZER_TEST: laWnP == regWn + wnIncX,
    // laWnM == regWn - wnIncX, laXP == x + 1, laXM == x - 1.  Same decisions, same clocks as without it.
    reg  [ATTRIBUTE_SIZE - 1 : 0] laW0P, laW1P, laW2P, laW0M, laW1M, laW2M;
    reg  [ATTRIBUTE_SIZE - 1 : 0] laW0PStack, laW1PStack, laW2PStack, laW0MStack, laW1MStack, laW2MStack;
    reg  [X_BIT_WIDTH - 1 : 0] laXP, laXM, laXPStack, laXMStack;
    wire [ATTRIBUTE_SIZE - 1 : 0] w0P = laW0P, w1P = laW1P, w2P = laW2P;
    wire [ATTRIBUTE_SIZE - 1 : 0] w0M = laW0M, w1M = laW1M, w2M = laW2M;
    wire [X_BIT_WIDTH - 1 : 0] xP = laXP;
    wire [X_BIT_WIDTH - 1 : 0] xM = laXM;
`else
    wire [ATTRIBUTE_SIZE - 1 : 0] w0P = regW0 + $signed(w0IncX), w1P = regW1 + $signed(w1IncX), w2P = regW2 + $signed(w2IncX);
    wire [ATTRIBUTE_SIZE - 1 : 0] w0M = regW0 - $signed(w0IncX), w1M = regW1 - $signed(w1IncX), w2M = regW2 - $signed(w2IncX);
    wire [X_BIT_WIDTH - 1 : 0] xP = x + 1;
    wire [X_BIT_WIDTH - 1 : 0] xM = x - 1;
`endif
    wire inP = !(w0P[31] | w1P[31] | w2P[31]) && (xP < bbEnd[BB_X_POS +: X_BIT_WIDTH]) && (xP >= bbStart[BB_X_POS +: X_BIT_WIDTH]);
    wire inM = !(w0M[31] | w1M[31] | w2M[31]) && (xM < bbEnd[BB_X_POS +: X_BIT_WIDTH]) && (xM >= bbStart[BB_X_POS +: X_BIT_WIDTH]);
    wire z0 = (w0IncX == 0), z1 = (w1IncX == 0), z2 = (w2IncX == 0);
    wire outR = (x >= bbEnd[BB_X_POS +: X_BIT_WIDTH]);
    wire outL = (x < bbStart[BB_X_POS +: X_BIT_WIDTH]);
    wire needR = outL | (regW0[31] & !w0IncX[31] & !z0) | (regW1[31] & !w1IncX[31] & !z1) | (regW2[31] & !w2IncX[31] & !z2);
    wire needL = outR | (regW0[31] & w0IncX[31]) | (regW1[31] & w1IncX[31]) | (regW2[31] & w2IncX[31]);
    wire dead  = (regW0[31] & z0) | (regW1[31] & z1) | (regW2[31] & z2);
    wire lineEmpty = dead | (needR & needL) | (needR & (lineDir == 2'd2)) | (needL & (lineDir == 2'd1))
        | (needR & !outL & (xP >= bbEnd[BB_X_POS +: X_BIT_WIDTH])) | (needL & !outR & (x == bbStart[BB_X_POS +: X_BIT_WIDTH])) | !(needR | needL);
`endif


    always @(posedge clk)
    begin
        if (reset)
        begin
            m_rr_tlast <= 0;
            m_rr_tvalid <= 0;
            m_rr_tkeep <= ~0;
            rasterizerRunning <= 0;
            rasterizerState <= RASTERIZER_WAITFORCOMMAND;
        end
        else
        begin
            case (rasterizerState)
            RASTERIZER_WAITFORCOMMAND:
            begin
                if (m_rr_tready)
                begin
                    m_rr_tvalid <= 0;
                    m_rr_tpixel <= 0;
                    m_rr_tkeep <= ~0;
                    m_rr_tlast <= 0;
                    rasterizerRunning <= 0;
                    if (startRendering)
                    begin
                        lineBBStart <= yOffset - bbStart[BB_Y_POS +: Y_BIT_WIDTH];
                        rasterizerRunning <= 1;
                        rasterizerState <= RASTERIZER_INIT;
                        m_rr_tcmd <= RR_CMD_INIT;
                    end
                end
            end
            RASTERIZER_INIT:
            begin
                x <= bbStart[BB_X_POS +: X_BIT_WIDTH];

                regW0 <= w0;
                regW1 <= w1;
                regW2 <= w2;

                if (LINE_MODE)
                begin
                    // Shift the triangle to the current framebuffer line. Everything can be calculated in software if this implementation
                    // takes too much logic. It can be completely discarded, when the framebuffer is big enough to contain the whole screen. This is only 
                    // required in the line mode, to handle the offsets in y direction when rendering a new line.
                    // Check if the current line offset is above the bounding box. Means, the bounding box starts in this line or in lines after this line.
                    // In any case, set the current yScreen coord to the bounding box start position. If the bounding box start position is in this
                    // line, then everything is fine. If not, then yScreen will be below yScreenEnd and the rendering of the current triangle is discarded
                    // for this line.
                    if (yOffset <= bbStart[BB_Y_POS +: Y_BIT_WIDTH])
                    begin
                        yScreen <= bbStart[BB_Y_POS +: Y_BIT_WIDTH];
                        y <= bbStart[BB_Y_POS +: Y_BIT_WIDTH] - yOffset;
                    end
                    else
                    begin
                        yScreen <= yOffset;
                        y <= 0;
                    end

                    // Check if the bounding box ends in this line. If not, clamp the bounding box end to the end of the current line.
                    // If the bounding box end in this line, or in a previous line, just set yScreenEnd to the end of the bounding box.
                    // The the condition occurs that yScreenEnd is smaller than yScreen which results in discarding the triangle for this line.
                    if ((yOffset + yResolution) <= bbEnd[BB_Y_POS +: Y_BIT_WIDTH])
                    begin
                        yScreenEnd <= yOffset + yResolution;
                    end
                    else
                    begin
                        yScreenEnd <= bbEnd[BB_Y_POS +: Y_BIT_WIDTH];
                    end
                end
                else
                begin
                    yScreen <= bbStart[BB_Y_POS +: Y_BIT_WIDTH];
                    y <= bbStart[BB_Y_POS +: Y_BIT_WIDTH];
                    yScreenEnd <= bbEnd[BB_Y_POS +: Y_BIT_WIDTH];
                end

                // Start rasterization
                m_rr_tvalid <= 1;
                m_rr_tcmd <= RR_CMD_INIT;
`ifdef XACP_P1
                edgeWalkingState <= EW2_LINE;
                lineDir <= 2'd0;
                lineHasPix <= 0;
                anyLine <= 0;
`ifdef XACP_P1_LA
                laW0P <= w0 + $signed(w0IncX);
                laW1P <= w1 + $signed(w1IncX);
                laW2P <= w2 + $signed(w2IncX);
                laW0M <= w0 - $signed(w0IncX);
                laW1M <= w1 - $signed(w1IncX);
                laW2M <= w2 - $signed(w2IncX);
                laXP <= bbStart[BB_X_POS +: X_BIT_WIDTH] + 1;
                laXM <= bbStart[BB_X_POS +: X_BIT_WIDTH] - 1;
`endif
`else
                edgeWalkingState <= RASTERIZER_EDGEWALKER_INIT;
`endif
                rasterizerState <= RASTERIZER_TEST;
            end
`ifdef XACP_P1
            RASTERIZER_TEST:
            begin : rasterization2
                // XACP P1: edge walker without search clocks.
                // The edge functions one pixel to the left and to the right are known, so the left edge and the
                // end of the span cost no clock; an outside position gives the search direction by the sign of
                // the violated edges.  Every in-triangle, in-box pixel of every line is produced once, left
                // to right, as before.
                reg [RR_CMD_SIZE - 1 : 0] rrCmd;
                reg pix;
                rrCmd = RR_CMD_NOP;
                pix = 0;
                if (m_rr_tready)
                begin
                    if ((yScreen < yScreenEnd) && (y < yResolution))
                    begin
                        case (edgeWalkingState)
                        EW2_WALK:
                        begin
                            pix = 1;
                            if (inP) rrCmd = RR_CMD_X_INC;
                            else
                            begin
                                rrCmd = RR_CMD_POP;
                                edgeWalkingState <= EW2_YINC;
                            end
                        end
                        EW2_YINC:
                        begin
                            rrCmd = RR_CMD_Y_INC;
                            edgeWalkingState <= EW2_LINE;
                        end
                        default: // EW2_LINE
                        begin
                            if (isInTriangleAndInBounds)
                            begin
                                if (inM)
                                begin
                                    rrCmd = RR_CMD_X_DEC;       // the left edge moved to the left
                                    lineDir <= 2'd2;
                                end
                                else
                                begin
                                    pix = 1;                    // this is the left edge
                                    if (inP)
                                    begin
                                        rrCmd = RR_CMD_PUSH | RR_CMD_X_INC;
                                        edgeWalkingState <= EW2_WALK;
                                    end
                                    else rrCmd = RR_CMD_Y_INC;  // a single pixel on this line
                                end
                            end
                            else if (lineEmpty) rrCmd = RR_CMD_Y_INC;
                            else if (needR)
                            begin
                                rrCmd = RR_CMD_X_INC;
                                lineDir <= 2'd1;
                            end
                            else
                            begin
                                rrCmd = RR_CMD_X_DEC;
                                lineDir <= 2'd2;
                            end
                        end
                        endcase

                        /* verilator lint_off WIDTH */
                        // A position right of the screen keeps the index of the last column of its line: the original
                        // walker always visits that column just before (its index register is not updated at
                        // x >= xResolution), so the same pixel is addressed.
                        // Bug-for-bug with the original index register (it is not updated at x >= xResolution):
                        // a pixel right of the screen takes the last column of its line, which the original walker
                        // has always just visited, except on the first line of a box that starts right of the
                        // screen, where the register still holds the final index of the previous triangle.
                        if (!((x >= xResolution) && (bbStart[BB_X_POS +: X_BIT_WIDTH] >= xResolution) && !anyLine))
                            m_rr_tindex <= (((yResolution - 1) - y) * xResolution) + ((x < xResolution) ? x : (xResolution - 1));
                        if (pix && (edgeWalkingState != EW2_WALK) && (edgeWalkingState != EW2_YINC))
                        begin
                            lineLeftX <= x;
                            lineHasPix <= 1;
                        end
                        if (rrCmd & RR_CMD_Y_INC)
                        begin
                            finX <= (lineHasPix || pix) ? ((edgeWalkingState == EW2_LINE) && pix ? x : lineLeftX) : bbStart[BB_X_POS +: X_BIT_WIDTH];
                            finY <= y;
                            anyLine <= 1;
                            lineHasPix <= 0;
                        end
                        /* verilator lint_on WIDTH */
                        m_rr_tbbx <= (x - bbStart[BB_X_POS +: X_BIT_WIDTH]);
                        m_rr_tbby <= (yScreen - bbStart[BB_Y_POS +: Y_BIT_WIDTH]);
                        m_rr_tspx <= x;
                        m_rr_tspy <= yScreen;
                        m_rr_tpixel <= pix;
                        m_rr_tcmd <= rrCmd;
                        m_rr_tvalid <= 1;

                        // The position one pixel to the right is (xP, w0P, w1P, w2P), one pixel to the left
                        // (xM, w0M, w1M, w2M): the values the walker has just tested.
                        if (rrCmd & RR_CMD_PUSH)
                        begin
                            xStack <= x;
                            regW0Stack <= regW0;
                            regW1Stack <= regW1;
                            regW2Stack <= regW2;
`ifdef XACP_P1_LA
                            laXPStack <= laXP;
                            laXMStack <= laXM;
                            laW0PStack <= laW0P;
                            laW1PStack <= laW1P;
                            laW2PStack <= laW2P;
                            laW0MStack <= laW0M;
                            laW1MStack <= laW1M;
                            laW2MStack <= laW2M;
`endif
                        end
                        if (rrCmd & RR_CMD_X_INC)
                        begin
                            x <= xP;
                            regW0 <= w0P;
                            regW1 <= w1P;
                            regW2 <= w2P;
`ifdef XACP_P1_LA
                            laXM <= x;
                            laXP <= laXP + 1;
                            laW0M <= regW0;
                            laW1M <= regW1;
                            laW2M <= regW2;
                            laW0P <= laW0P + $signed(w0IncX);
                            laW1P <= laW1P + $signed(w1IncX);
                            laW2P <= laW2P + $signed(w2IncX);
`endif
                        end
                        if (rrCmd & RR_CMD_X_DEC)
                        begin
                            x <= xM;
                            regW0 <= w0M;
                            regW1 <= w1M;
                            regW2 <= w2M;
`ifdef XACP_P1_LA
                            laXP <= x;
                            laXM <= laXM - 1;
                            laW0P <= regW0;
                            laW1P <= regW1;
                            laW2P <= regW2;
                            laW0M <= laW0M - $signed(w0IncX);
                            laW1M <= laW1M - $signed(w1IncX);
                            laW2M <= laW2M - $signed(w2IncX);
`endif
                        end
                        if (rrCmd & RR_CMD_Y_INC)
                        begin
                            y <= y + 1;
                            yScreen <= yScreen + 1;
                            lineDir <= 2'd0;
                            regW0 <= regW0 + $signed(w0IncY);
                            regW1 <= regW1 + $signed(w1IncY);
                            regW2 <= regW2 + $signed(w2IncY);
`ifdef XACP_P1_LA
                            laW0P <= laW0P + $signed(w0IncY);
                            laW1P <= laW1P + $signed(w1IncY);
                            laW2P <= laW2P + $signed(w2IncY);
                            laW0M <= laW0M + $signed(w0IncY);
                            laW1M <= laW1M + $signed(w1IncY);
                            laW2M <= laW2M + $signed(w2IncY);
`endif
                        end
                        else if (rrCmd & RR_CMD_POP)
                        begin
                            x <= xStack;
                            regW0 <= regW0Stack;
                            regW1 <= regW1Stack;
                            regW2 <= regW2Stack;
`ifdef XACP_P1_LA
                            laXP <= laXPStack;
                            laXM <= laXMStack;
                            laW0P <= laW0PStack;
                            laW1P <= laW1PStack;
                            laW2P <= laW2PStack;
                            laW0M <= laW0MStack;
                            laW1M <= laW1MStack;
                            laW2M <= laW2MStack;
`endif
                        end
                    end
                    else
                    begin
                        /* verilator lint_off WIDTH */
                        if (anyLine) m_rr_tindex <= (((yResolution - 1) - finY) * xResolution) + ((finX < xResolution) ? finX : (xResolution - 1));
                        /* verilator lint_on WIDTH */
                        m_rr_tpixel <= 1;
                        m_rr_tkeep <= 0;
                        m_rr_tlast <= 1;
                        m_rr_tvalid <= 1;
                        m_rr_tcmd <= RR_CMD_NOP;
                        rasterizerState <= RASTERIZER_WAITFORCOMMAND;
                    end
                end
            end
`else
            RASTERIZER_TEST:
            begin : rasterization
                reg [RR_CMD_SIZE - 1 : 0] rrCmd;
                rrCmd = RR_CMD_NOP;
                // A rasterization cycle is only executed if the shader is free. Otherwise the rasterizer will stall
                if (m_rr_tready)
                begin
                    if ((yScreen < yScreenEnd) && 
                        (y < yResolution)) // Check that the index never exceeds the borders of the view port
                    begin
                        case (edgeWalkingState)
                        RASTERIZER_EDGEWALKER_INIT:
                        begin
                            // Just initialize the edge walker. No increments or so. This state is only used, when the edge walker is aborted and needs to be reinitialized for the next line.
                            rrCmd = RR_CMD_PUSH;
                            edgeWalkingState <= RASTERIZER_EDGEWALKER_SEARCH_LEFT_EDGE;
                        end
                        RASTERIZER_EDGEWALKER_SEARCH_LEFT_EDGE:
                        begin
                            if (isInTriangleAndInBounds)
                            begin
                                rrCmd = RR_CMD_PUSH | RR_CMD_X_INC;
                                m_rr_tpixel <= 1; // To prevent, that the first pixel of the triangle is skipped
                                edgeWalkingState <= RASTERIZER_EDGEWALKER_WALK;
                            end
                            else if (x == bbEnd[BB_X_POS +: X_BIT_WIDTH])
                            begin
                                // Maybe the bounding box was not fitting perfectly and we are still above the triangle.
                                rrCmd = RR_CMD_X_DEC;
                                // Reuse the walking state. This will to a y increment and the other stuff required.
                                edgeWalkingState <= RASTERIZER_EDGEWALKER_SEARCH_RIGHT_EDGE;
                            end
                            else
                            begin
                                // Keep searching
                                rrCmd = RR_CMD_X_INC;
                            end
                        end
                        RASTERIZER_EDGEWALKER_SEARCH_RIGHT_EDGE:
                        begin
                            if (isInTriangleAndInBounds)
                            begin
                                rrCmd = RR_CMD_X_DEC;
                                edgeWalkingState <= RASTERIZER_EDGEWALKER_WALK_OUT;
                            end
                            else if (x == bbStart[BB_X_POS +: X_BIT_WIDTH])
                            begin
                                // No edge found. Now skip this line.
                                rrCmd = RR_CMD_PUSH;
                                edgeWalkingState <= RASTERIZER_EDGEWALKER_YINC;
                            end
                            else
                            begin
                                // Keep searching
                                rrCmd = RR_CMD_X_DEC;
                            end
                        end
                        RASTERIZER_EDGEWALKER_WALK_OUT:
                        begin
                            if (isInTriangleAndInBounds)
                            begin
                                // Pixel Decrement
                                rrCmd = RR_CMD_X_DEC;
                            end
                            else
                            begin
                                // Pixel Increment
                                // Do it directly. Because we are already outside and only. With a increment we have the 
                                // chance to save one clock cycle. Otherwise we would lose it in the SEARCH_EDGE state.
                                rrCmd = RR_CMD_X_INC;
                                edgeWalkingState <= RASTERIZER_EDGEWALKER_SEARCH_LEFT_EDGE;
                            end
                        end
                        RASTERIZER_EDGEWALKER_YINC:
                        begin
                            // Line Increment
                            rrCmd = RR_CMD_Y_INC;
                            edgeWalkingState <= RASTERIZER_EDGEWALKER_WALK_OUT;
                        end
                        RASTERIZER_EDGEWALKER_WALK:
                        begin
                            // Render pixels
                            if (!isInTriangleAndInBounds)
                            begin
                                rrCmd = RR_CMD_POP;
                                edgeWalkingState <= RASTERIZER_EDGEWALKER_YINC;
                            end
                            else
                            begin
                                // Pixel Increment
                                rrCmd = RR_CMD_X_INC;
                            end
                            m_rr_tpixel <= isInTriangleAndInBounds;
                        end
                        endcase

                        /* verilator lint_off WIDTH */
                        // Check that the index never exceeds the borders of the view port
                        if (x < xResolution)
                        begin
                            m_rr_tindex <= (((yResolution - 1) - y) * xResolution) + x;
                        end
                        /* verilator lint_on WIDTH */
                        
                        // Arguments for the shader
                        m_rr_tbbx <= (x - bbStart[BB_X_POS +: X_BIT_WIDTH]);
                        m_rr_tbby <= (yScreen - bbStart[BB_Y_POS +: Y_BIT_WIDTH]);
                        m_rr_tspx <= x;
                        m_rr_tspy <= yScreen;

                        m_rr_tcmd <= RR_CMD_NOP;
                        if (rrCmd & RR_CMD_X_INC)
                        begin
                            x <= x + 1;

                            regW0 <= regW0 + $signed(w0IncX);
                            regW1 <= regW1 + $signed(w1IncX);
                            regW2 <= regW2 + $signed(w2IncX);

                            m_rr_tcmd <= rrCmd;
                            m_rr_tvalid <= 1;
                        end
                        if (rrCmd & RR_CMD_X_DEC)
                        begin
                            x <= x - 1;

                            regW0 <= regW0 - $signed(w0IncX);
                            regW1 <= regW1 - $signed(w1IncX);
                            regW2 <= regW2 - $signed(w2IncX);

                            m_rr_tcmd <= rrCmd;
                            m_rr_tvalid <= 1;
                        end
                        if (rrCmd & RR_CMD_Y_INC)
                        begin
                            y <= y + 1;
                            yScreen <= yScreen + 1;

                            regW0 <= regW0 + $signed(w0IncY);
                            regW1 <= regW1 + $signed(w1IncY);
                            regW2 <= regW2 + $signed(w2IncY);

                            m_rr_tcmd <= rrCmd;
                            m_rr_tvalid <= 1;
                        end
                        if (rrCmd & RR_CMD_PUSH)
                        begin
                            xStack <= x;

                            regW0Stack <= regW0;
                            regW1Stack <= regW1;
                            regW2Stack <= regW2;

                            m_rr_tcmd <= rrCmd;
                            m_rr_tvalid <= 1;
                        end
                        if (rrCmd & RR_CMD_POP)
                        begin
                            x <= xStack;

                            regW0 <= regW0Stack;
                            regW1 <= regW1Stack;
                            regW2 <= regW2Stack;

                            m_rr_tcmd <= rrCmd;
                            m_rr_tvalid <= 1;
                        end
                    end
                    else
                    begin
                        // Now the edge walker is below the triangle. No Triangle hit is expected anymore.
                        // That means, the edge walking is aborted.
                        m_rr_tpixel <= 1;
                        m_rr_tkeep <= 0;
                        m_rr_tlast <= 1;
                        m_rr_tvalid <= 1;
                        m_rr_tcmd <= RR_CMD_NOP;
                        rasterizerState <= RASTERIZER_WAITFORCOMMAND;
                    end
                end
            end
`endif
            endcase 
        end
    end
endmodule