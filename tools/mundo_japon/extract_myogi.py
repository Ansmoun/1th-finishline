#!/usr/bin/env python3
"""Extrae la touge de Myogi (妙義山) como ruta punto a punto.

Anchors derivados de los datos (no constantes a mano), validados en
MUNDO_ABIERTO 12.17 contra DEM z13 + fuentes con cota:

  main_chain   pie este (一ノ宮妙義線, ~220 m, valle del 妙義川) -> cruce
               oeste de 妙義山線 (138.766, 36.301, ~430 m)   [Dijkstra limpio;
               sin el anchor intermedio el camino mas corto escapa por el
               valle de 松井田下仁田線 y no pasa por 妙義神社]
  cima_chain   cruce -> nodo alto de 上小坂四ツ家妙義線 (~757 m)   [Dijkstra con
               penalizacion en las aristas ya usadas]

Se excluyen trunk/motorway (la R18 松井田富岡バイパス y la 上信越道 no son
touge) y los ways fuera del bbox de trabajo (evita que Dijkstra escape al
llano de Matsuida/Tomioka).

Salida: JPN_CACHE_DIR/myogi_chain.json con dos patas [...lon/lat], en orden
de conduccion, esquema compatible con build_japon.py (JPN_CHAIN). NO toca
haruna_chain.json ni corredor_chain.json.

Uso: python3 extract_myogi.py   (JPN_CACHE_DIR, JPN_MY_PEN = penalizacion
m/arista a <60 m de patas ya usadas, default 120 como extract_haruna)
"""
import json
import math
import os
from heapq import heappush, heappop

import numpy as np
from PIL import Image

CACHE = os.environ.get("JPN_CACHE_DIR", "/workspace/akagi-cache")
PENALTY_M = float(os.environ.get("JPN_MY_PEN", "120.0"))
NEAR_M = 60.0
DRIVABLE = {"primary", "secondary", "tertiary", "unclassified",
            "residential", "living_street", "service"}
W_FOOT = "一ノ宮妙義線"                # aproximacion sur (valle, E-O)
W_TOP = "上小坂四ツ家妙義線"            # subida oeste, techo medido 757 m
W_MID = "妙義山線"                     # tramo intermedio (神社/白雲山)
EXCLUDE = ("松井田バイパス",)
FOOT_MAX_LON = 138.82                  # extremo oeste de la via del valle
MLON = 111320.0 * math.cos(math.radians(36.29))
MLAT = 111320.0

CELL = 64.0


def elev_fn():
    cache = {}

    def elev(lon, lat):
        tx = (lon + 180.0) / 360.0
        ty = (1.0 - math.asinh(math.tan(math.radians(lat))) / math.pi) / 2.0
        gx, gy = tx * 8192.0, ty * 8192.0
        txx, tyy = int(gx), int(gy)
        if (txx, tyy) not in cache:
            p = os.path.join(CACHE, "dem", "z13_%d_%d.png" % (txx, tyy))
            cache[(txx, tyy)] = (np.array(Image.open(p)).astype(np.float32)
                                 if os.path.exists(p) else None)
        t = cache[(txx, tyy)]
        if t is None:
            return None
        r, g, b = t[int((gy - tyy) * 256), int((gx - txx) * 256)]
        return (r * 256.0 + g + b / 256.0) - 32768.0

    return elev


