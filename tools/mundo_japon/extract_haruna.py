#!/usr/bin/env python3
"""Extrae la touge de Haruna (榛名山, Akina de Initial D) como circuito cerrado.

Por defecto el circuito es PUNTO A PUNTO (formato clasico touge, como el
descenso de Initial D): subida sur -> lago -> bajada NE, sin cierre. Medido
(12.15): cerrar el bucle por el llano de Shibukawa a Takasaki infla el bbox
hasta una ventana de 27.1 km y atraviesa la llanura urbana; con
JPN_HAR_LOOP=1 se genera la variante cerrada de todos modos. Ademas, la
carretera de la orilla del lago NO forma un ciclo drivable completo en OSM
(verificado: cicmatica 4 pero todos ciclos triviales de manzana).

  main_chain   pie sur (Takasaki, ~350 m, R33 高崎東吾妻線) -> orilla oeste del
               lago (榛名湖, 1082 m)   [Dijkstra limpio]
  onuma_chain  orilla oeste -> cruce NE del lago (R33 渋川松井田線)
               [Dijkstra con penalizacion en las aristas de la subida]
  return_chain cruce NE -> pie NE (Shibukawa, ~250 m) -> llano -> pie sur
               [Dijkstra con penalizacion en todo lo usado]

Los anchors se derivan de los datos (no constantes a mano): pie sur = nodo de
una way llamada 高崎東吾妻線 con lat < 36.455 cuya cota (DEM z13 del cache) es
la mas cercana a 350 m; pie NE = nodo de 渋川松井田線 con lon > 138.98 mas
cercano a 250 m; entrada lago = nodo de cada way con nombre en el borde del
lago mas cercano al centro (138.8667, 36.4756, cota medida 1082 m).

Se excluyen trunk/motorway (la Kan-Etsu pasa por el flanco oeste y no es touge).

Salida: JPN_CACHE_DIR/haruna_chain.json con las tres patas [...lon/lat], en
orden de conduccion, lista para build_japon.py (mismo esquema que
corredor_chain.json). NO toca corredor_chain.json ni los assets de Akagi.

Uso: python3 extract_haruna.py   (JPN_CACHE_DIR, JPN_HAR_PEN = penalizacion
m/arista a <60 m de patas ya usadas, default 120 como extract_bucle)
"""
import json
import math
import os
from heapq import heappush, heappop

import numpy as np
from PIL import Image

CACHE = os.environ.get("JPN_CACHE_DIR", "/workspace/akagi-cache")
PENALTY_M = float(os.environ.get("JPN_HAR_PEN", "120.0"))
NEAR_M = 60.0
DRIVABLE = {"primary", "secondary", "tertiary", "unclassified",
            "residential", "living_street", "service"}

LAKE = (138.8667, 36.4756)          # 榛名湖 (wikidata 36.4756, 138.8667)
W_UP = "高崎東吾妻線"                # R33 flanco sur (Takasaki)
W_DOWN = "渋川松井田線"              # R33 flanco NE (Shibukawa)
MLON = 111320.0 * math.cos(math.radians(36.48))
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
    named = {W_UP: [], W_DOWN: []}
    adj = {}
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags", {})
        cls = tags.get("highway")
        if cls not in DRIVABLE:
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
        print("ways '%s': %d" % (k, len(v)))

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

    pie_sur = pick(named[W_UP], lambda p: p[1] < 36.455, 350.0)
    pie_ne = pick(named[W_DOWN], lambda p: p[0] > 138.98, 250.0)
    # entrada lago: nodo de cada R33 mas cercano al centro del lago
    def nearest_to_lake(waypts):
        best = None
        for pts in waypts:
            for p in pts:
                d = math.hypot((p[0] - LAKE[0]) * MLON, (p[1] - LAKE[1]) * MLAT)
                if best is None or d < best[0]:
                    best = (d, p)
        return best

    lw = nearest_to_lake(named[W_UP])
    ln = nearest_to_lake(named[W_DOWN])
    print("pie sur  : %.5f,%.5f (cota %.0f m)" % (pie_sur[1][0], pie_sur[1][1], pie_sur[2]))
    print("pie NE   : %.5f,%.5f (cota %.0f m)" % (pie_ne[1][0], pie_ne[1][1], pie_ne[2]))
    print("lago oest: %.5f,%.5f (a %.0f m del centro)" % (lw[1][0], lw[1][1], lw[0]))
    print("lago NE  : %.5f,%.5f (a %.0f m del centro)" % (ln[1][0], ln[1][1], ln[0]))

    def nearest_node(pt):
        best, bd = None, 1e18
        for n in adj:
            d = math.hypot((n[0] - pt[0]) * MLON, (n[1] - pt[1]) * MLAT)
            if d < bd:
                bd, best = d, n
        return best, bd

    A, dA = nearest_node(pie_sur[1])
    B, dB = nearest_node(lw[1])
    C, dC = nearest_node(ln[1])
    D, dD = nearest_node(pie_ne[1])
    print("anchors en grafo a %.0f/%.0f/%.0f/%.0f m de los objetivos"
          % (dA, dB, dC, dD))

    used = []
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
            used.append(p)
            grid.setdefault((int(p[0] // CELL), int(p[1] // CELL)), []).append(p)

    leg1 = dijkstra(A, B, False)
    add_used(leg1)
    leg2 = dijkstra(B, C, True)
    add_used(leg2)
    leg3 = dijkstra(C, D, True)
    add_used(leg3)
    if os.environ.get("JPN_HAR_LOOP"):
        # variante circuito cerrado: el retorno por el llano de Shibukawa a
        # Takasaki cruza la llanura urbana y dispara el bbox (window medida
        # 27.1 km, 106x106 chunks, build ~30 min). Solo con JPN_HAR_LOOP=1.
        leg3 = leg3[:1] + dijkstra(D, A, True)
        add_used(leg3)

    def km(chain):
        return sum(math.hypot((b[0] - a[0]) * MLON, (b[1] - a[1]) * MLAT)
                   for a, b in zip(chain, chain[1:])) / 1000.0

    tot = km(leg1) + km(leg2) + km(leg3)
    print("subida  %d pts, %.1f km" % (len(leg1), km(leg1)))
    print("lago    %d pts, %.1f km" % (len(leg2), km(leg2)))
    print("retorno %d pts, %.1f km" % (len(leg3), km(leg3)))
    print("TOTAL   %.1f km" % tot)

    es = [elev(p[0], p[1]) for p in leg1 + leg2 + leg3]
    es = [e for e in es if e is not None]
    print("cotas: pie sur %.0f -> lago %.0f -> pie NE %.0f (min %.0f max %.0f)"
          % (es[0], max(elev(p[0], p[1]) or 0 for p in leg1 + leg2), es[-1],
             min(es), max(es)))

    out = {"main_chain": leg1, "onuma_chain": leg2, "return_chain": leg3}
    dst = os.path.join(CACHE, "haruna_chain.json")
    json.dump(out, open(dst, "w"))
    print("guardado %s" % dst)


if __name__ == "__main__":
    main()
