#!/usr/bin/env python3
"""anclajes_from_glb.py <in.glb> [out.json]

Genera cars/<id>/anclajes.json desde el GLB FINAL del juego (morro -Z),
sin pasar por Blender. Reproduce el esquema APROBADO 2026-12-13 de
tools/blender_toon/batch_pipeline.py (build_anclajes) y la deteccion
geometrica de ruedas de ModelSplitWheels (src/model.c) para que ambos
caminos coincidan:

  - ruedas: filtro por caja por primitiva (igual que el motor) + pool por
    cuadrante FR/FL/RR/RL, centroide y radio reales de los vertices;
  - capo/bumper_front/bumper_rear: centroide + normal media de las caras
    que caen en cada banda, excluyendo mallas de rueda/cristal;
  - aleron: centroide + bbox de la malla cuyo nombre lo indica.

Frame de juego: morro +Y, arriba +Z, derecha +X; el GLB trae el morro en
-Z. Uso:
  python3 tools/cars/anclajes_from_glb.py assets/cars/x_toon.glb
  python3 tools/cars/anclajes_from_glb.py in.glb /tmp/x.json
"""
import json
import math
import os
import struct
import sys

import numpy as np

EXCLUDE = ("wheel", "tire", "tyre", "glass", "window")
WING_KEYS = ("wing", "aleron", "spoiler")


def glb_read(path):
    with open(path, "rb") as f:
        magic, ver, total = struct.unpack("<III", f.read(12))
        assert magic == 0x46546C67, "no es GLB"
        ln, ty = struct.unpack("<II", f.read(8))
        js = json.loads(f.read(ln))
        bin_len = 0
        blob = b""
        while True:
            head = f.read(8)
            if len(head) < 8:
                break
            ln2, ty2 = struct.unpack("<II", head)
            chunk = f.read(ln2)
            if ty2 == 0x004E4942:
                bin_len = ln2
                blob = chunk
        return js, blob


def accessor(js, blob, idx):
    acc = js["accessors"][idx]
    bv = js["bufferViews"][acc["bufferView"]]
    off = bv.get("byteOffset", 0) + acc.get("byteOffset", 0)
    comp = {5126: "f", 5123: "H", 5125: "I", 5121: "B", 5122: "h"}[acc["componentType"]]
    ncomp = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}[acc["type"]]
    fmt = "<" + comp * ncomp * acc["count"]
    size = struct.calcsize(fmt)
    data = np.frombuffer(blob[off:off + size],
                         dtype=np.dtype(("<" + comp, (acc["count"], ncomp))))
    return data.reshape(acc["count"], ncomp)


def node_matrix(node):
    if "matrix" in node:
        m = np.array(node["matrix"], dtype=np.float64).reshape(4, 4).T
        return m
    m = np.eye(4)
    if "scale" in node:
        s = np.diag(list(node["scale"]) + [1.0])
        m = s @ m
    if "rotation" in node:
        x, y, z, w = node["rotation"]
        r = np.array([
            [1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w), 0],
            [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w), 0],
            [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y), 0],
            [0, 0, 0, 1]])
        m = r @ m
    if "translation" in node:
        t = np.eye(4)
        t[:3, 3] = node["translation"]
        m = t @ m
    return m


def gather_prims(js, blob):
    """[(nombre_nodo, nombre_material, verts_world Nx3, tris Mx3)] en frame GLB."""
    nodes = js.get("nodes", [])
    mats = js.get("materials", [])
    parent = {}
    for i, n in enumerate(nodes):
        for c in n.get("children", []):
            parent[c] = i
    world = {}

    def wmat(i):
        if i in world:
            return world[i]
        m = node_matrix(nodes[i])
        p = parent.get(i)
        if p is not None:
            m = wmat(p) @ m
        world[i] = m
        return m

    out = []
    for i, n in enumerate(nodes):
        if "mesh" not in n:
            continue
        mw = wmat(i)
        mesh = js["meshes"][n["mesh"]]
        for prim in mesh.get("primitives", []):
            pos = accessor(js, blob, prim["attributes"]["POSITION"])[:, :3]
            v = (mw @ np.hstack([pos, np.ones((len(pos), 1))]).T).T[:, :3]
            if "indices" in prim:
                tri = accessor(js, blob, prim["indices"]).astype(np.int64).reshape(-1)
            else:
                tri = np.arange(len(v), dtype=np.int64)
            tri = tri.reshape(-1, 3)
            mname = ""
            if "material" in prim:
                mname = mats[prim["material"]].get("name", "") or ""
            out.append((n.get("name", "") or "", mname, v, tri))
    return out


def game_frame(v):
    """GLB (morro -Z) -> juego (morro +Y, arriba +Z, derecha +X)."""
    return np.column_stack([v[:, 0], -v[:, 2], v[:, 1]])


