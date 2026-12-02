"""HYBRID085 actual loopback spectral feature experiment; no hardware I/O."""
import argparse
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
INPUT = struct.Struct('<64h')
OUTPUT = struct.Struct('<16H')
EPOCH = 0x53504543
FRAMES = 120
DEADLINE = 0.015


def header(kind, epoch, seq, size):
    return H.pack(b'SP', 1, kind, epoch, seq, size, 0)


def valid(packet, kind, size, epoch=None, seq=None):
    if len(packet) != H.size + size:
        return False
    magic, version, k, e, s, n, reserved = H.unpack_from(packet)
    return (magic == b'SP' and version == 1 and k == kind and e != 0 and s != 0
            and n == size and reserved == 0 and (epoch is None or e == epoch)
            and (seq is None or s == seq))


class Core:
    def __init__(self, exe):
        self.p = subprocess.Popen([exe, '--pipe'], stdin=subprocess.PIPE, stdout=subprocess.PIPE)

    def run(self, q):
        self.p.stdin.write(q)
        self.p.stdin.flush()
        r = self.p.stdout.read(H.size + OUTPUT.size)
        if not valid(r, 2, OUTPUT.size):
            raise RuntimeError('native core rejected request')
        return r

    def close(self):
        self.p.stdin.close()
        try:
            self.p.wait(timeout=3)
        except subprocess.TimeoutExpired:
            self.p.kill()
            self.p.wait()
        self.p.stdout.close()


def worker(exe, mode, peer_port):
    core = Core(exe)
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
            s.bind(('127.0.0.1', 0))
            s.settimeout(5)
            print(s.getsockname()[1], flush=True)
            last = None
            for _ in range(FRAMES * 2):
                try:
                    q, addr = s.recvfrom(251)
                except socket.timeout:
                    break
                if addr != ('127.0.0.1', peer_port) or not valid(q, 1, INPUT.size, EPOCH):
                    continue
                seq = H.unpack_from(q)[4]
                r = core.run(q)
                if mode == 'fault':
                    if last is not None and seq % 3 == 0:
                        s.sendto(last, addr)
                    if seq % 7 == 0:
                        last = r
                        continue
                    if seq % 5 == 0:
                        s.sendto(header(2, EPOCH + 1, seq, OUTPUT.size) + r[H.size:], addr)
                s.sendto(r, addr)
                if mode == 'fault' and seq % 5 == 0:
                    s.sendto(r, addr)
                last = r
    finally:
        core.close()


def inputs(seq):
    # Three spectral gestures: rising pitch, changing chord, widening cluster.
    section = (seq - 1) // 40
    step = (seq - 1) % 40
    bins = ([1 + step // 4, 3 + step // 4] if section == 0 else
            [2, 5 + step // 10, 8] if section == 1 else [3, 4 + step // 8, 11, 15])
    return [round(sum(12000 / len(bins) * math.sin(2 * math.pi * k * n / 64 + k * seq / 17)
                      for k in bins)) for n in range(64)]


def replay(exe, mode):
    features, times, local_times = [], [], []
    remote = fallback = rejected = 0
    core = Core(exe)
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
            s.bind(('127.0.0.1', 0))
            p = subprocess.Popen([sys.executable, __file__, '--worker', exe, mode,
                                  str(s.getsockname()[1])], stdout=subprocess.PIPE, text=True)
            try:
                addr = ('127.0.0.1', int(p.stdout.readline()))
                for seq in range(1, FRAMES + 1):
                    q = header(1, EPOCH, seq, INPUT.size) + INPUT.pack(*inputs(seq))
                    t = time.perf_counter()
                    expected = core.run(q)
                    local_times.append((time.perf_counter() - t) * 1e6)
                    t = time.perf_counter()
                    s.sendto(q, addr)
                    r = None
                    for _ in range(16):
                        remaining = DEADLINE - (time.perf_counter() - t)
                        if remaining <= 0:
                            break
                        s.settimeout(remaining)
                        try:
                            candidate, origin = s.recvfrom(251)
                        except socket.timeout:
                            break
                        if time.perf_counter() - t >= DEADLINE:
                            break
                        if (origin == addr and valid(candidate, 2, OUTPUT.size, EPOCH, seq)
                                and max(OUTPUT.unpack_from(candidate, H.size)) <= 32767):
                            r = candidate
                            break
                        rejected += 1
                    if r is None:
                        r = core.run(q)
                        fallback += 1
                    else:
                        remote += 1
                    times.append((time.perf_counter() - t) * 1e6)
                    if r != expected:
                        raise RuntimeError(f'feature mismatch at frame {seq}')
                    features.append(OUTPUT.unpack_from(r, H.size))
            finally:
                p.terminate()
                p.wait(timeout=3)
                p.stdout.close()
    finally:
        core.close()
    if mode == 'fault' and (fallback < FRAMES // 7 or rejected == 0 or remote == 0):
        raise RuntimeError('fault recovery witness missing')
    if mode == 'clean' and remote == 0:
        raise RuntimeError('no actual remote results')
    return features, dict(remote=remote, fallback=fallback, rejected=rejected,
                          local_pipe_us=local_times, completion_us=times)


def render(features, path):
    # Offline 24 kHz additive resynthesis of admitted feature frames, 40 Hz controls.
    # Oscillator phase is continuous and gain approaches target smoothly.
    gains = [0.0] * 16
    pcm = bytearray()
    for i, frame in enumerate(features):
        for n in range(600):
            t = i * 600 + n
            for k in range(16):
                gains[k] += (frame[k] / 32768 - gains[k]) * 0.012
            v = sum(gains[k] * math.sin(2 * math.pi * 125 * (k + 1) * t / 24000)
                    for k in range(16))
            pcm += struct.pack('<h', round(max(-1, min(1, v / 4)) * 32767))
    with wave.open(str(path), 'wb') as w:
        w.setparams((1, 2, 24000, 0, 'NONE', 'not compressed'))
        w.writeframes(pcm)


def main():
    if len(sys.argv) == 5 and sys.argv[1] == '--worker':
        worker(sys.argv[2], sys.argv[3], int(sys.argv[4]))
        return
    parser = argparse.ArgumentParser()
    parser.add_argument('exe', type=lambda p: str(Path(p).resolve()))
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    clean, a = replay(args.exe, 'clean')
    fault, b = replay(args.exe, 'fault')
    if clean != fault:
        raise RuntimeError('fault replay changed admitted features')
    render(clean, args.out / 'spectral.wav')
    (args.out / 'receipt.json').write_text(json.dumps({'frames': FRAMES, 'deadline_ms': DEADLINE * 1000,
        'clean': a, 'fault': b, 'features': clean}, indent=2) + '\n', encoding='utf-8')
    print('PASS exact clean/fault features;', {k: a[k] for k in ('remote', 'fallback', 'rejected')},
          {k: b[k] for k in ('remote', 'fallback', 'rejected')})


if __name__ == '__main__':
    main()
