"""B2 mailbox: one writer per 32-byte line, checked against the actual sources.

The 68k reaches the mailbox through Core0's data cache (whole dirty lines are
written back); Core1 writes it through a non-cacheable mapping.  A line with
two writers can lose the Core1 word.  This test compiles include/wire.h,
assigns every word to its owner, verifies that no line has two owners, and
then scans the launcher, the blob and the two assembly files: every write must
go to a word of its own side, and the numeric offsets of the assembly must be
the enum values."""
from pathlib import Path
import re, subprocess, tempfile
root=Path(__file__).resolve().parents[1]
wire=(root/'include/wire.h').read_text()
enum=wire[wire.index('enum {\n    /* Core1 -> 68k, RPC request */'):wire.index('enum { OP_READ=1')]
names=[n for n in re.findall(r'\b([A-Z][A-Z0-9_]*)\b(?:\s*=\s*\d+)?\s*[,}\n]',re.sub(r'/\*.*?\*/','',enum,flags=re.S)) if n!='NUM_FILES']
with tempfile.TemporaryDirectory() as d:
    p=Path(d); (p/'t.c').write_text('#include <stdio.h>\n#include "wire.h"\nunsigned q3_width;\nint main(void){'+''.join(f'printf("{n} %d\\n",(int){n});' for n in names)+'printf("B1_MAIL_LAST %d\\n",(int)B1_MAIL_LAST);return 0;}')
    subprocess.run(['cc','-std=gnu11','-I'+str(root/'include'),str(p/'t.c'),'-o',str(p/'t')],check=True)
    idx={k:int(v) for k,v in (l.split() for l in subprocess.run([str(p/'t')],check=True,capture_output=True,text=True).stdout.splitlines())}
def owner(i):
    if i<8: return 'core1'
    if i<16: return 'host'
    if 16<=i<24: return 'host'
    if 32<=i<64: return 'host'
    if 64<=i<120: return 'core1'
    if 128<=i<128+64*3: return 'host'
    if 512<=i<=idx['B1_MAIL_LAST']: return 'core1'
    return None
core1={'REQ','OP','ARG0','ARG1','ARG2','BOOT','ENTRY_SEEN','CORE_PHASE','FAILURE','EXIT_SAFE','EXIT_DRAIN_RC','PARKED','RETURNED',
       'POST_ENTERED','POST_DONE','POST_ALLOC','RESTORE','INPUT_RD','VIDEO_DONE','AUDIO_WR','AUDIO_READY','ERROR_LEN','ERROR_KIND',
       'AUDIO_LATE','MUSIC_BYTES','MUSIC_TRACKS','MUSIC_MISSES','EXIT_STAGE','MAP_STRICT','FAULT_MARK','FAULT_PC','FAULT_FAR','FAULT_FSR',
       'FAULT_SPSR','FAULT_LR','FAULT_SP','FAULT_R0','PERF_SEQ','PERF_FRAMES','PERF_GPU_US','PERF_COPY_US','PERF_RPC_US','PERF_FRAME_US',
       'PERF_DRAW_US','PERF_TRIS','PERF_VERTS','PERF_DROPS','PERF_COPIED','PERF_DEFORM_US','PERF_VM_US','PERF_XFORMED','PERF_GEO_HITS',
       'PERF_GEO_MISSES','FAULT_R1','FAULT_R2','FAULT_R3','FAULT_R12','FAULT_STK0','FAULT_STK1','FAULT_STK2','FAULT_STK3','ERROR_TEXT'}
