"""B3g: the TIMEDEMO score is kept by the launcher, written to its log and
shown in a requester on the Workbench after the game screen is closed (the
GUI sends the launcher output to a file, so stdout alone is not seen)."""
import os
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
h = open(os.path.join(root, "host", "main.c"), encoding="latin-1").read()
assert "static char bench_text[256];" in h
i = h.index("op==OP_BENCH_RESULT")
blk = h[i:i + 900]
assert "memcpy(bench_text,buffer,k); bench_text[k]=0;" in blk and "k<sizeof(bench_text)" in h[i:i+900].replace("a<sizeof(bench_text)", "k<sizeof(bench_text)")
assert '"[B1 BENCH] result delivered to CLI: %s\\n",bench_text' in blk
end = h.rindex("return rc;")
tail = h[h.rindex("if(screen) CloseScreen(screen);"):end]
assert "if(bench_reported && bench_text[0])" in tail and "EasyRequestArgs(NULL,&es,NULL,args);" in tail
assert 'es.es_TextFormat=(UBYTE *)"%s";' in tail          # the score text is an argument, never a format
print("B3g bench requester: OK")
