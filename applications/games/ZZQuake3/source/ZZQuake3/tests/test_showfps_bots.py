"""1.0: SHOWFPS / NOSHOWFPS set cg_drawfps 1 / 0 on the engine command line
(neither: the saved value); bots are on unless NOBOTS (never in DEMO or
TIMEDEMO, as before); the game code stays interpreted unless GAMEJIT."""
import os
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
rd = lambda p: open(os.path.join(root, p), encoding="latin-1").read()
h, s, w = rd("host/main.c"), rd("core/system.c"), rd("include/wire.h")
assert "#define OPT2_SHOWFPS 8u" in w and "#define OPT2_NOSHOWFPS 16u" in w
assert 'else if(!strcmp(argv[i],"SHOWFPS")) { options2|=OPT2_SHOWFPS; options2&=~OPT2_NOSHOWFPS; }' in h
assert 'else if(!strcmp(argv[i],"NOSHOWFPS")) { options2|=OPT2_NOSHOWFPS; options2&=~OPT2_SHOWFPS; }' in h
assert "bots_enable=1, game_jit;" in h and 'else if(!strcmp(argv[i],"NOBOTS")) bots_enable=0;' in h
assert 'if(mail[OPTIONS2]&OPT2_SHOWFPS) strcat(command," +set cg_drawfps 1");' in s
assert 'else if(mail[OPTIONS2]&OPT2_NOSHOWFPS) strcat(command," +set cg_drawfps 0");' in s
assert 'mail[BOTS_ENABLE] && !(mail[OPTIONS]&(OPT_TIMEDEMO|OPT_DEMO))?" +set bot_enable 1"' in s
# the longest command line still fits the 1024-byte buffer
i = s.index('    char command[1024]="'); j = s.index("Com_Init(command);", i)
lits = []
import re
for m in re.finditer(r'"((?:[^"\\]|\\.)*)"', s[i:j]):
    lits.append(m.group(1).replace('\\"', '"'))
assert sum(len(x) for x in lits) < 1024, sum(len(x) for x in lits)
print("SHOWFPS, bots by default: OK")
# 1.0: one log, T:ZZQ3.log, rewritten at each launch; KEEPLOGS keeps numbered logs in the drawer
assert 'else { strcpy(logname,"T:ZZQ3.log"); logfile=fopen(logname,"w"); }' in h
assert 'if(keep_logs) logfile=open_unique_log(logname,sizeof logname);' in h
assert 'else if(!strcmp(argv[i],"KEEPLOGS")) keep_logs=1;' in h
print("log in T:ZZQ3.log: OK")
# 1.0: MAXFPS=n carried in OPTIONS2 bits 8..15; without it com_maxfps 85
assert "#define OPT2_MAXFPS_SHIFT 8u" in w
assert 'max_fps=strtoul(argv[i]+7,NULL,10); if(max_fps<10 || max_fps>125)' in h
assert "options2=(options2&~(0xFFul<<OPT2_MAXFPS_SHIFT))|(max_fps<<OPT2_MAXFPS_SHIFT);" in h
li = h.index("options2=(options2&~(0xFFul<<OPT2_MAXFPS_SHIFT))")
assert li < h.index("write_field(OPTIONS,options); write_field(OPTIONS2,options2);")
assert 'sprintf(t," +set com_maxfps %u",mf?mf:85u);' in s
print("MAXFPS: OK")
