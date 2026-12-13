import struct
import sys

s2 = 0.5 ** 0.5
RX90 = (s2, 0.0, 0.0, s2)     # Rx(+90)
RXN90 = (-s2, 0.0, 0.0, s2)   # Rx(-90)


def qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by,
            aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)


def load(path):
    d = open(path, 'rb').read()
    fps, fc, bc = struct.unpack_from('<HII', d, 6)
    off = 16
    names = [d[off + 32 * i:off + 32 * (i + 1)].split(b'\0')[0].decode('latin1')
             for i in range(bc)]
    off += 32 * bc
    frames = []
    per = bc * 16 + 12
    for f in range(fc):
        base = off + f * per
        qs = [struct.unpack_from('<4f', d, base + b * 16) for b in range(bc)]
        hips = struct.unpack_from('<3f', d, base + bc * 16)
        frames.append((qs, hips))
    return fps, names, frames


def save(path, fps, names, frames):
    out = bytearray()
    out += b'VRMA1' + b'\0' + struct.pack('<HII', fps, len(frames), len(names))
    for n in names:
        out += n.encode('latin1')[:31].ljust(32, b'\0')
    for qs, hips in frames:
        for q in qs:
            out += struct.pack('<4f', *q)
        out += struct.pack('<3f', *hips)
    open(path, 'wb').write(out)


src = 'assets/animations/shake.anim'
fps, names, frames = load(src)
hi = names.index('hips')

v1 = []
for qs, hips in frames:
    qs = list(qs)
    qs[hi] = qmul(RX90, qs[hi])
    v1.append((qs, hips))
save('/tmp/rewheels/shake_v1.anim', fps, names, v1)

v2 = []
for qs, hips in frames:
    qs = list(qs)
    qs[hi] = qmul(qs[hi], RX90)
    v2.append((qs, hips))
save('/tmp/rewheels/shake_v2.anim', fps, names, v2)

v3 = []
for qs, hips in frames:
    qs = list(qs)
    qs[hi] = (0.0, 0.0, 0.0, 1.0)
    v3.append((qs, hips))
save('/tmp/rewheels/shake_v3.anim', fps, names, v3)
print('ok')
