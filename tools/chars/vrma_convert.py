#!/usr/bin/env python3
"""vrma_convert.py - convierte clips .vrma (VRM Animation) a .anim binario.

M2 de ALFA-PENDIENTES: animaciones como recurso EXTERNO, sin editar los
.vrm de main. El .anim es el formato que consume src/anim_vrm.c:

  magic "VRMA1" (5 bytes)
  u8 reserved, u16 fps, u32 frameCount, u32 boneCount
  boneCount * (32 bytes nombre ASCII null-padded)
  frameCount * (boneCount * 4 f32 quat + 3 f32 hips translation)

Origen de clips usados (ver assets/animations/LICENSES.md):
  github.com/yv-was-taken/desktop-waifu (MIT) - VRMAs convertidos de Mixamo.

Uso: python3 tools/chars/vrma_convert.py <in.vrma> <out.anim> [fps]
"""
import base64
import gzip
import json
import math
import struct
import sys

MAGIC = b"VRMA1"

# Los VRMA de Mixamo/UniVRM traen las poses en un marco distinto al esqueleto
# T-pose de VRoid (huesos con rotacion local identidad). Conjugamos cada
# quaternion del clip por Rx(-90 grados) para aterrizar la pose sobre el
# modelo (verificado visualmente; --frame none conserva el comportamiento
# original).
_s2 = math.sqrt(0.5)
FRAMES = {
    "none": (0.0, 0.0, 0.0, 1.0),
    "rxm90": (-_s2, 0.0, 0.0, _s2),
}


def quatmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return (aw * bx + ax * bw + ay * bz - az * by,
            aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw,
            aw * bw - ax * bx - ay * by - az * bz)


def quatconj(q):
    return (-q[0], -q[1], -q[2], q[3])

# Nombres estandar VRM humanoide que guardamos (los que mapea anim_vrm.c)
BONES = [
    "hips", "spine", "chest", "upperChest", "neck", "head",
    "leftShoulder", "leftUpperArm", "leftLowerArm", "leftHand",
    "rightShoulder", "rightUpperArm", "rightLowerArm", "rightHand",
    "leftUpperLeg", "leftLowerLeg", "leftFoot", "leftToes",
    "rightUpperLeg", "rightLowerLeg", "rightFoot", "rightToes",
]


def read_vrma(path):
    d = open(path, "rb").read()
    if d[:2] == b"\x1f\x8b":
        d = gzip.decompress(d)
    if d[:4] == b"glTF":
        length = struct.unpack_from("<I", d, 8)[0]
        off, js, binc = 12, None, b""
        while off < length:
            clen, ctype = struct.unpack_from("<I4s", d, off)
            ctype = ctype.rstrip(b"\x00")
            off += 8
            c = d[off:off + clen]
            off += clen
            if ctype == b"JSON":
                js = json.loads(c.decode("utf8"))
            elif ctype == b"BIN":
                binc = c
        buf = binc
    else:
        js = json.loads(d.decode("utf8"))
        uri = js["buffers"][0].get("uri", "")
        if uri.startswith("data:"):
            b64 = uri.split(",", 1)[1]
            buf = base64.b64decode(b64)
        else:
            import os
            buf = open(os.path.join(os.path.dirname(path), uri), "rb").read()
    return js, buf


def read_accessor(js, buf, acc):
    bv = js["bufferViews"][acc["bufferView"]]
    off = bv.get("byteOffset", 0) + acc.get("byteOffset", 0)
    ncomp = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[acc["type"]]
    count = acc["count"]
    ct = acc["componentType"]
    if ct == 5126:
        fmt, size = "<f", 4
    elif ct == 5123:
        fmt, size = "<H", 2
    elif ct == 5121:
        fmt, size = "<B", 1
    else:
        raise ValueError("componentType %d no soportado" % ct)
    fmt_c = fmt[1]
    out = []
    for i in range(count):
        vals = struct.unpack_from("<" + fmt_c * ncomp, buf, off + i * ncomp * size)
        out.append(vals)
    return out


def sample_track(times, values, t):
    """Interpolacion lineal/step segun tamaño (los VRMA usan LINEAR)."""
    if t <= times[0]:
        return values[0]
    if t >= times[-1]:
        return values[-1]
    for i in range(len(times) - 1):
        if times[i] <= t <= times[i + 1]:
            span = times[i + 1] - times[i]
            if span <= 0:
                return values[i]
            a = (t - times[i]) / span
            v0, v1 = values[i], values[i + 1]
            return tuple(v0[k] + (v1[k] - v0[k]) * a for k in range(len(v0)))
    return values[-1]


