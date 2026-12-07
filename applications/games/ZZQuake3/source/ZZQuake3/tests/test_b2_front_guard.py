"""Model of the B2 grant / PAN / ACK machine with the front-screen guard:
another screen comes to front and goes at random; the model checks that no
PAN is issued while it is not ours, that a deferred PAN in flight is dropped,
and that the buffer ownership invariants hold when the screen is back
(Picasso96 shows slot 0 again).  Mirrors video_poll() of host/main.c; not a
hardware test."""
import random
rng=random.Random(11)
front,render,pending=0,1,3
serial=1; grant=(serial<<2)|render; done=0; last=0
ours=True; suspended=False
pans=flips=copies=holds=resumes=0; shown=0
def new_grant(slot):
    global serial,grant
    serial=(serial+1)&0x3fff or 1; grant=(serial<<2)|slot
for i in range(400000):
    r=rng.randrange(1000)
    if r<2: ours=not ours                       # Amiga-M, a requester, a blanker...
        # when ours becomes True again Picasso96 pans to the screen bitmap
    if r<2 and ours: shown=0
    if rng.randrange(3)==0:                     # Core1 finishes a frame
        if grant!=last:
            slot=grant&3
            assert slot<3
            if not suspended: assert slot!=front and slot!=pending
            last=done=grant; copies+=1
    if rng.randrange(4)==0:                     # video_poll()
        if not ours:
            if not suspended: suspended=True; holds+=1; pending=3
            continue
        if suspended:
            suspended=False; resumes+=1
            front=0; pending=3; render=1; new_grant(render)
            continue
        if pending<3 and rng.randrange(3)==0:
            front=pending; pending=3; flips+=1; shown=front
        if pending==3 and done==grant:
            assert ours                          # register writes only in front
            pending=render; pans+=1
            render=3-front-pending; new_grant(render)
        assert front!=render and (pending==3 or len({front,render,pending})==3)
        assert 0<=render<3
assert holds>50 and resumes>=holds-1 and flips>10000 and pans>=flips
print(f"B2 front-screen guard model: {holds} losses of the front, {resumes} resumes, {pans} PAN requests all in front, {flips} flips, {copies} copies, invariants hold")