def main():
    elev = elev_fn()
    osm = json.load(open(os.path.join(CACHE, "osm_roads_raw.json")))
    named = {W_FOOT: [], W_TOP: [], W_MID: []}
    adj = {}
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags", {})
        cls = tags.get("highway")
        if cls not in DRIVABLE:
            continue
        if tags.get("name") in EXCLUDE:
            continue
        pts = [(g["lon"], g["lat"]) for g in (el.get("geometry") or [])]
        if len(pts) < 2:
            continue
        nm = tags.get("name")
        if nm in named:
            named[nm].append(pts)
        for a, b in zip(pts, pts[1:]):
            d = math.hypot((b[0] - a[0]) * MLON, (b[1] - a[1]) * MLAT)
            if d <= 0:
                continue
            adj.setdefault(a, []).append((b, d))
            adj.setdefault(b, []).append((a, d))
    print("grafo: %d nodos" % len(adj))
    for k, v in named.items():
        es = [e for pts in v for p in pts if (e := elev(p[0], p[1])) is not None]
        rng = "%.0f-%.0f m" % (min(es), max(es)) if es else "sin DEM"
        print("ways '%s': %d (%s)" % (k, len(v), rng))
    if not named[W_FOOT] or not named[W_TOP]:
        raise SystemExit("ways anchor no encontradas en el cache Overpass")

    def pick(waypts, filt, target_e):
        best = None
        for pts in waypts:
            for p in pts:
                if not filt(p):
                    continue
                e = elev(p[0], p[1])
                if e is None:
                    continue
                score = abs(e - target_e)
                if best is None or score < best[0]:
                    best = (score, p, e)
        return best

    foot = pick(named[W_FOOT], lambda p: p[0] < FOOT_MAX_LON, 200.0)
    top = pick(named[W_TOP], lambda p: True, 757.0)
    # cruce oeste de 妙義山線 (donde empalma con 上小坂四ツ家妙義線)
    mid = None
    for pts in named[W_MID]:
        for p in pts:
            if p[0] < 138.7705:
                d = math.hypot((p[0] - 138.7660) * MLON, (p[1] - 36.3006) * MLAT)
                if mid is None or d < mid[0]:
                    mid = (d, p, elev(p[0], p[1]))
    if mid is None:
        raise SystemExit("cruce oeste de 妙義山線 no encontrado")
    print("pie  : %.5f,%.5f (cota %.0f m)" % (foot[1][0], foot[1][1], foot[2]))
    print("cruce: %.5f,%.5f (cota %s m)" % (mid[1][0], mid[1][1],
                                            "%.0f" % mid[2] if mid[2] else "?"))
    print("cima : %.5f,%.5f (cota %.0f m)" % (top[1][0], top[1][1], top[2]))

    def nearest_node(pt):
        best, bd = None, 1e18
        for n in adj:
            d = math.hypot((n[0] - pt[0]) * MLON, (n[1] - pt[1]) * MLAT)
            if d < bd:
                bd, best = d, n
        return best, bd

    A, dA = nearest_node(foot[1])
    M, dM = nearest_node(mid[1])
    B, dB = nearest_node(top[1])
    print("anchors en grafo a %.0f/%.0f/%.0f m de los objetivos" % (dA, dM, dB))

    grid = {}

    def dijkstra(src, dst, penalize):
        dist = {src: 0.0}
        prev = {}
        pq = [(0.0, src)]
        while pq:
            d, u = heappop(pq)
            if d > dist.get(u, 1e18):
                continue
            if u == dst:
                break
            for v, w in adj[u]:
                pen = 0.0
                if penalize:
                    vx, vy = v
                    for gx in (int(vx // CELL) - 1, int(vx // CELL), int(vx // CELL) + 1):
                        for gy in (int(vy // CELL) - 1, int(vy // CELL), int(vy // CELL) + 1):
                            for ux2, uy2 in grid.get((gx, gy), ()):
                                if math.hypot(vx - ux2, vy - uy2) < NEAR_M:
                                    pen = PENALTY_M
                                    break
                            if pen:
                                break
                        if pen:
                            break
                nd = d + w + pen
                if nd < dist.get(v, 1e18):
                    dist[v] = nd
                    prev[v] = u
                    heappush(pq, (nd, v))
        if dst not in dist:
            raise SystemExit("Dijkstra sin camino %s -> %s" % (src, dst))
        chain = [dst]
        while chain[-1] != src:
            chain.append(prev[chain[-1]])
        chain.reverse()
        return chain

    def add_used(chain):
        for p in chain:
            grid.setdefault((int(p[0] // CELL), int(p[1] // CELL)), []).append(p)

    leg1 = dijkstra(A, M, False)
    add_used(leg1)
    leg2 = dijkstra(M, B, True)
    add_used(leg2)

    def km(chain):
        return sum(math.hypot((b[0] - a[0]) * MLON, (b[1] - a[1]) * MLAT)
                   for a, b in zip(chain, chain[1:])) / 1000.0

    print("subida %d pts, %.1f km" % (len(leg1), km(leg1)))
    print("cima   %d pts, %.1f km" % (len(leg2), km(leg2)))
    names_on_route = set()
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        pts = [(g["lon"], g["lat"]) for g in (el.get("geometry") or [])]
        if any(p in set(leg1) for p in pts):
            nm = el.get("tags", {}).get("name", "(sin nombre)")
            names_on_route.add(nm)
    print("ways usadas (%d): %s" % (len(names_on_route), sorted(names_on_route)[:12]))

    es = [elev(p[0], p[1]) for p in leg1 + leg2]
    es = [e for e in es if e is not None]
    print("cotas: pie %.0f -> cima %.0f (min %.0f max %.0f)"
          % (es[0], es[-1], min(es), max(es)))

    out = {"main_chain": leg1, "onuma_chain": leg2}
    dst = os.path.join(CACHE, "myogi_chain.json")
    json.dump(out, open(dst, "w"))
    print("guardado %s" % dst)


if __name__ == "__main__":
    main()
