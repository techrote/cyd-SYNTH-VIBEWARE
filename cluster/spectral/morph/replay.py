"""Actual separate-process loopback, plus offline additive audition. No device I/O."""
import json
import math
import socket
import struct
import subprocess
import sys
import time
import wave
from pathlib import Path

H = struct.Struct('<2sBBIIHH')
B = struct.Struct('<64H')

def request(seq):
    return H.pack(b'SM', 1, 1, 123, seq, 20, 0) + bytes([seq*(i+3)%256 for i in range(4)] + [x for i in range(4) for x in (4+i*3+seq//40, 1+i, (seq%40)*64//39, 240-i*30)])

def run(core, q):
    core.stdin.write(q)
    core.stdin.flush()
    r = core.stdout.read(144)
    if len(r) != 144:
        raise RuntimeError('core short reply')
    return r

def worker(exe, port, fault):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s, subprocess.Popen([exe, '--pipe'], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as core:
        s.bind(('127.0.0.1', 0))
        s.settimeout(3)
        print(s.getsockname()[1], flush=True)
        last = None
        try:
            for _ in range(120):
                q, addr = s.recvfrom(251)
                if addr != ('127.0.0.1', port) or len(q) != 36:
                    raise RuntimeError('unexpected request')
                r = run(core, q)
                seq = H.unpack_from(q)[4]
                if fault and last and seq%3 == 0:
                    s.sendto(last, addr)
                last = r
                if fault and seq%7 == 0:
                    continue
                if fault and seq%5 == 0:
                    s.sendto(r[:4]+struct.pack('<I',124)+r[8:], addr)
                s.sendto(r, addr)
                if fault and seq%5 == 0:
                    s.sendto(r, addr)
        finally:
            core.stdin.close()

def campaign(exe, fault):
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s, subprocess.Popen([exe, '--pipe'], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as core:
        s.bind(('127.0.0.1', 0))
        p = subprocess.Popen([sys.executable, __file__, '--worker', exe, str(s.getsockname()[1]), str(int(fault))], stdout=subprocess.PIPE, text=True)
        try:
            addr = ('127.0.0.1', int(p.stdout.readline()))
            rows, times, completions, local_times, rejected, fallback = [], [], [], [], 0, 0
            for seq in range(1, 121):
                q = request(seq)
                t = time.monotonic_ns()
                expected = run(core, q)
                local_times.append((time.monotonic_ns()-t)/1000)
                t = time.monotonic_ns()
                s.sendto(q, addr)
                r = None
                for _ in range(16):
                    left = .005-(time.monotonic_ns()-t)/1e9
                    if left <= 0:
                        break
                    s.settimeout(left)
                    try:
                        data, src = s.recvfrom(251)
                    except socket.timeout:
                        break
                    if src == addr and len(data) == 144 and data[:16] == expected[:16] and all(v <= 32767 for v in B.unpack_from(data, 16)) and time.monotonic_ns()-t < 5_000_000:
                        r = data
                        break
                    rejected += 1
                times.append((time.monotonic_ns()-t)/1000)
                if r is None:
                    fallback += 1
                    r = run(core, q)
                completions.append((time.monotonic_ns()-t)/1000)
                if r != expected:
                    raise RuntimeError('wrong admitted spectrum')
                rows.append(r)
            if p.wait(timeout=5):
                raise RuntimeError('worker failed')
        finally:
            if p.poll() is None:
                p.kill()
                p.wait()
            p.stdout.close()
            core.stdin.close()
    return rows, dict(remote=120-fallback, fallback=fallback, rejected=rejected, remote_attempt_us=times, completion_us=completions, local_pipe_us=local_times)

def audition(rows, path):
    # 40 control frames/s, 24kHz mono, harmonics at bins of an 8kHz/256 source.
    prior = [0]*64
    with wave.open(str(path), 'wb') as f:
        f.setparams((1,2,24000,0,'NONE','not compressed'))
        for seq, r in enumerate(rows):
            bands = B.unpack_from(r,16)
            samples = []
            for n in range(600):
                z = n/600
                t = (seq*600+n)/24000
                x = sum((a+(b-a)*z)*math.sin(2*math.pi*(k+1)*31.25*t) for k,(a,b) in enumerate(zip(prior,bands)))/8
                samples.append(max(-32767,min(32767,round(x))))
            f.writeframes(struct.pack('<600h', *samples))
            prior = bands

if __name__ == '__main__':
    if sys.argv[1] == '--worker':
        worker(sys.argv[2], int(sys.argv[3]), bool(int(sys.argv[4])))
    else:
        exe = str(Path(sys.argv[1]).resolve())
        out = Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
        clean, a = campaign(exe, False)
        faulty, b = campaign(exe, True)
        assert clean == faulty
        (out/'frames.bin').write_bytes(b''.join(clean))
        (out/'receipt.json').write_text(json.dumps(dict(clean=a, fault=b), indent=2))
        audition(clean, out/'morph.wav')
        print({k:{m:v for m,v in d.items() if not isinstance(v,list)} for k,d in [('clean',a),('fault',b)]})
