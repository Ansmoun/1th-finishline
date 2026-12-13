#!/usr/bin/env python3
"""Divide mallas de rueda que traen las dos ruedas de un lado (delantera y
trasera) en una sola primitiva, caso r33gtr95 (Wheels_0_L con ez ~ 3.3 m).
Cada primitiva se parte por el signo z (frame mundo) del centroide del
triangulo; las dos mitades quedan como nodos hijos del original con los
mismos vertices absolutos, de modo que ModelSplitWheels ve 4 ruedas.

Uso: python3 tools/cars/split_dualwheels.py <in.glb> <out.glb>
"""
import json
import struct
import sys

import numpy as np


def pad4(n):
    return (4 - n % 4) % 4


def main():
    src, dst = sys.argv[1], sys.argv[2]
    with open(src, "rb") as f:
        data = f.read()
    clen, ctype = struct.unpack_from("<II", data, 12)
    js = json.loads(data[20:20 + clen])
    bin_off = 20 + clen
    blen, btype = struct.unpack_from("<II", data, bin_off)
    blob = bytearray(data[bin_off + 8:bin_off + 8 + blen])
    assert btype == 0x004E4942, "sin chunk BIN"
    buf0 = js["buffers"][0].get("byteLength", blen)

    nodes = js["nodes"]
    parent = {}
    for i, n in enumerate(nodes):
        for c in n.get("children", []):
            parent[c] = i

    def node_matrix(node):
        if "matrix" in node:
            return np.array(node["matrix"], dtype=np.float64).reshape(4, 4).T
        m = np.eye(4)
        if "rotation" in node:
            x, y, z, w = node["rotation"]
            m[:3, :3] = np.array([
                [1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
        if "scale" in node:
            m[:3, :3] = np.diag(node["scale"]) @ m[:3, :3]
        if "translation" in node:
            m[:3, 3] = node["translation"]
        return m

    def wmat(i):
        m = node_matrix(nodes[i])
        p = parent.get(i)
        return m if p is None else wmat(p) @ m

    total_z = 0.0
    for n in nodes:
        if "mesh" in n:
            total_z = max(total_z, n.get("_z", 0) or 0)
    # extension z global (aprox por nodos mesh)
    extz = 0.0
    for i, n in enumerate(nodes):
        if "mesh" not in n:
            continue
        mw = wmat(i)
        mesh = js["meshes"][n["mesh"]]
        for prim in mesh.get("primitives", []):
            pos = js["accessors"][prim["attributes"]["POSITION"]]
            bv = js["bufferViews"][pos["bufferView"]]
            off = bv.get("byteOffset", 0) + pos.get("byteOffset", 0)
            stride = bv.get("byteStride") or 12
            v = np.frombuffer(blob[off:off + pos["count"] * stride],
                              dtype=np.float32)
            v = v.reshape(pos["count"], stride // 4)[:, :3].astype(np.float64)
            w = (mw @ np.hstack([v, np.ones((len(v), 1))]).T).T[:, :3]
            extz = max(extz, float(w[:, 2].max() - w[:, 2].min()))

    new_meshes = []
    touched = 0
    for i, n in enumerate(nodes):
        nm = (n.get("name", "") or "").lower()
        if "mesh" not in n or "wheel" not in nm and "rin" not in nm:
            continue
        mw = wmat(i)
        mesh = js["meshes"][n["mesh"]]
        out_prims = []
        split_any = False
        for prim in mesh.get("primitives", []):
            pa = js["accessors"][prim["attributes"]["POSITION"]]
            pbv = js["bufferViews"][pa["bufferView"]]
            off = pbv.get("byteOffset", 0) + pa.get("byteOffset", 0)
            stride = pbv.get("byteStride") or 12
            v = np.frombuffer(blob[off:off + pa["count"] * stride],
                              dtype=np.float32)
            v = v.reshape(pa["count"], stride // 4)[:, :3].astype(np.float64)
            w = (mw @ np.hstack([v, np.ones((len(v), 1))]).T).T[:, :3]
            if float(w[:, 2].max() - w[:, 2].min()) < 0.5 * extz:
                out_prims.append(prim)
                continue
            idx = js["accessors"][prim["indices"]]
            ibv = js["bufferViews"][idx["bufferView"]]
            ioff = ibv.get("byteOffset", 0) + idx.get("byteOffset", 0)
            istride = ibv.get("byteStride") or idx.get("componentType", 5123) and 2
            comp = idx.get("componentType", 5123)
            dt = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32}[comp]
            tri = np.frombuffer(blob[ioff:ioff + idx["count"] * (2 if comp == 5123 else (1 if comp == 5121 else 4))],
                                dtype=dt).reshape(-1, 3)
            zc = w[tri].mean(axis=1)[:, 2]
            mid = 0.5 * (w[:, 2].min() + w[:, 2].max())
            halves = [tri[zc < mid], tri[zc >= mid]]
            if any(len(h) == 0 for h in halves):
                out_prims.append(prim)
                continue
            split_any = True
            for h in halves:
                # remapear a vertices usados
                used = np.unique(h.reshape(-1))
                remap = -np.ones(len(v), dtype=np.int64)
                remap[used] = np.arange(len(used))
                hv = v[used].astype(np.float32)
                ht = remap[h].astype(np.uint32 if len(used) > 65535 else np.uint16)
                # append POSITION (alineado a 4)
                blob += b"\x00" * pad4(len(blob))
                pdata = hv.tobytes()
                poff = len(blob)
                blob += pdata
                blob += b"\x00" * pad4(len(blob))
                js["bufferViews"].append({
                    "buffer": 0, "byteOffset": poff, "byteLength": len(pdata)})
                pacc = {"bufferView": len(js["bufferViews"]) - 1,
                        "componentType": 5126, "count": int(hv.shape[0]),
                        "type": "VEC3", "min": hv.min(0).tolist(),
                        "max": hv.max(0).tolist()}
                js["accessors"].append(pacc)
                idata = ht.tobytes()
                ioff2 = len(blob)
                blob += idata
                blob += b"\x00" * pad4(len(blob))
                js["bufferViews"].append({
                    "buffer": 0, "byteOffset": ioff2, "byteLength": len(idata)})
                iacc = {"bufferView": len(js["bufferViews"]) - 1,
                        "componentType": 5125 if len(used) > 65535 else 5123,
                        "count": int(ht.size), "type": "SCALAR"}
                js["accessors"].append(iacc)
                np_ = dict(prim)
                np_["attributes"] = {"POSITION": len(js["accessors"]) - 2}
                np_["indices"] = len(js["accessors"]) - 1
                out_prims.append(np_)
        if split_any:
            mi = len(js["meshes"])
            js["meshes"].append({"primitives": out_prims})
            n["mesh"] = mi
            touched += 1
    js["buffers"][0]["byteLength"] = len(blob)
    if touched:
        out = struct.pack("<4sII", b"glTF", 2, 0)
        jchunk = json.dumps(js, separators=(",", ":")).encode()
        jchunk += b" " * pad4(len(jchunk))
        bchunk = bytes(blob) + b"\x00" * pad4(len(blob))
        total = 12 + 8 + len(jchunk) + 8 + len(bchunk)
        out = struct.pack("<4sII", b"glTF", 2, total)
        out += struct.pack("<I4s", len(jchunk), b"JSON") + jchunk
        out += struct.pack("<I4s", len(bchunk), b"BIN\x00") + bchunk
        with open(dst, "wb") as f:
            f.write(out)
        print("OK split %s -> %s (%d mallas partidas, %d bytes)" %
              (src, dst, touched, total))
    else:
        print("sin mallas duales en " + src)


if __name__ == "__main__":
    main()