host={n for n in idx if n not in core1 and n!='B1_MAIL_LAST'}
assert set(names)==set(idx)-{'B1_MAIL_LAST'} and len(names)>=80, (len(names),sorted(set(idx)-set(names)))
lines={}
for n,i in idx.items():
    if n=='B1_MAIL_LAST': continue
    want='core1' if n in core1 else 'host'
    assert owner(i)==want,(n,i,owner(i),want)
    span=range(i,i+10) if n=='PAK_SIZE' else range(i,i+192) if n=='INPUT_BASE' else range(i,i+256) if n=='ERROR_TEXT' else [i]
    for w in span:
        assert lines.setdefault(w//8,want)==want,(n,w)
assert lines[idx['VIDEO_GRANT']//8]=='host' and lines[idx['VIDEO_DONE']//8]=='core1'
assert idx['INPUT_WR']//8!=idx['INPUT_RD']//8 and idx['AUDIO_RD']//8!=idx['AUDIO_WR']//8 and idx['STOP']//8!=idx['REQ']//8 and idx['ACK']//8!=idx['REQ']//8
# the statistics the launcher reads as two runs
assert [idx[n]-idx['PERF_FRAMES'] for n in ('PERF_GPU_US','PERF_COPY_US','PERF_RPC_US','PERF_FRAME_US')]==[1,2,3,4]
assert idx['PERF_GEO_MISSES']-idx['PERF_DRAW_US']==9
# ---- every write in the sources goes to a word of the writer's side
def strip(t): return re.sub(r'/\*.*?\*/','',t,flags=re.S)
hostsrc=''.join(strip((root/'host'/f).read_text()) for f in ('main.c','audio.h','b1_services.h'))
hw=set(re.findall(r'write_field\(\s*([A-Z][A-Z0-9_]*)',hostsrc))
assert hw and hw<=host, sorted(hw-host)
assert 'write_field(at,' in hostsrc and 'unsigned at=INPUT_BASE+' in hostsrc            # input events
assert 'for(unsigned k=0;k<=B1_MAIL_LAST;k++) write_field(k,0);' in hostsrc             # only while Core1 is stopped
assert hostsrc.count('write_field(k,0)')==2
coresrc=''.join(strip((root/f).read_text()) for f in ('core/system.c','core/gpu.c','core/glimp.c','vendor/ioq3/code/null/null_snddma.c',
               'vendor/ioq3/code/client/snd_codec.c','vendor/ioq3/code/client/snd_dma.c','vendor/ioq3/code/qcommon/common.c','vendor/ioq3/code/qcommon/vm.c'))
cw=set(re.findall(r'\bmail\[\s*([A-Z][A-Z0-9_]*)[^\]]*\]\s*=[^=]',coresrc))|set(re.findall(r'port_publish\(\s*([A-Z][A-Z0-9_]*)',coresrc))
assert {'REQ','PARKED'}-cw=={'PARKED'} and {'BOOT','FAILURE','VIDEO_DONE','INPUT_RD','AUDIO_WR','EXIT_SAFE'}<=cw
assert cw<=core1, sorted(cw-core1)
# ---- numeric offsets of the assembly files
ent=(root/'core/zzquake_entry.S').read_text(); vec=(root/'core/vectors.S').read_text()
for name,pat in (('ENTRY_SEEN',r'#\((\d+)\*4\)\]\s*/\* ENTRY_SEEN'),('RESTORE',r'#\((\d+)\*4\)\]\s*/\* RESTORE'),('RETURNED',r'#\((\d+)\*4\)\]\s*/\* RETURNED'),('PARKED',r'#\((\d+)\*4\)\]\s*/\* PARKED')):
    assert int(re.search(pat,ent).group(1))==idx[name],name
assert not re.search(r'#\((2[0-9][0-9])\*4\)',ent)      # no B1d word index left
equ=dict(re.findall(r'\.equ\s+(OFF_\w+),\s*\((\d+)\*4\)',vec))
for a,b in (('OFF_FAILURE','FAILURE'),('OFF_MARK','FAULT_MARK'),('OFF_PC','FAULT_PC'),('OFF_FAR','FAULT_FAR'),('OFF_FSR','FAULT_FSR'),('OFF_SPSR','FAULT_SPSR'),
            ('OFF_LR','FAULT_LR'),('OFF_SP','FAULT_SP'),('OFF_R0','FAULT_R0'),('OFF_R1','FAULT_R1'),('OFF_R2','FAULT_R2'),('OFF_R3','FAULT_R3'),('OFF_R12','FAULT_R12'),('OFF_STK0','FAULT_STK0')):
    assert int(equ[a])==idx[b],(a,b)
marks=dict(re.findall(r'\.equ\s+(MARK_\w+),\s*(0x[0-9A-Fa-f]+)',vec))
defs=dict(re.findall(r'#define (FAULT_\w+)\s+(0x[0-9A-Fa-f]+)u',wire))
assert int(marks['MARK_UNDF'],16)==int(defs['FAULT_UNDEF'],16) and int(marks['MARK_PABT'],16)==int(defs['FAULT_PABT'],16) and int(marks['MARK_DABT'],16)==int(defs['FAULT_DABT'],16)
print(f'B2 mailbox layout: {len(idx)-1} fields, {len(lines)} lines, one writer per line; {len(hw)} 68k and {len(cw)} Core1 write sites on their own side; assembly offsets match')
