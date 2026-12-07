"""B2 launcher: type-check host/main.c against minimal AmigaOS declarations
(tests/ndkstub: not an SDK) and verify the order of the life-cycle steps in
the actual source.  The m68k compiler of the PC is used when present (same
integer sizes and alignment as the Amiga build); otherwise the native one."""
from pathlib import Path
import re, shutil, subprocess
root=Path(__file__).resolve().parents[1]
h=(root/'host/main.c').read_text(); a=(root/'host/audio.h').read_text()
flags=['-std=gnu11','-fsyntax-only','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-Wno-sign-compare','-Wno-unused-function','-Wno-unused-variable',
       '-Wno-pointer-sign','-Wno-parentheses','-Wno-misleading-indentation','-Wno-format','-Wno-format-overflow','-I'+str(root/'tests/ndkstub'),'-I'+str(root/'include'),'-DZZQ3_BUILD_PROFILE="LTO"']
cc=shutil.which('m68k-linux-gnu-gcc')
if cc: cmd=[cc,'-m68020','-ffreestanding']+flags
else: cmd=['cc','-Wno-pointer-to-int-cast','-Wno-int-to-pointer-cast']+flags
subprocess.run(cmd+[str(root/'host/main.c')],check=True)
subprocess.run(cmd+['-I'+str(root/'host'),str(root/'host/zzq_mp3.c')],check=True)   # B3: the music module, second 68k source file
subprocess.run(cmd+['-I'+str(root/'host'),str(root/'host/zzq_mhi.c')],check=True)   # B3a: the MHI music module, third 68k source file
# strict ASCII (m68k-amigaos-gcc fails silently on UTF-8) and balanced braces, every source we touch
for f in ['host/main.c','host/audio.h','host/music.h','host/music_path.h','host/zzq_mp3.c','host/zzq_mp3.h','host/zzq_mhi.c','host/zzq_mhi.h','core/hostmusic.c','core/pakio.c','include/pakio.h','host/b1_services.h','include/wire.h','include/port.h','core/system.c','core/gpu.c','core/vectors.S','core/zzquake_entry.S','core/zzquake_mmu.c',
          'vendor/ioq3/code/null/null_snddma.c','vendor/ioq3/code/client/snd_codec.c','vendor/ioq3/code/client/snd_dma.c','tests/ndkstub/ndkstub.h']:
    t=(root/f).read_bytes()
    assert all(b<128 for b in t), f
    if not f.endswith('.S'):
        code=re.sub(rb"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])*'",b'',t,flags=re.S)
        assert code.count(b'{')==code.count(b'}') and code.count(b'(')==code.count(b')'), f
