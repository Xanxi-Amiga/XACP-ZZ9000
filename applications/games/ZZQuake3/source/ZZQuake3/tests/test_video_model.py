"""Model the A3 host grant/PAN ACK state transitions; not a hardware test."""
import random
rng=random.Random(3)
front, render, pending = 0, 1, 3
serial=1; grant=(serial<<2)|render; done=0; last=0
flips=0; copies=0; drops=0
for i in range(300000):
    # Renderer writes only the currently granted, unfinished buffer.
    if rng.randrange(3)==0:
        if grant != last:
            assert grant&3==render and render!=front and render!=pending
            last=done=grant; copies+=1
        else: drops+=1
    if rng.randrange(4)==0:
        # A deferred PAN remains in flight until the ACK changes.
        if pending<3 and rng.randrange(3)==0:
            front=pending; pending=3; flips+=1
        if pending==3 and done==grant:
            pending=render
            render=3-front-pending
            serial=(serial+1)&0x3fff or 1
            grant=(serial<<2)|render
        assert front!=render and (pending==3 or len({front,render,pending})==3)
assert flips>16000 and drops>0
print(f"A3 queue model: {flips} acknowledged flips, {copies} copies, {drops} skipped frames; token wrap tested")
