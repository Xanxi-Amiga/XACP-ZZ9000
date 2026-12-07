"""Idealized polling/ACK model, not hardware. One tick = 1 ms."""
def run(poll_ms, frame_ms, phase):
    front,render,pending=0,1,None
    serial=1; grant=(serial<<2)|render; done=0; last=0
    ack=False; copies=drops=flips=frames=0
    for t in range(100000):
        if t%frame_ms==0:
            frames+=1
            if grant!=last:
                assert render!=front and render!=pending
                done=last=grant; copies+=1
            else: drops+=1
        if (t-phase)%17==0 and pending is not None: ack=True
        if t%poll_ms==0:
            if pending is not None and ack:
                front,pending=pending,None; flips+=1; ack=False
            if pending is None and done==grant:
                pending=render; render=3-front-pending
                serial=(serial+1)&0x3fff or 1; grant=(serial<<2)|render
        assert front!=render and (pending is None or len({front,render,pending})==3)
    assert copies+drops==frames and 0<=copies-flips<=2
    return drops,flips
for frame_ms in (25,33,40,50):
    for phase in range(17):
        slow=run(20,frame_ms,phase); fast=run(2,frame_ms,phase)
        assert fast[0]<=slow[0]
    print(f'{frame_ms} ms idealized frame interval: no ownership conflicts, 2 ms polling no worse across all 17 phases')
