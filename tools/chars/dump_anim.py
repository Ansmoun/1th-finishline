import struct
NAMESZ = 32
for p in ('assets/animations/shake.anim', 'assets/animations/idle.anim',
          'assets/animations/jump.anim'):
    d = open(p, 'rb').read()
    fps, fc, bc = struct.unpack_from('<HII', d, 6)
    off = 16 + 32 * bc
    names = [d[off + NAMESZ * i:off + NAMESZ * (i + 1)].split(b'\0')[0]
             .decode('latin1') for i in range(bc)]
    print(p, 'fps', fps, 'frames', fc, 'bones', bc)
    print(' ', names)
    per = bc * 16 + 12
    for f in (0, fc // 2):
        base = off + f * per
        qs = [struct.unpack_from('<4f', d, base + b * 16) for b in range(bc)]
        hips = struct.unpack_from('<3f', d, base + bc * 16)
        print('  f%d hips=%s' % (f, tuple(round(x, 3) for x in hips)))
        for n, q in zip(names, qs[:6]):
            print('   %-22s %s' % (n, tuple(round(c, 2) for c in q)))
