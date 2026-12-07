"""B3c: core/pakio.c under the real minizip of the engine, against the B3b reader."""
from pathlib import Path
import random, subprocess, tempfile, zipfile, zlib
r=Path(__file__).resolve().parents[1]
v=r/'vendor/ioq3/code'
z=v/'thirdparty/zlib-1.3.1'
def blob(rng,n):
    # half noise, half text-like: both stored and deflated members get real work
    if rng.random()<0.5: return rng.randbytes(n)
    words=[rng.randbytes(rng.randint(3,9)) for _ in range(40)]
    out=bytearray()
    while len(out)<n: out+=rng.choice(words)
    return bytes(out[:n])
def archive(path,members,comment=b''):
    lines=[]
    with zipfile.ZipFile(path,'w') as zf:
        for name,data,method in members:
            zf.writestr(zipfile.ZipInfo(name,(2026,12,3,0,0,0)),data,compress_type=method)
            lines.append('%s %u %08x'%(name,len(data),zlib.crc32(data)&0xffffffff))
        zf.comment=comment
    Path(str(path)[:-4]+'.txt').write_text('\n'.join(lines)+'\n')
with tempfile.TemporaryDirectory() as d:
    d=Path(d); rng=random.Random(20261203)
    # sizes of the kind a game pak holds: many small files, some large ones
    main=[]
    for i in range(900):
        k=rng.random()
        n=rng.randint(200,30000) if k<0.70 else rng.randint(30000,120000) if k<0.95 else rng.randint(150000,600000)
        main.append(('dir%02u/file%04u_%s.dat'%(i%37,i,'x'*rng.randint(0,24)),blob(rng,n),zipfile.ZIP_DEFLATED if rng.random()<0.7 else zipfile.ZIP_STORED))
    archive(d/'main.zip',main)
    archive(d/'tiny.zip',[('a.txt',b'hello '*50,zipfile.ZIP_DEFLATED),('b/c.bin',rng.randbytes(3000),zipfile.ZIP_STORED),('empty',b'',zipfile.ZIP_STORED)])
    archive(d/'comment.zip',[('f%03u'%i,blob(rng,rng.randint(100,90000)),zipfile.ZIP_DEFLATED) for i in range(60)],comment=b'c'*65500)
    archive(d/'many.zip',[('e/%05u_%s'%(i,'n'*40),b'',zipfile.ZIP_STORED) for i in range(24000)])
    raw=bytearray(rng.randbytes(300000))
    for at in (1000,150000,299000,299970): raw[at:at+4]=b'PK\x05\x06'
    (d/'raw.bin').write_bytes(raw)
    out=d/'pakio'
    # the harness keeps its asserts (they are the test); the engine files are built as the blob builds them
    subprocess.run(['cc','-std=gnu11','-O1','-Wall','-Wno-unused-function','-I'+str(r/'include'),'-I'+str(v/'qcommon'),'-I'+str(z),'-c',
                    str(r/'tests/test_b3c_pakio.c'),'-o',str(d/'harness.o')],check=True)
    subprocess.run(['cc','-std=gnu11','-O1','-w','-DNDEBUG','-I'+str(v),'-I'+str(v/'qcommon'),'-I'+str(z),'-c',str(v/'qcommon/unzip.c'),'-o',str(d/'unzip.o')],check=True)
    subprocess.run(['cc',str(d/'harness.o'),str(d/'unzip.o'),str(v/'qcommon/ioapi.c'),'-DUSE_LOCAL_HEADERS',
                    *[str(z/n) for n in ('inflate.c','inftrees.c','inffast.c','zutil.c','adler32.c','crc32.c')],'-w','-I'+str(z),'-o',str(out)],check=True)
    subprocess.run([str(out),str(d)],check=True)
# the blob really goes through pakio and minizip really gives the size
s=(r/'core/system.c').read_text(); u=(v/'qcommon/unzip.c').read_text()
assert 'pakio_read((unsigned)f->pak' in s and 'request(OP_READ,slot,pos,want)' in s
assert s.count('request(OP_READ')==1
assert 'zzq3_pak_hint(s->filestream' in u and u.index('zzq3_pak_hint(s->filestream')<u.index('if (unzlocal_CheckCurrentFileCoherencyHeader(s,&iSizeVar')
(r/'core/pakio.c').read_bytes().decode('ascii')
print('B3c pakio: OK')