def convert(inp, outp, fps=None, frame="rxm90"):
    js, buf = read_vrma(inp)
    ext = (js.get("extensions") or {}).get("VRMC_vrm_animation", {})
    hum = ext.get("humanoid", {}).get("humanBones", {})
    meta = ext.get("meta", {})
    src_fps = meta.get("framerate") or 30
    frame_count = meta.get("frameCount")
    duration = meta.get("duration")
    if not fps:
        fps = int(src_fps)
    nodes = js.get("nodes", [])
    accs = js["accessors"]

    # canal por (humanBone, path) usando la extension del clip
    chans = {}
    for a in js.get("animations", []):
        for c in a.get("channels", []):
            node = c["target"]["node"]
            path = c["target"]["path"]
            name = None
            for bone, info in hum.items():
                if info.get("node") == node:
                    name = bone
                    break
            if name is None:
                nm = nodes[node].get("name", "") if node < len(nodes) else ""
                nm = nm.split(":")[-1]
                alias = {"Hips": "hips", "Spine": "spine", "Spine1": "chest",
                         "Spine2": "upperChest", "Neck": "neck", "Head": "head",
                         "LeftShoulder": "leftShoulder", "LeftArm": "leftUpperArm",
                         "LeftForeArm": "leftLowerArm", "LeftHand": "leftHand",
                         "RightShoulder": "rightShoulder", "RightArm": "rightUpperArm",
                         "RightForeArm": "rightLowerArm", "RightHand": "rightHand",
                         "LeftUpLeg": "leftUpperLeg", "LeftLeg": "leftLowerLeg",
                         "LeftFoot": "leftFoot", "LeftToeBase": "leftToes",
                         "RightUpLeg": "rightUpperLeg", "RightLeg": "rightLowerLeg",
                         "RightFoot": "rightFoot", "RightToeBase": "rightToes"}
                name = alias.get(nm)
            if name:
                chans[(name, path)] = a["samplers"][c["sampler"]]

    if frame_count is None or duration is None:
        s = chans.get(("hips", "rotation")) or next(iter(chans.values()))
        times = [x[0] for x in read_accessor(js, buf, accs[s["input"]])]
        duration = times[-1]
        frame_count = int(duration * src_fps) + 1
    nf = int(frame_count)

    present = [b for b in BONES if (b, "rotation") in chans]
    if "hips" not in present:
        present = ["hips"] + present  # la traslacion de hips va igual en la trama

    fq = FRAMES.get(frame, FRAMES["none"])
    if fq != FRAMES["none"]:
        fqc = quatconj(fq)

    frames = []
    dt = 1.0 / fps
    for f in range(nf):
        t = min(f * dt, duration)
        quats = []
        for b in BONES:
            if (b, "rotation") in chans:
                s = chans[(b, "rotation")]
                vals = read_accessor(js, buf, accs[s["output"]])
                times = [x[0] for x in read_accessor(js, buf, accs[s["input"]])]
                q = sample_track(times, vals, t)
                q = (q[0], q[1], q[2], q[3])
                if fq != FRAMES["none"]:
                    q = quatmul(quatmul(fq, q), fqc)
                quats.append(q)
            else:
                quats.append((0.0, 0.0, 0.0, 1.0))
        if ("hips", "translation") in chans:
            s = chans[("hips", "translation")]
            vals = read_accessor(js, buf, accs[s["output"]])
            times = [x[0] for x in read_accessor(js, buf, accs[s["input"]])]
            p = sample_track(times, vals, t)
            hips = (p[0], p[1], p[2])
        else:
            hips = (0.0, 0.0, 0.0)
        frames.append((quats, hips))

    with open(outp, "wb") as f:
        f.write(MAGIC)
        f.write(struct.pack("<BHI", 0, fps, nf))
        f.write(struct.pack("<I", len(BONES)))
        for b in BONES:
            f.write(b.encode("ascii").ljust(32, b"\x00"))
        for quats, hips in frames:
            for q in quats:
                f.write(struct.pack("<4f", *q))
            f.write(struct.pack("<3f", *hips))
    print("%s -> %s: %d frames @%dfps, huesos con canal: %d, dur %.2fs"
          % (inp, outp, nf, fps, len([b for b in BONES if (b, "rotation") in chans]), duration))


if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    opts = [a for a in sys.argv[1:] if a.startswith("--")]
    frame = "rxm90"
    for o in opts:
        if o.startswith("--frame="):
            frame = o.split("=", 1)[1]
    convert(args[0], args[1], int(args[2]) if len(args) > 2 else None, frame)