def main():
    args = sys.argv[1:]
    src = args[0]
    js, blob = glb_read(src)
    prims = gather_prims(js, blob)
    if not prims:
        print("ERROR sin primitivas " + src)
        sys.exit(1)

    g = [(nn, mn, game_frame(v), tr) for (nn, mn, v, tr) in prims]
    allv = np.vstack([v for (_, _, v, _) in g])
    mn_, mx_ = allv.min(0), allv.max(0)
    W, L, H = float(mx_[0] - mn_[0]), float(mx_[1] - mn_[1]), float(mx_[2] - mn_[2])
    ymin, zmin = float(mn_[1]), float(mn_[2])
    # metricas en frame GLB para el filtro de ruedas (igual que el motor)
    gall = np.vstack([v for (_, _, v, _) in prims])
    gn, gx = gall.min(0), gall.max(0)

    def norm(p):
        return [round(p[0] / W, 4), round(p[1] / L, 4), round((p[2] - zmin) / L, 4)]

    zonas = {}

    # --- ruedas: pool por NOMBRES (como batch_pipeline) y, si el GLB no
    # nombra ruedas, filtro geometrico por caja (ModelSplitWheels)
    ghx, ghy, ghz = 0.5 * float(gx[0] - gn[0]), 0.5 * float(gx[1] - gn[1]), 0.5 * float(gx[2] - gn[2])
    geo = {}
    nombradas = {}
    for nn, mn2, v0, tr in prims:
        low = (nn + " " + mn2).lower()
        if any(k in low for k in ("fender", "aleta", "sill", "estep")):
            continue
        if any(k in low for k in ("wheel", "tyre", "tire", "rin", "llanta")):
            bmin, bmax = v0.min(0), v0.max(0)
            cx = 0.5 * (bmin[0] + bmax[0])
            cz = 0.5 * (bmin[2] + bmax[2])
            if abs(cx) < 0.15 * ghx:
                continue
            sx = 1 if cx > 0 else -1
            sy = 1 if cz < 0 else -1
            nombradas.setdefault((sx, sy), []).append(game_frame(v0))
            continue
        bmin, bmax = v0.min(0), v0.max(0)
        ex, ey, ez = (bmax - bmin)
        cx, cy, cz = (bmin + bmax) * 0.5
        if ex > 0.65 * ghx or ez > 0.75 * ghz:
            continue
        if ey > 1.30 * ghy:
            continue
        if abs(cx) < 0.35 * ghx:
            continue
        if cy > 0.10 * ghy:
            continue
        sx = 1 if cx > 0 else -1
        sy = 1 if cz < 0 else -1
        geo.setdefault((sx, sy), []).append(game_frame(v0))
    grupos = nombradas if any(nombradas.values()) else geo

    for nom, sx in (("rueda_FL", -1), ("rueda_FR", 1),
                    ("rueda_RL", -1), ("rueda_RR", 1)):
        vs = grupos.get((sx, 1 if nom[6] == "F" else -1))
        if not vs:
            zonas[nom] = {"centroide": None, "normal": [float(sx), 0.0, 0.0],
                          "eje_giro": [0.0, 1.0, 0.0], "sin_corte": True}
            continue
        # el pool puede traer discos/calipers/faldones descentrados: el
        # centro y el radio salen solo de las mallas de radio coherente
        # (neumatico/rin), como el pool por nombre de batch_pipeline
        rs = [float(np.sqrt(((v - v.mean(0)) ** 2).sum(1)).max()) for v in vs]
        rmed = float(np.median(rs))
        nucleo = [v for v, r in zip(vs, rs)
                  if abs(r - rmed) < 0.12
                  and float(np.linalg.norm(v.mean(0) - np.vstack(vs).mean(0))) < 0.15]
        vv = np.vstack(nucleo if nucleo else vs)
        c = vv.mean(0)
        r = float(np.sqrt((vv[:, 1] - c[1]) ** 2 + (vv[:, 2] - c[2]) ** 2).max())
        zonas[nom] = {
            "centroide": [round(float(c[0]), 4), round(float(c[1]), 4),
                          round(float(c[2] - zmin), 4)],
            "normal": [float(sx), 0.0, 0.0],
            "eje_giro": [0.0, 1.0, 0.0],
            "radio": round(r, 4),
            "frac": norm((c[0], c[1], c[2])),
            "sin_corte": True,
        }

    # --- capo / bumpers: caras (centroide de tri + normal) ----------------
    pts, nrm = [], []
    for nn, mn2, v, tr in g:
        low = (nn + " " + mn2).lower()
        if any(s in low for s in EXCLUDE):
            continue
        p0, p1, p2 = v[tr[:, 0]], v[tr[:, 1]], v[tr[:, 2]]
        n = np.cross(p1 - p0, p2 - p0)
        nl = np.linalg.norm(n, axis=1, keepdims=True)
        ok = nl[:, 0] > 1e-9
        if not ok.any():
            continue
        n = n / np.where(nl > 1e-9, nl, 1.0)
        pts.append(p0[ok])
        nrm.append(n[ok])
    if not pts:
        pts = [np.zeros((0, 3))]
        nrm = [np.zeros((0, 3))]
    pts = np.vstack(pts)
    nrm = np.vstack(nrm)

    def zone(sel_fn, ny):
        sel = sel_fn()
        if not sel.any():
            return None
        c = pts[sel].mean(0)
        n = nrm[sel].mean(0)
        nl = float(np.linalg.norm(n))
        n = n / nl if nl > 1e-6 else np.array([0.0, 0.0, 1.0])
        return {"centroide": [round(float(x), 4) for x in c],
                "normal": [round(float(x), 3) for x in n],
                "caras": int(sel.sum())}

    capo = zone(lambda: (pts[:, 1] > ymin + 0.55 * L)
                & (pts[:, 2] > zmin + 0.55 * H) & (nrm[:, 2] > 0.55)
                & (np.abs(pts[:, 0]) < 0.40 * W), 2)
    if capo:
        capo["frac"] = norm(capo["centroide"])
        capo["normal"] = [0.0, 0.0, 1.0]
        zonas["capo"] = capo

    def bumper(cond, sgn):
        b = zone(cond, 1)
        if not b:
            return None
        c = b["centroide"]
        b["normal"] = [0.0, 1.0 * sgn, 0.0]
        b["frac"] = norm(c)
        b["anclajes_extra"] = [
            {"rol": "esquina_izq",
             "centroide": [round(c[0] - 0.36 * W, 4), round(c[1], 4), round(c[2], 4)],
             "frac": norm((c[0] - 0.36 * W, c[1], c[2]))},
            {"rol": "esquina_der",
             "centroide": [round(c[0] + 0.36 * W, 4), round(c[1], 4), round(c[2], 4)],
             "frac": norm((c[0] + 0.36 * W, c[1], c[2]))},
            {"rol": "centro", "centroide": list(c), "frac": norm(c)},
        ]
        return b

    bf = bumper(lambda: (pts[:, 1] > ymin + 0.93 * L)
                & (pts[:, 2] < zmin + 0.55 * H) & (pts[:, 2] > zmin + 0.10 * H)
                & (nrm[:, 1] > 0.55), 1)
    if bf:
        zonas["bumper_front"] = bf
    br = bumper(lambda: (pts[:, 1] < ymin + 0.07 * L)
                & (pts[:, 2] < zmin + 0.55 * H) & (pts[:, 2] > zmin + 0.10 * H)
                & (nrm[:, 1] < -0.55), -1)
    if br:
        zonas["bumper_rear"] = br

    for nn, mn2, v, tr in g:
        low = (nn + " " + mn2).lower()
        if any(k in low for k in WING_KEYS):
            bmin, bmax = v.min(0), v.max(0)
            c = (bmin + bmax) * 0.5
            # validacion: un aleron esta en el tercio trasero y en la mitad
            # alta (el soarer81 traia una malla "spoiler" que era el faldon)
            if not (c[1] < ymin + 0.30 * L and bmin[2] > zmin + 0.45 * H):
                continue
            p0, p1, p2 = v[tr[:, 0]], v[tr[:, 1]], v[tr[:, 2]]
            fn = np.cross(p1 - p0, p2 - p0)
            nl = np.linalg.norm(fn, axis=1, keepdims=True)
            ok = nl[:, 0] > 1e-9
            nmean = np.array([0.0, 0.0, 1.0])
            if ok.any():
                fnu = fn[ok] / np.where(nl[ok] > 1e-9, nl[ok], 1.0)
                up = fnu[fnu[:, 2] > 0.7]
                if len(up):
                    m = up.mean(0)
                    nmean = m / np.linalg.norm(m)
            zonas["aleron"] = {
                "centroide": [round(float(c[0]), 4), round(float(c[1]), 4),
                              round(float(c[2] - zmin), 4)],
                "normal": [round(float(nmean[0]), 4), round(float(nmean[1]), 4),
                           round(float(nmean[2]), 4)],
                "frac": norm((c[0], c[1], c[2])),
                "bbox": [round(float(x), 4) for x in list(bmin) + list(bmax)],
            }
            break

    cid = os.path.splitext(os.path.basename(src))[0]
    out = args[1] if len(args) > 1 else None
    doc = {
        "id": cid,
        "dimensiones": {"len": round(L, 3), "wid": round(W, 3), "hgt": round(H, 3)},
        "convencion": "morro +Y, arriba +Z, derecha +X; origen centro X/Y, "
                      "suelo z=0; frac = [x/wid, y/len, z_suelo/len]",
        "zonas": zonas,
    }
    text = json.dumps(doc, indent=1, ensure_ascii=False)
    if out:
        os.makedirs(os.path.dirname(out), exist_ok=True)
        with open(out, "w") as f:
            f.write(text)
    print("ANCLAJES %s n=%d zonas=[%s]" % (cid, len(zonas), ",".join(sorted(zonas))))
    if not out:
        print(text)


if __name__ == "__main__":
    main()
