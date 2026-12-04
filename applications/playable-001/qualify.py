"""Real native app regression and audition generation; no simulated PASS."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import time
import wave
from player import Core,NAMES


def block(c):
    start=time.perf_counter_ns(); c.block(c.pcm); elapsed=time.perf_counter_ns()-start
    assert all(c.pcm[i]==c.pcm[i+1] for i in range(0,256,2))
    return elapsed


def touch(c, x, y, down=True):
    c.contact(int(down),x,26+(y*214+239)//240 if down else 0)


def frame(c, path):
    c.frame(c.rgb)
    rgb=bytearray()
    for v in c.rgb: rgb.extend(((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31))
    path.write_bytes(b'P6\n320 240\n255\n'+rgb)


def audition(lib,i,p,media=None,n=375):
    c=Core(lib)
    try:
        block(c); assert not any(c.pcm)
        c.select(i); c.contact(0,0,0)
        if i<4: assert c.preset(p)
        c.contact(0,0,0)
        initial=c.snapshot(); assert c.restore(initial); assert c.snapshot()==initial
        bad=initial[:]; bad[0]=2; assert not c.restore(bad) and c.snapshot()==initial
        if i==3: c.select(i)
        out=bytearray(); elapsed=[]; peak=0; sq=0; nonzero=0
        for k in range(n):
            if i==1:
                if k==0: touch(c,25,220)
                elif k==1: touch(c,0,0,False)
                elif k in (75,175): touch(c,120+k//2,70)
                elif k in (76,176): touch(c,0,0,False)
            elif i==3:
                if k<230: touch(c,30+(k*3)%260,35+(k//3)%130)
                elif k==230: touch(c,0,0,False)
            elif k<280:
                touch(c,30+(k*3)%(185 if i==4 else 260),30+(k//3)%120)
            elif k==280: touch(c,0,0,False)
            elapsed.append(block(c)); out.extend(bytes(c.pcm))
            for v in c.pcm[::2]: peak=max(peak,abs(v)); sq+=v*v; nonzero+=int(v!=0)
            if media and k==160: frame(c,media/f'{NAMES[i]}-{p}.ppm')
        assert peak>20 and peak<32767 and nonzero>100,(i,p,peak,nonzero)
        c.cancel(); block(c)
        for _ in range(20): block(c)
        assert not any(c.pcm),(i,p,'panic tail')
        if media:
            with wave.open(str(media/f'{NAMES[i]}-{p}.wav'),'wb') as w:
                w.setparams((2,2,24000,0,'NONE','not compressed'));w.writeframes(out)
        elapsed.sort()
        return {'instrument':NAMES[i],'preset':p,'peak':peak,'rms':round(math.sqrt(sq/(n*128)),2),'nonzero_samples':nonzero,
                'sha256':hashlib.sha256(out).hexdigest(),'p99_block_us':round(elapsed[int(.99*(len(elapsed)-1))]/1000,2),
                'max_block_us':round(elapsed[-1]/1000,2)}
    finally: c.close()


def lifecycle(lib):
    c=Core(lib)
    try:
        for i in range(5):
            c.select(i); c.contact(0,0,0); block(c)
            if i==3: c.preset(0)
            if i==1: touch(c,25,220)
            else: touch(c,100,100)
            for _ in range(10): block(c)
            c.cancel(); touch(c,140,100); block(c)
            for _ in range(20): block(c)
            assert not any(c.pcm),(i,'stale down after panic')
            touch(c,0,0,False);block(c)
        c.select(0);c.contact(0,0,0)
        for _ in range(20): touch(c,100,100);touch(c,0,0,False)
        block(c);assert c.status()[5]>0 and not any(c.pcm)
        c.select(4);c.contact(0,0,0);c.mode(1)
        for k in range(900):
            if k==300: c.mode(2)
            if k==600: c.mode(1)
            touch(c,50+(k%180),80);block(c)
        s=c.status();assert s[7]>0 and s[8]>0 and s[10]>0 and s[11]==0,s
        c.cancel();c.contact(0,0,0)
        for _ in range(20):block(c)
        assert not any(c.pcm)
        return {'local_publications':s[7],'remote_publications':s[8],'modeled_drops':s[10],'queue_refusals':s[11]}
    finally:c.close()


def main():
    p=argparse.ArgumentParser();p.add_argument('library');p.add_argument('output');a=p.parse_args();out=Path(a.output);out.mkdir(parents=True,exist_ok=True)
    rows=[]
    for i in range(5):
        for preset in range(6 if i<4 else 1):
            first=audition(a.library,i,preset,out); second=audition(a.library,i,preset)
            assert first['sha256']==second['sha256'],(i,preset,'determinism');rows.append(first)
    result={'auditions':rows,'lifecycle':lifecycle(a.library),'block_budget_us':128/24000*1e6,'scope':'native offline; no hardware or actual audio device evidence'}
    (out/'receipt.json').write_text(json.dumps(result,indent=2));print(json.dumps(result,indent=2))


if __name__=='__main__': main()
