"""Compile the actual ARM emitter on PC, then simulate the generated smoke code.
Subset A32 instruction model, not an ARM emulator, timing test, or hardware validation.
The ARM target runs its own native smoke test before loading real QVMs.
"""
from pathlib import Path
import struct, subprocess,tempfile
root=Path(__file__).resolve().parents[1]
M=0xffffffff

def run(blob, meta, ips):
    co,do,dm,ip,syscall,err,n=meta
    CODE,VM,DATA,PS,OS,SP,END=0x10000000,0x20000000,0x30000000,0x40000000,0x50000000,0x60000000,0x70000000
    words=struct.unpack('<'+'I'*(len(blob)//4),blob)
    mem={VM+co:CODE,VM+do:DATA,VM+dm:65535,PS:65536-60,OS:0xdeadbeef}
    for i,v in enumerate(ips):mem[ip+4*i]=v
    reg=[0]*16;reg[0:3]=[VM,PS,OS];reg[13:16]=[SP,END,CODE]
    N=Z=C=V=False; calls=0
    def ld(a):return mem.get(a&M,0)
    def st(a,v):mem[a&M]=v&M
    def sx(v,b):return v-(1<<b) if v&(1<<(b-1)) else v
    for _ in range(1000):
        pc=reg[15]
        if pc==END:
            assert reg[0]==13 and reg[13]==SP and ld(PS)==65536-60 and ld(OS)==0xdeadbeef and calls==1
            return
        if pc==syscall:
            assert reg[0]==M and ld(DATA+reg[1]+8)==10
            reg[0]=13;reg[1:4]=[0x1111,0x2222,0x3333];reg[12]=0x1234;reg[15]=reg[14];calls+=1
            N=Z=C=V=False;continue
        assert pc!=err, 'generated code reached error handler'
        assert CODE<=pc<CODE+len(blob) and not pc%4,hex(pc)
        w=words[(pc-CODE)//4];reg[15]=(pc+4)&M
        cond=w>>28
        if not [Z,not Z,C,not C,N,not N,V,not V,C and not Z,not C or Z,N==V,N!=V,not Z and N==V,Z or N!=V,True,False][cond]:continue
        if w&0x0ffffff0 in (0x012fff10,0x012fff30):
            target=reg[w&15];
            if w&0x20:reg[14]=pc+4
            reg[15]=target&~1;continue
        if w&0x0e000000==0x0a000000:
            if w&0x01000000:reg[14]=pc+4
            reg[15]=(pc+8+4*sx(w&0xffffff,24))&M;continue
        if w&0x0ff00000 in (0x03000000,0x03400000):
            d=w>>12&15;imm=(w>>4&0xf000)|(w&0xfff)
            reg[d]=(imm<<16)|(reg[d]&0xffff) if w&0x00400000 else imm;continue
        if w&0x0e000000==0x08000000:
            p,u,wb,l=(bool(w&(1<<i)) for i in [24,23,21,20]);rn=w>>16&15;mask=w&0xffff;rr=[i for i in range(16) if mask>>i&1];base=reg[rn]
            a=base+(4 if p else 0) if u else base-4*len(rr)+(0 if p else 4)
            for i in rr:
                if l:reg[i]=ld(a)
                else:st(a,reg[i])
                a+=4
            if wb:reg[rn]=(base+(4 if u else -4)*len(rr))&M
            continue
        if w&0x0c000000==0x04000000:
            i,p,u,b,wb,l=(bool(w&(1<<j)) for j in [25,24,23,22,21,20]);assert not b
            rn,d=w>>16&15,w>>12&15;off=w&0xfff
            if i:
                assert not (w&0x70);off=(reg[w&15]<<((w>>7)&31))&M
            new=(reg[rn]+(off if u else -off))&M;addr=new if p else reg[rn]
            if l:reg[d]=ld(addr)
            else:st(addr,reg[d])
            if not p or wb:reg[rn]=new
            continue
        if w in (0xe320f000,0xe320f001):continue
        if w&0x0c000000==0:
            op=w>>21&15;sf=bool(w&1<<20);rn,d=w>>16&15,w>>12&15;a=reg[rn]
            if w&1<<25:
                imm=w&255;rot=2*(w>>8&15);b=((imm>>rot)|(imm<<(32-rot)))&M
            else:
                assert not (w&0xff0),hex(w);b=reg[w&15]
            if op==0:v=a&b
            elif op in (2,10):v=(a-b)&M
            elif op==4:v=(a+b)&M
            elif op==13:v=b
            else:raise AssertionError(hex(w))
            if sf or op==10:
                N=bool(v&0x80000000);Z=v==0;C=a>=b;V=bool((a^b)&(a^v)&0x80000000)
            if op!=10:reg[d]=v
            continue
        raise AssertionError(f'Unsupported smoke opcode {w:08x}')
    raise AssertionError('smoke did not exit')

with tempfile.TemporaryDirectory() as d:
    p=Path(d);exe=p/'emit';blob=p/'smoke.bin'
    subprocess.run(['cc','-O2','-fno-strict-aliasing','-Wno-pointer-to-int-cast','-fno-pie','-no-pie','-ffunction-sections','-fdata-sections','-Iinclude','-Ivendor/ioq3/code','-Ivendor/ioq3/code/qcommon','tests/test_a9_emit.c','-Wl,--gc-sections','-o',str(exe)],cwd=root,check=True)
    out=subprocess.check_output([str(exe),str(blob)],text=True).splitlines()
    run(blob.read_bytes(),list(map(int,out[0].split()[1:])),list(map(int,out[1].split()[1:])))
    print(out[-1]);print('A9 generated A32 smoke model: arithmetic, conditional jump, internal CALL, syscall, return and stack balance passed')
