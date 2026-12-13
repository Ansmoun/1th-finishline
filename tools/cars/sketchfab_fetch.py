"""Busqueda y descarga de modelos en Sketchfab (API v3).

El token NUNCA vive en este fichero: se lee de la variable de entorno
SKETCHFAB_TOKEN (o del fichero que apunte SKETCHFAB_TOKEN_FILE). Jamas se
imprime en stdout, logs ni errores.

Uso:
  python3 tools/cars/sketchfab_fetch.py search "nissan silvia" \
      [--min-faces N] [--max-faces N] [--pages N] [--salida out.json]
  python3 tools/cars/sketchfab_fetch.py get <uid> <dir_salida>

`search` escribe JSON-lines: uid, name, vertexCount, faceCount, license,
author, url. `get` baja el GLB a <dir>/<uid>.glb y deja <dir>/<uid>.json
con la trazabilidad (sin token).
"""
import argparse
import json
import os
import sys
import time
import urllib.parse
import urllib.request

API = "https://api.sketchfab.com/v3"
UA = {"User-Agent": "Mozilla/5.0 (X11; Linux x86_64) shakotan-pipeline/1.0"}


def token():
    tok = os.environ.get("SKETCHFAB_TOKEN", "").strip()
    if tok:
        return tok
    path = os.environ.get("SKETCHFAB_TOKEN_FILE", "").strip()
    if path and os.path.exists(path):
        with open(path) as f:
            for line in f:
                s = line.strip()
                if len(s) >= 16 and all(c.isalnum() for c in s):
                    return s
    sys.stderr.write("ERROR: SKETCHFAB_TOKEN no definido\n")
    raise SystemExit(2)


def api_get(path, tok, timeout=60):
    req = urllib.request.Request(
        API + path, headers={"Authorization": "Token " + tok, **UA})
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return json.loads(r.read().decode("utf-8"))


def search(q, pages, min_faces, max_faces):
    tok = token()
    out = []
    for page in range(1, pages + 1):
        qs = urllib.parse.urlencode({
            "type": "models", "downloadable": "true", "q": q,
            "count": 24, "page": page,
        })
        try:
            data = api_get("/search?" + qs, tok)
        except Exception as e:
            sys.stderr.write("pagina %d fallo: %s\n" % (page, type(e).__name__))
            break
        for r in data.get("results", []):
            fc = r.get("faceCount") or 0
            if fc and fc < min_faces:
                continue
            if max_faces and fc and fc > max_faces:
                continue
            out.append({
                "uid": r.get("uid"),
                "name": r.get("name"),
                "vertexCount": r.get("vertexCount"),
                "faceCount": fc,
                "license": r.get("license"),
                "author": (r.get("user") or {}).get("username"),
                "url": "https://sketchfab.com/3d-models/%s-%s"
                       % ((r.get("slug") or "model"), r.get("uid")),
            })
        if not data.get("next"):
            break
        time.sleep(0.4)
    return out


def get(uid, outdir):
    tok = token()
    m = api_get("/models/%s" % uid, tok)
    d = api_get("/models/%s/download" % uid, tok)
    os.makedirs(outdir, exist_ok=True)
    glb_url = (d.get("glb") or {}).get("url")
    if not glb_url:
        sys.stderr.write("sin GLB descargable para %s\n" % uid)
        return None
    dst = os.path.join(outdir, uid + ".glb")
    if not (os.path.exists(dst) and os.path.getsize(dst) > 0):
        req = urllib.request.Request(glb_url, headers=UA)
        with urllib.request.urlopen(req, timeout=600) as r, open(dst, "wb") as f:
            while True:
                b = r.read(1 << 20)
                if not b:
                    break
                f.write(b)
    meta = {
        "uid": uid,
        "name": m.get("name"),
        "author": (m.get("user") or {}).get("username"),
        "license": m.get("license"),
        "url": "https://sketchfab.com/3d-models/%s-%s"
               % (m.get("slug") or "model", uid),
        "vertexCount": m.get("vertexCount"),
        "faceCount": m.get("faceCount"),
        "glb_bytes": os.path.getsize(dst),
    }
    with open(os.path.join(outdir, uid + ".json"), "w") as f:
        json.dump(meta, f, indent=1, ensure_ascii=False)
    print(dst)
    return dst


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("search")
    s.add_argument("query")
    s.add_argument("--pages", type=int, default=1)
    s.add_argument("--min-faces", type=int, default=0)
    s.add_argument("--max-faces", type=int, default=0)
    s.add_argument("--salida", default="")
    g = sub.add_parser("get")
    g.add_argument("uid")
    g.add_argument("outdir")
    args = ap.parse_args()
    if args.cmd == "search":
        rows = search(args.query, args.pages, args.min_faces, args.max_faces)
        text = "\n".join(json.dumps(r, ensure_ascii=False) for r in rows)
        if args.salida:
            with open(args.salida, "w") as f:
                f.write(text + ("\n" if text else ""))
        else:
            print(text)
    else:
        get(args.uid, args.outdir)


if __name__ == "__main__":
    main()
