"""Independent numerical and framed-pipe witness for HYBRID085 exact source."""
import hashlib
import math
import random
import struct
import subprocess
import sys
from pathlib import Path

H = struct.Struct('<2sBBIIHH')
S = struct.Struct('<64h')
B = struct.Struct('<16H')
LUT = [round(16384*math.sin(2*math.pi*n/64)) for n in range(64)]

def oracle(samples):
    def trunc(v):
        return (abs(v)//16384) * (-1 if v < 0 else 1)
    out = []
    for k in range(1, 17):
        re = trunc(sum(v*LUT[(k*n+16)%64] for n,v in enumerate(samples)))
        im = trunc(sum(v*LUT[(k*n)%64] for n,v in enumerate(samples)))
        out.append(min(32767, math.isqrt(re*re+im*im)//32))
    return tuple(out)

def ideal(samples):
    return [min(32767, math.hypot(sum(v*math.cos(2*math.pi*k*n/64) for n,v in enumerate(samples)),
                sum(v*math.sin(2*math.pi*k*n/64) for n,v in enumerate(samples)))/32) for k in range(1,17)]

def run(exe):
    rng = random.Random(83085)
    cases = [[0]*64, [-32768]*64, [32767]*64, [-32768,32767]*32]
    for n in range(64):
        for amp in (-32768,32767):
            s = [0]*64
            s[n] = amp
            cases.append(s)
    for k in range(1,32):
        for phase in (0,3,11,29):
            cases.append([round(32767*math.cos(2*math.pi*(k*n+phase)/64)) for n in range(64)])
    for _ in range(512):
        cases.append([rng.randint(-32768,32767) for _ in range(64)])
    requests, expected = [], []
    max_error=0.
    for i,s in enumerate(cases):
        e=0xffffffff if i%2 else 1
        seq=0xffffffff if i%3==0 else i+1
        req=H.pack(b'SP',1,1,e,seq,128,0)+S.pack(*s)
        got=oracle(s)
        max_error=max(max_error,max(abs(x-y) for x,y in zip(got,ideal(s))))
        requests.append(req)
        expected.append(H.pack(b'SP',1,2,e,seq,32,0)+B.pack(*got))
    # Invalid header fields must zero the reply and not poison the next valid frame.
    req=requests[3]
    for field in (0,1,2,3,12,13,14,15):
        for bit in range(8):
            bad=bytearray(req); bad[field]^=1<<bit
            requests.extend((bytes(bad),requests[4]))
            expected.extend((bytes(48),expected[4]))
    for field in (4,8):
        bad=bytearray(req); bad[field:field+4]=bytes(4)
        requests.extend((bytes(bad),requests[5])); expected.extend((bytes(48),expected[5]))
    data=b''.join(requests)
    result=subprocess.run([exe,'--pipe'],input=data,capture_output=True,timeout=30)
    assert result.returncode==0, result.stderr.decode(errors='replace')
    assert not result.stderr, result.stderr
    assert result.stdout==b''.join(expected), 'oracle/codec mismatch'
    for n in (1,15,16,143):
        result=subprocess.run([exe,'--pipe'],input=req[:n],capture_output=True,timeout=5)
        assert result.returncode==4 and result.stdout==b'' and not result.stderr,(n,result)
    print(f'PASS {len(cases)} numerical frames, 66 malformed headers + 66 recovery frames, 4 truncated streams; max ideal magnitude error {max_error:.6f}; response SHA256 {hashlib.sha256(b"".join(expected)).hexdigest()}')

if __name__=='__main__':
    run(str(Path(sys.argv[1]).resolve()))