# private stack: main() only swaps and calls main_body()
m=h[h.index('int main(int argc,char **argv) {'):h.index('static int main_body(int argc,char **argv) {')]
assert m.index('AllocMem(ZZQ3_STACK_SIZE')<m.index('StackSwap(&g_sss);')<m.index('g_main_rc=main_body(g_argc,g_argv);')<m.rindex('StackSwap(&g_sss);')<m.index('FreeMem(stk,ZZQ3_STACK_SIZE);')
assert '#define ZZQ3_STACK_SIZE 100000UL' in h
b=h[h.index('static int main_body(int argc,char **argv) {'):]
# start: firmware stop, then image (read back), then configuration, then run
order=['arm_stop("before loading','audio_start(audio_out,ahi_unit)','load_image(image,len,"blob image")','write_field(B1A_ABI,B1A_ABI_MAGIC);','CacheClearU(); run_cpu(ARM_ENTRY); started=1;']
pos=[b.index(x) for x in order]; assert pos==sorted(pos),pos
st=h[h.index('static void arm_stop('):h.index('static ULONG load_image(')]
assert 'ZZ_WR(0x90,0);' in st and 'ZZ_WR(0x92,0);' in st and 'Delay(5);' in st
# the relaunch check copies its image after a firmware stop and ends with one
pc=h[h.index('static int postclean('):h.index('static int main_body(int argc,char **argv);')]
assert pc.index('write_field(k,0)')<pc.index('load_image(image,len')<pc.index('write_field(POST_MODE,1);')<pc.index('run_cpu(ARM_ENTRY);')<pc.index('arm_stop("after the relaunch check");')
end=b[b.index('\nend:'):]
assert end.index('arm_stop(clean?')<end.index('restart=postclean(image,len,0);')
assert 'return 10;' not in end                       # no early return that keeps the screen and its bitmaps
# B3 music: process created once Core1 runs; stopped first at exit; no relaunch of Core1 while it lives
assert b.index('CacheClearU(); run_cpu(ARM_ENTRY); started=1;')<b.index('if(read_field(BOOT)!=BOOT_MAGIC)')<b.index('mp3_on=zzq_mp3_start(board,fb,ahi_unit);')<b.index('while(read_field(PARKED)!=PARK_MAGIC)')
assert end.index('mp3_stopped=zzq_mp3_shutdown() && zzq_mp3_safe();')<end.index('audio_stop();')<end.index('arm_stop(clean?')
assert end.index('if(!mp3_stopped) {')<end.index('} else if(!no_postclean) {')<end.index('restart=postclean(image,len,0);')
assert 'write_field(MUSIC_MODE,music_mode);' in b and b.index('write_field(MUSIC_MODE,music_mode);')<b.index('CacheClearU(); run_cpu(ARM_ENTRY); started=1;')
mp=(root/'host/zzq_mp3.c').read_text()
assert 'XACP_STREAM_OFFSET  0x04002000UL' in mp and 'XACP_MP3_OFFSET     0x04100000UL' in mp and 'XACP_PCM_OFFSET     0x04200000UL' in mp   # protocol of the reference module, untouched
assert 'MP3_REFILL_SIZE     (16UL   * 1024UL)' in mp and '#define MULTIPLIER          8' in mp and 'NP_Priority,  1,' in mp
bp=(root/'build.py').read_text(); assert '"host/main.c","host/zzq_mp3.c","host/zzq_mhi.c"' in bp
# B3a MHI: vectors and registers of the reference module untouched; process stopped before Core1; nothing freed while it lives
mh=(root/'host/zzq_mhi.c').read_text()
for v in ('jsr a6@(-30:W)','jsr a6@(-36:W)','jsr a6@(-42:W)','jsr a6@(-48:W)','jsr a6@(-54:W)','jsr a6@(-60:W)','jsr a6@(-66:W)','jsr a6@(-72:W)'): assert mh.count(v)==1, v
assert '#define NUMBUFS   8' in mh and 'NP_Priority,  -1,' in mh and 'printf(' not in mh.replace('fprintf(','').replace('sprintf(','')
sd=mh[mh.index('int zzq_mhi_shutdown(void)'):mh.index('int zzq_mhi_safe(void)')]
assert sd.index('if (g_pstate != 3) return 0;')<sd.index('FreeMem(g_buf[i], BUFSIZE)')
assert end.index('mp3_stopped=zzq_mhi_shutdown() && zzq_mhi_safe();')<end.index('audio_stop();')
assert b.index('if(read_field(BOOT)!=BOOT_MAGIC)')<b.index('mhi_on=zzq_mhi_init(mhi_driver);')<b.index('while(read_field(PARKED)!=PARK_MAGIC)')
for o in ('"MUSIC=MP3"','"MUSIC=MHI"','"MUSIC=WAV"','"MUSIC=NONE"','"MUSIC=OFF"','"MHIDRIVER="'): assert o in b, o   # the option names of the ZZQuake launchers
# B3a IO timing: the clock is opened before the audio process and closed after everything
assert b.index('clock_open();')<b.index('audio_start(audio_out,ahi_unit)') and end.index('audio_stop();')<end.index('clock_close();')
assert end.count('p96FreeBitMap(back[i]);')==1 and end.count('CloseScreen(screen);')==1
# audio: the main program never touches AHI or Paula; the process does no dos/C library I/O
core=h.replace('#include <devices/ahi.h>','')
assert not re.search(r'\b(AHIRequest|AHINAME|CMD_WRITE|ahir_|IOAudio|0xDFF000)\b',core)
assert 'audio_service' not in h and 'CreateNewProcTags(NP_Entry,(ULONG)au_entry' in a and 'NP_Priority,5' in a
proc=a[a.index('static int au_fetch('):a.index('static int audio_start(')]
assert not re.search(r'\b(printf|fprintf|fputs|puts|fopen|fwrite|Lock|Open)\s*\(',proc)
assert proc.count('Delay(')==1 and 'while(!au_stop && au_waiting()<2u) Delay(1);' in proc   # B3: only while AHI is left idle
assert 'OpenDevice((STRPTR)AHINAME,au_unit,' in a and 'ULONG ahi_unit=0;' in b
# no video register while another screen is in front
vp=h[h.index('static int video_poll(void) {'):h.index('static void report(int final) {')]
assert vp.index('if(!screen_is_front()) {')<vp.index('if(pending<3u) {') and 'Forbid();' in vp and 'Permit();' in vp
dr=h[h.index('static void display_release(void) {'):h.index('static int postclean(')]
assert dr.index('ZZ_WR(0x44,2);')<dr.index('if(screen_is_front()) pan(p96_addr,0);')<dr.index('ScreenToBack(screen)')<dr.index('ZZ_WR(0x14,0);')
print('B2/B3 launcher: type check ('+('m68k compiler' if cc else 'native compiler')+', stub declarations), ASCII, braces, stack swap, start and exit order, audio isolation, music process life cycle, front-screen guard: OK')
# B3c: archives by dos.library (one Seek + one Read per request), closed on every way out
assert 'Seek(pak[a],(LONG)b,OFFSET_BEGINNING)!=-1 && Read(pak[a],buffer,(LONG)n)==(LONG)n' in h
assert 'fread(buffer,1,n,pak' not in h and 'fclose(pak' not in h
assert 'atexit(close_paks)' in h and h.count('close_paks();')==1 and h.index('close_paks();')>h.index('\nend:')
# B3c: REQ is read at every tick only for a while after a request that is not a frame
sv=h[h.index('static void serve(ULONG req) {'):h.index('static int input(void) {')]
assert 'if(op!=OP_FRAME) load_burst=LOAD_BURST_TICKS;' in sv
iw=h[h.index('static void idle_wait('):h.index('static FILE *open_unique_log')]
assert 'if(load_burst) load_burst--;' in iw and '(fast_rpc || load_burst) && read_field(REQ)!=previous' in iw
assert iw.count('read_field(')==1 and 'write_field(ACK' not in iw     # REQ only in the idle loop
print('B3c launcher: dos.library reads and load polling OK')

