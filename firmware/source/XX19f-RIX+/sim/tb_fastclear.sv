`timescale 1ns/1ps
module fc_check #(parameter PW=16)(input wire clk,output reg done=0);
localparam PB=PW/8;
reg resetn=0,apply=0,quiet=1,scissor=0;
reg [31:0] base;
reg [10:0] xs,xe,ys,ye,xres,yres;
reg [PB-1:0] mask;
reg [PW-1:0] color;
wire applied,busy,awvalid,wvalid,wlast;
wire [31:0] awaddr;
wire [7:0] awlen,wstrb;
wire [63:0] wdata;
reg awready=0,wready=0,bvalid=0;
XACPFastClear #(.PIXEL_WIDTH(PW)) dut(.aclk(clk),.resetn(resetn),.confAddr(base),.confEnableScissor(scissor),.confScissorStartX(xs),.confScissorStartY(ys),.confScissorEndX(xe),.confScissorEndY(ye),.confXResolution(xres),.confYResolution(yres),.confMask(mask),.confClearColor(color),.apply(apply),.applied(applied),.quiet(quiet),.busy(busy),.awaddr(awaddr),.awlen(awlen),.awvalid(awvalid),.awready(awready),.wdata(wdata),.wstrb(wstrb),.wlast(wlast),.wvalid(wvalid),.wready(wready),.bvalid(bvalid));
reg [31:0] exp_addr[0:131071];
reg [7:0] exp_mask[0:131071];
reg exp_last[0:131071];
integer n=0,ai=0,wi=0,ac=0,wc=0,bc=0,expected_bursts=0;
integer cycles=0;
reg active=0,astall=0,wstall=0;
reg [39:0] aold;
reg [72:0] wold;
reg [31:0] rng=32'hcab01234+PW;
function [31:0] step(input [31:0] x);
 begin x=x^(x<<13);x=x^(x>>17);step=x^(x<<5);end
endfunction
task add_range(input integer lo,input integer hi);
 integer a,l,j,k,nb;reg [7:0] sm;
 begin
 a=lo & ~7;
 while(a<hi) begin
 nb=(hi-a+7)/8;if(nb>16)nb=16;if(nb>(4096-(a%4096))/8)nb=(4096-(a%4096))/8;
 for(j=0;j<nb;j=j+1)begin
 sm=0;for(k=0;k<8;k=k+1)if(a+j*8+k>=lo && a+j*8+k<hi)sm[k]=mask[k%PB];
 exp_addr[n]=a+j*8;exp_mask[n]=sm;exp_last[n]=(j==nb-1);n=n+1;
 if(n>=131072)$fatal(1,"scoreboard overflow");end
 a=a+nb*8;expected_bursts=expected_bursts+1;
 end end
endtask
always @(negedge clk) begin
 rng=step(rng);awready=active && rng[2:0]!=0;
 // Independent stalls; W may start before AW has been accepted.
 wready=active && rng[5:3]!=0;
 // B only after both AW and final W, arbitrarily delayed.
 bvalid=active && (bc<ac) && (bc<wc) && rng[8:6]==0;
end
always @(posedge clk) if(resetn && active) begin
 cycles=cycles+1;
 if(astall && (!awvalid || {awaddr,awlen}!==aold))$fatal(1,"AW changed under stall PW=%0d",PW);
 if(wstall && (!wvalid || {wdata,wstrb,wlast}!==wold))$fatal(1,"W changed under stall PW=%0d",PW);
 astall=awvalid&&!awready;wstall=wvalid&&!wready;aold={awaddr,awlen};wold={wdata,wstrb,wlast};
 if(awvalid&&awready)begin
 if(ai>=n || awaddr!==exp_addr[ai] || awlen>15 || (awaddr[11:0]+(int'(awlen)+1)*8)>4096)$fatal(1,"AW address/range PW=%0d ai=%0d",PW,ai);
 if(ai+int'(awlen)>=n || !exp_last[ai+int'(awlen)])$fatal(1,"AW length PW=%0d ai=%0d",PW,ai);
 for(integer j=0;j<int'(awlen);j=j+1)if(exp_last[ai+j])$fatal(1,"AW crosses expected burst");
 ai=ai+int'(awlen)+1;ac=ac+1;end
 if(wvalid&&wready)begin
 if(wi>=n || wstrb!==exp_mask[wi] || wlast!==exp_last[wi])$fatal(1,"W mask/last PW=%0d wi=%0d",PW,wi);
 for(integer j=0;j<8;j=j+1)if(wdata[j*8+:8]!==color[(j%PB)*8+:8])$fatal(1,"W data");
 wi=wi+1;if(wlast)wc=wc+1;end
 if(bvalid)bc=bc+1;
end
task run_case(input integer b,input integer xr,input integer yr,input integer x0,input integer x1,input integer y0,input integer y1,input integer m,input integer sc);
 integer y,limit,lo,hi;
 begin
 @(negedge clk);#1;
 base=b; xres=xr;yres=yr;xs=x0;xe=x1;ys=y0;ye=y1;mask=m;color='h5aa5;scissor=sc;
 if(!sc)begin x0=0;x1=xr;y0=0;y1=yr;end
 n=0;ai=0;wi=0;ac=0;wc=0;bc=0;expected_bursts=0;cycles=0;astall=0;wstall=0;
 if(x1>x0 && y1>y0 && mask!=0)begin
 if(x0==0 && x1==xr && y1<=yr)begin lo=b+(yr-y1)*xr*PB;hi=lo+(y1-y0)*xr*PB;add_range(lo,hi);end
 else for(y=y0;y<y1;y=y+1)begin lo=b+((yr-1-y)*xr+x0)*PB;hi=lo+(x1-x0)*PB;add_range(lo,hi);end end
 active=1;apply=1;quiet=0;
 repeat(5)@(negedge clk);#1;apply=0;quiet=1;
 limit=0;while(!applied && limit<500000)begin @(negedge clk);#1;limit=limit+1;end
 if(!applied || busy || ai!=n || wi!=n || ac!=expected_bursts || wc!=ac || bc!=ac)$fatal(1,"completion PW=%0d expected=%0d aw=%0d w=%0d b=%0d",PW,n,ai,wi,bc);
 $display("FASTCLEAR PASS PW=%0d beats=%0d bursts=%0d clocks=%0d",PW,n,ac,cycles);active=0;
 end
endtask
initial begin
 repeat(4)@(negedge clk);#1;resetn=1;
 run_case(32'h6600000,640,480,0,640,0,480,-1,0);
 run_case(32'h6600ff8,37,19,1,36,2,18,-1,1);
 run_case(32'h6600ff8+PB,19,7,0,19,1,6,1,1);
 run_case(32'h6601000,17,5,3,4,2,3,-1,1);
 run_case(32'h6601000,17,5,4,4,2,3,-1,1);
 run_case(32'h6601000,17,5,1,5,1,3,0,1);
 for(integer t=0;t<40;t=t+1)run_case(32'h6600f00+PB*(t%97),39+t,17, t%11,20+t, t%5,16,-1,1);
 done=1;
end
endmodule
module tb_fastclear;
reg clk=0;always #5 clk=~clk;
wire d8,d16;
fc_check #(.PW(8)) u8(clk,d8);
fc_check #(.PW(16)) u16(clk,d16);
initial begin wait(d8&&d16);$display("FASTCLEAR_B2_TEST_PASSED");$finish;end
initial begin #100000000;$fatal(1,"timeout");end
endmodule
