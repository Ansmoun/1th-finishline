#!/usr/bin/env python3
"""Cierra el bucle de regreso: Onuma -> pie de Ogo sobre el grafo OSM.

Dijkstra desde el nodo mas cercano al final de la bajada (Onuma, ultimo punto
de onuma_chain) hasta el nodo mas cercano al pie de la subida (primer punto de
main_chain). Para forzar un corredor de regreso DISTINTO, toda arista con un
extremo a menos de NEAR_M de cualquier punto de las cadenas ya usadas
(subida+bajada) paga una penalizacion fija (no es exclusion duro: si la
geografia no deja alternativa, se permite con coste).

Entrada: corredor_chain.json del cache (main_chain + onuma_chain).
Salida: el mismo JSON con "return_chain" anadido [...lon/lat onuma->pie],
en orden de conduccion (Onuma primero, pie al final), listo para que
build_japon.py lo concatene.

Uso: python3 extract_bucle.py   (JPN_CACHE_DIR para el cache)
"""
import json
import math
import os

CACHE = os.environ.get("JPN_CACHE_DIR", "/workspace/akagi-cache")
NEAR_M = 60.0
PENALTY_M = float(os.environ.get("JPN_BUCL_PEN", "120.0"))
DRIVABLE = {"primary", "secondary", "tertiary", "trunk", "unclassified",
            "residential", "living_street", "service"}

LON0, LAT1 = 139.06, 36.58
M_PER_DEG_LON = 111320.0 * math.cos(math.radians(36.5))
M_PER_DEG_LAT = 111320.0

CELL = 64.0


def to_local(lon, lat):
    return ((lon - LON0) * M_PER_DEG_LON, (LAT1 - lat) * M_PER_DEG_LAT)


def main():
    path = os.path.join(CACHE, "corredor_chain.json")
    cor = json.load(open(path))
    if "return_chain" in cor:
        print("return_chain ya existe (%d pts); borrando para recalcular"
              % len(cor["return_chain"]))
        del cor["return_chain"]

    main_chain = cor["main_chain"]
    onuma_chain = cor["onuma_chain"]
    used = [to_local(p[0], p[1]) for p in main_chain + onuma_chain]
    start_ll = onuma_chain[-1]
    goal_ll = main_chain[0]
    print("regreso: Onuma %.5f,%.5f -> pie %.5f,%.5f"
          % (start_ll[0], start_ll[1], goal_ll[0], goal_ll[1]))

    gx, gy = to_local(goal_ll[0], goal_ll[1])
    sx, sy = to_local(start_ll[0], start_ll[1])

    osm = json.load(open(os.path.join(CACHE, "osm_roads_raw.json")))
    adj = {}
    for el in osm["elements"]:
        if el.get("type") != "way":
            continue
        tags = el.get("tags", {})
        if tags.get("highway") not in DRIVABLE:
            continue
        geom = el.get("geometry") or []
        pts = [(g["lon"], g["lat"]) for g in geom]
        if len(pts) < 2:
            continue
        for a, b in zip(pts, pts[1:]):
            ax, ay = to_local(a[0], a[1])
            bx, by = to_local(b[0], b[1])
            d = math.hypot(bx - ax, by - ay)
            if d <= 0:
                continue
            adj.setdefault((a[0], a[1]), []).append(((b[0], b[1]), d))
            adj.setdefault((b[0], b[1]), []).append(((a[0], a[1]), d))
    print("grafo: %d nodos" % len(adj))

    grid = {}
    for x, y in used:
        grid.setdefault((int(x // CELL), int(y // CELL)), []).append((x, y))

    def near_used(x, y):
        cx, cy = int(x // CELL), int(y // CELL)
        for ix in (cx - 1, cx, cx + 1):
            for iy in (cy - 1, cy, cy + 1):
                for ux, uy in grid.get((ix, iy), ()):  # noqa: E501
                    if math.hypot(x - ux, y - uy) < NEAR_M:
                        return True
        return False

    def nearest_node(x, y):
        best, bd = None, 1e18
        for n in adj:
            nx, ny = to_local(n[0], n[1])
            d = math.hypot(nx - x, ny - y)
            if d < bd:
                bd, best = d, n
        return best, bd

    s, ds = nearest_node(sx, sy)
    g, dg = nearest_node(gx, gy)
    print("start grafo %.5f,%.5f (a %.0f m de Onuma) -> goal %.5f,%.5f (a %.0f m del pie)"
          % (s[0], s[1], ds, g[0], g[1], dg))

    import heapq
    dist = {s: 0.0}
    prev = {}
    pq = [(0.0, s)]
    while pq:
        d, u = heapq.heappop(pq)
        if d > dist.get(u, 1e18):
            continue
        if u == g:
            break
        for v, w in adj[u]:
            ux, uy = to_local(u[0], u[1])
            pen = PENALTY_M if near_used(ux, uy) else 0.0
            nd = d + w + pen
            if nd < dist.get(v, 1e18):
                dist[v] = nd
                prev[v] = u
                heapq.heappush(pq, (nd, v))
    if g not in dist:
        raise SystemExit("Dijkstra no alcanza el pie de Ogo")
    chain = [g]
    while chain[-1] != s:
        chain.append(prev[chain[-1]])
    chain.reverse()
    km = sum(math.hypot((b[0] - a[0]) * M_PER_DEG_LON, (b[1] - a[1]) * M_PER_DEG_LAT)
             for a, b in zip(chain, chain[1:]))
    print("cadena regreso Onuma->pie: %d pts, %.1f km" % (len(chain), km / 1000))

    cor["return_chain"] = chain
    json.dump(cor, open(path, "w"))
    print("guardado %s (subida %d + bajada %d + regreso %d pts)"
          % (path, len(main_chain), len(onuma_chain), len(chain)))


if __name__ == "__main__":
    main()
