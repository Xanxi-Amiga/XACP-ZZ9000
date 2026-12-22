"""Create a classic WBTOOL .info with 64 KiB stack; no dependencies."""
from pathlib import Path
from struct import pack_into, pack, unpack_from

TOOLTYPES = ("DONOTWAIT", "CX_POPUP=NO", "CX_POPKEY=shift lcommand p")

W, H, D = 40, 30, 2
STRIDE = ((W + 15) // 16) * 2

def pixels(selected):
    p = [[0] * W for _ in range(H)]
    # Compact chip / power symbol. Pens 0-3 follow the Workbench palette.
    def rect(x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                p[y][x] = c
    rect(5, 3, 34, 26, 1)
    rect(7, 5, 32, 24, 2 if not selected else 3)
    rect(9, 7, 30, 22, 1)
    for x in (10, 16, 22, 28):
        rect(x, 0, x + 2, 3, 1)
        rect(x, 26, x + 2, 29, 1)
    for y in (8, 14, 20):
        rect(1, y, 5, y + 2, 1)
        rect(34, y, 38, y + 2, 1)
    # Power ring and its open vertical stroke, in the accent pen.
    c = 3 if not selected else 2
    for y in range(7, 23):
        for x in range(10, 30):
            q = (x - 19.5)**2 + (y - 15.0)**2
            if 35 <= q <= 67 and not (y < 13 and 15 <= x <= 24):
                p[y][x] = c
    rect(19, 7, 20, 15, c)
    return p

def image(selected):
    p = pixels(selected)
    raw = bytearray(D * STRIDE * H)
    for bit in range(D):
        for y in range(H):
            for x in range(W):
                if p[y][x] & (1 << bit):
                    raw[bit * STRIDE * H + y * STRIDE + x // 8] |= 0x80 >> (x & 7)
    return pack('>hhhhhIBBI', 0, 0, W, H, D, 1, 3, 0, 0) + raw

def icon():
    h = bytearray(78)
    pack_into('>HH', h, 0, 0xe310, 1)
    pack_into('>hhhhHHH', h, 8, 0, 0, W, H, 0x0006, 1, 1)
    pack_into('>II', h, 22, 1, 1)
    h[48] = 3 # WBTOOL
    pack_into('>II', h, 58, 0x80000000, 0x80000000)
    pack_into('>I', h, 74, 65536)
    pack_into('>I', h, 54, 1) # do_ToolTypes pointer marker
    tt = pack('>I', (len(TOOLTYPES)+1)*4)
    for value in TOOLTYPES:
        raw = value.encode("ascii") + b"\0"
        tt += pack('>I', len(raw)) + raw
    return bytes(h) + image(False) + image(True) + tt

def check(data):
    assert unpack_from('>HH', data, 0) == (0xe310, 1)
    assert data[48] == 3 and unpack_from('>I', data, 74)[0] == 65536
    off = 78
    for selected in (False, True):
        x,y,w,h,d,ptr,pick,onoff,nextptr = unpack_from('>hhhhhIBBI',data,off)
        assert (x,y,w,h,d,ptr,pick,onoff,nextptr)==(0,0,W,H,D,1,3,0,0)
        off += 20
        ref = pixels(selected)
        for y in range(h):
            for x in range(w):
                val = sum(((data[off + bit*STRIDE*h + y*STRIDE + x//8] >> (7-x%8)) & 1) << bit for bit in range(d))
                assert val == ref[y][x]
        off += d*STRIDE*h
    assert unpack_from('>I',data,54)[0] == 1
    count, = unpack_from('>I',data,off); off += 4
    assert count == (len(TOOLTYPES)+1)*4
    for value in TOOLTYPES:
        n, = unpack_from('>I',data,off); off += 4
        assert data[off:off+n] == value.encode("ascii")+b"\0"
        off += n
    assert off == len(data)

if __name__ == '__main__':
    data = icon(); check(data)
    Path(__file__).with_name('ZZPowerManagerGUI.info').write_bytes(data)
