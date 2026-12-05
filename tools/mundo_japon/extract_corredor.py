#!/usr/bin/env python3
"""Extrae la cadena cima -> Lago Onuma del OSM prefectural y la concatena con
la subida existente (akagi_line.json) para el corredor T3.

Estrategia: grafo de nodos OSM con aristas = ways drivables; Dijkstra desde el
nodo mas cercano al final de la subida (plaza del mirador, calculado de
meta.json) hasta el nodo mas cercano a la orilla oeste del Lago Onuma.
Salida: corredor_chain.json {"main_chain": [...lon/lat de la SUBIDA (pie->cima)],
"onuma_chain": [...lon/lat cima->lago]} para build_japon.py.
"""
import json
import math
import os

CACHE = os.environ.get("JPN_CACHE_DIR", "/workspace/akagi-cache")
REPO = os.path.dirname(os.path.abspath(__file__))

LON0, LAT1 = 139.06, 36.58
M_PER_DEG_LON = 111320.0 * math.cos(math.radians(36.5))
M_PER_DEG_LAT = 111320.0

ONUMA = (139.1783, 36.5527)   # centro OSM del Lago Onuma (way 1210046797)
DRIVABLE = {"primary", "secondary", "tertiary", "trunk", "unclassified",
            "residential", "living_street", "service"}


def local_to_lonlat(x, y):
    return LON0 + x / M_PER_DEG_LON, LAT1 - y / M_PER_DEG_LAT


def main():
    meta = json.load(open(os.path.join(REPO, "..", "..", "assets", "mundo_japon", "meta.json")))
    px, pz = meta["mirador_cima"]["x"], meta["mirador_cima"]["z"]
    plaza_ll = local_to_lonlat(px, pz)
    print("plaza del mirador lonlat: %.5f, %.5f" % plaza_ll)

    osm = json.load(open(os.path.join(CACHE, "osm_roads_raw.json")))
    nodes = {}
    adj = {}
    ways = 0
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags", {})
        cls = tags.get("highway")
        if cls not in DRIVABLE:
            continue
        geom = el.get("geometry") or []
        pts = [(g["lon"], g["lat"]) for g in geom]
        if len(pts) < 2:
            continue
        ways += 1
        for a, b in zip(pts, pts[1:]):
            d = math.hypot((b[0] - a[0]) * M_PER_DEG_LON, (b[1] - a[1]) * M_PER_DEG_LAT)
            if d <= 0:
                continue
            adj.setdefault(a, []).append((b, d))
            adj.setdefault(b, []).append((a, d))
        for p in (pts[0], pts[-1]):
            nodes[p] = True
    print("grafo: %d ways drivables, %d nodos con grado 1" % (ways, len(nodes)))

    def nearest(lonlat):
        best, bd = None, 1e18
        for n in adj:
            d = math.hypot((n[0] - lonlat[0]) * M_PER_DEG_LON,
                           (n[1] - lonlat[1]) * M_PER_DEG_LAT)
            if d < bd:
                bd, best = d, n
        return best, bd

    start, ds = nearest(plaza_ll)
    goal, dg = nearest(ONUMA)
    print("start %.5f,%.5f (a %.0f m de la plaza) -> goal %.5f,%.5f (a %.0f m de Onuma)"
          % (start[0], start[1], ds, goal[0], goal[1], dg))

    import heapq
    dist = {start: 0.0}
    prev = {}
    pq = [(0.0, start)]
    while pq:
        d, u = heapq.heappop(pq)
        if d > dist.get(u, 1e18):
            continue
        if u == goal:
            break
        for v, w in adj[u]:
            nd = d + w
            if nd < dist.get(v, 1e18):
                dist[v] = nd
                prev[v] = u
                heapq.heappush(pq, (nd, v))
    if goal not in dist:
        raise SystemExit("Dijkstra no alcanza Onuma")
    chain = [goal]
    while chain[-1] != start:
        chain.append(prev[chain[-1]])
    chain.reverse()
    km = sum(math.hypot((b[0] - a[0]) * M_PER_DEG_LON, (b[1] - a[1]) * M_PER_DEG_LAT)
             for a, b in zip(chain, chain[1:]))
    print("cadena cima->Onuma: %d pts, %.1f km" % (len(chain), km / 1000))

    line = json.load(open(os.path.join(CACHE, "akagi_line.json")))
    main_chain = line["main_chain"][::-1]   # pie -> cima
    out = {"main_chain": main_chain, "onuma_chain": chain}
    json.dump(out, open(os.path.join(CACHE, "corredor_chain.json"), "w"))
    print("guardado %s/corredor_chain.json (subida %d pts + bajada %d pts)"
          % (CACHE, len(main_chain), len(chain)))


if __name__ == "__main__":
    main()
