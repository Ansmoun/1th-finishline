/* tuning.c - piezas visuales parametricas del bodykit (M3).
   Alerones generados en C a partir del bbox del modelo: sockets genericos
   para coches stock (frente = -Z, cola = +Z). El espacio de dibujo es el
   mismo que el del GLB: el juego ya aplica la traslacion de centrado
   (ox,oy,oz) y la escala al dibujar el cuerpo, y TuningDraw se inserta
   dentro de ese mismo transform. */
#include "model.h"
#include "save.h"
#include "rlgl.h"
#include "raymath.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

#define TUNING_MAX_MATERIAL_MAPS 12   /* mismo valor que rmodels.c */

static const Color kSpoilerCols[] = {
    { 38, 38, 42, 255 },   /* carbono */
    { 235, 235, 240, 255 },/* blanco */
    { 200, 30, 30, 255 },  /* rojo */
    { 20, 20, 24, 255 },   /* negro */
};
static const char *kSpoilerColNames[] = { "carbono", "blanco", "rojo", "negro" };
#define SPOILER_COL_COUNT ((int)(sizeof(kSpoilerCols) / sizeof(kSpoilerCols[0])))

static const char *kSpoilerNames[] = { "oem", "ducktail", "GT", "biplano", "lip",
                                       "GT bajo", "GT cuello", "GT plano",
                                       "GT medio", "GT alto",
                                       "devpoly A", "devpoly B", "devpoly C",
                                       "Evo VI A", "Evo VI B", "Evo VI C",
                                       "Evo VI D", "Universal A", "Universal B",
                                       "Universal C", "GT3 RS" };

void TuningInit(TuningState *t)
{
    memset(t, 0, sizeof(*t));
}

const char *TuningSpoilerName(int v)
{
    if (v < 0 || v > TUNING_SPOILER_COUNT) return "?";
    return kSpoilerNames[v];
}

const char *TuningSpoilerColorName(int i)
{
    if (i < 0 || i >= SPOILER_COL_COUNT) return "?";
    return kSpoilerColNames[i];
}

/* --- generacion de geometria ------------------------------------------- */

/* Hito 2: piezas de aleron GLB (cache estatico, nunca liberado; misma
   politica que los sets de llantas). */
static const char *kSpoilerGlbPaths[16] = {
    "assets/tuning/alerones/aleron-gt-bajo.glb",
    "assets/tuning/alerones/aleron-gt-cuello.glb",
    "assets/tuning/alerones/aleron-gt-plano.glb",
    "assets/tuning/alerones/aleron-gt-medio.glb",
    "assets/tuning/alerones/aleron-gt-alto.glb",
    "assets/tuning/alerones/aleron-devpoly-a.glb",
    "assets/tuning/alerones/aleron-devpoly-b.glb",
    "assets/tuning/alerones/aleron-devpoly-c.glb",
    "assets/tuning/alerones/aleron-evo6-a.glb",
    "assets/tuning/alerones/aleron-evo6-b.glb",
    "assets/tuning/alerones/aleron-evo6-c.glb",
    "assets/tuning/alerones/aleron-evo6-d.glb",
    "assets/tuning/alerones/aleron-jolly.glb",
    "assets/tuning/alerones/aleron-uni1.glb",
    "assets/tuning/alerones/aleron-uni2.glb",
    "assets/tuning/alerones/aleron-gt3rs.glb",
};
static Model g_spGlbCache[16];
static bool  g_spGlbTried[16];

static Model *SpoilerGlbModel(int idx)
{
    if (idx < 0 || idx >= 16) return NULL;
    if (!g_spGlbTried[idx]) {
        g_spGlbTried[idx] = true;
        Model m;
        if (ModelTryLoadRel(kSpoilerGlbPaths[idx], &m) && m.meshCount > 0)
            g_spGlbCache[idx] = m;
        else
            memset(&g_spGlbCache[idx], 0, sizeof(Model));
    }
    return (g_spGlbCache[idx].meshCount > 0) ? &g_spGlbCache[idx] : NULL;
}

/* --- piezas GLB universales: bumpers, escapes, capos -------------------
   Convencion de piezas (misma que los alerones GLB): origen en la base
   (y=0), centro en x/z, arriba = +Y, largo del coche = Z. Escala y
   anclaje derivados SIEMPRE del bbox del coche y del bbox de la pieza
   (medidos, nada de offsets fijos). Dibujo directo del mesh cacheado
   con Matrix (sin horneado por slot). */

static const char *kPartPaths[TUNING_PART_KIND_COUNT][3] = {
    { "assets/tuning/bumpers/bumper-front-frear.glb" },
    { "assets/tuning/bumpers/bumper-rear-frear.glb" },
    { "assets/tuning/escapes/escape-tg001.glb",
      "assets/tuning/escapes/escape-drift.glb",
      "assets/tuning/escapes/escape-muffler.glb" },
    { "assets/tuning/capos/capo-scoop-a.glb",
      "assets/tuning/capos/capo-scoop-b.glb",
      "assets/tuning/capos/capo-scoop-c.glb" },
};
static const int kPartCounts[TUNING_PART_KIND_COUNT] = {
    TUNING_BUMPERF_COUNT, TUNING_BUMPERR_COUNT,
    TUNING_ESCAPE_COUNT, TUNING_CAPO_COUNT,
};
static const char *kPartNames[TUNING_PART_KIND_COUNT][4] = {
    { "oem", "frear" },
    { "oem", "frear" },
    { "oem", "punta tg001", "sistema drift", "muffler" },
    { "oem", "scoop A", "scoop B", "scoop C" },
};
static Model g_partCache[TUNING_PART_KIND_COUNT][3];
static bool  g_partTried[TUNING_PART_KIND_COUNT][3];

static Model *PartGlbModel(int kind, int idx)
{
    if (kind < 0 || kind >= TUNING_PART_KIND_COUNT) return NULL;
    if (idx < 0 || idx >= kPartCounts[kind]) return NULL;
    if (!g_partTried[kind][idx]) {
        g_partTried[kind][idx] = true;
        Model m;
        if (ModelTryLoadRel(kPartPaths[kind][idx], &m) && m.meshCount > 0)
            g_partCache[kind][idx] = m;
        else
            memset(&g_partCache[kind][idx], 0, sizeof(Model));
    }
    Model *g = &g_partCache[kind][idx];
    return (g->meshCount > 0 && g->meshes[0].vertices != NULL) ? g : NULL;
}

static void TuningEnsureDims(ModelSlot *slot)
{
    TuningState *t = &slot->tuning;
    if (t->dimsValid) return;
    BoundingBox bb = GetModelBoundingBox(slot->model);
    t->bmin = bb.min;
    t->bmax = bb.max;
    t->len = bb.max.z - bb.min.z;
    t->wid = bb.max.x - bb.min.x;
    t->hgt = bb.max.y - bb.min.y;
    t->dimsValid = true;
}

/* Anclaje de la pieza kind/idx sobre el coche del slot: base (posicion
   del origen de la pieza: base, centro x/z) y escala. Devuelve false si
   la pieza no cargo. */
/* --- anclajes.json (esquema aprobado 2026-12-13) -------------------------
   cars/<id>/anclajes.json, id = nombre del GLB del coche sin extension.
   Convencion del JSON (Blender): morro +Y, arriba +Z, derecha +X; origen
   centro X/Y, suelo z=0. El motor usa Z como largo (morro -Z), asi que
   engine.z = -json.y, engine.y = suelo + json.z_suelo, engine.x = json.x. */

typedef struct {
    Vector3 centroide;
    Vector3 normal;
    float radio;
    bool ok;
} AnclaZona;

typedef struct {
    AnclaZona ruedaFR, ruedaFL, ruedaRR, ruedaRL;
    AnclaZona aleron, capo, bfront, brear;
    bool valid;
} AnclajesCar;

static void AnclaParseVec(const char *p, Vector3 *v)
{
    float x, y, z;
    if (p != NULL && sscanf(p, "[ %f , %f , %f", &x, &y, &z) == 3) {
        v->x = x; v->y = y; v->z = z;
    }
}

/* Campo "campo": [a, b, c] dentro del bloque de la zona dada. */
static const char *AnclaFind(const char *js, const char *zona, const char *campo)
{
    char key[64];
    snprintf(key, sizeof(key), "\"%s\"", zona);
    const char *z = strstr(js, key);
    if (z == NULL) return NULL;
    const char *end = strchr(z + 1, '"');
    if (end == NULL) end = z + strlen(z);
    snprintf(key, sizeof(key), "\"%s\"", campo);
    const char *c = strstr(z, key);
    if (c == NULL || c > end) return NULL;
    c = strchr(c + strlen(key), '[');
    if (c == NULL || c > end) return NULL;
    return c;
}

static bool AnclajesLoad(const char *glbPath, AnclajesCar *a)
{
    memset(a, 0, sizeof(*a));
    if (glbPath == NULL || glbPath[0] == '\0') return false;
    const char *slash = strrchr(glbPath, '/');
    const char *base = slash ? slash + 1 : glbPath;
    const char *dot = strrchr(base, '.');
    int idlen = dot ? (int)(dot - base) : (int)strlen(base);
    if (idlen <= 0 || idlen > 90) return false;
    char path[220];
    snprintf(path, sizeof(path), "cars/%.*s/anclajes.json", idlen, base);
    FILE *f = fopen(path, "rb");
    if (f == NULL) return false;
    char js[8192];
    size_t n = fread(js, 1, sizeof(js) - 1, f);
    fclose(f);
    js[n] = '\0';
    const char *p;
    if ((p = AnclaFind(js, "rueda_FR", "centroide")) != NULL)
        { AnclaParseVec(p, &a->ruedaFR.centroide); a->ruedaFR.ok = true; }
    if ((p = AnclaFind(js, "rueda_FL", "centroide")) != NULL)
        { AnclaParseVec(p, &a->ruedaFL.centroide); a->ruedaFL.ok = true; }
    if ((p = AnclaFind(js, "rueda_RR", "centroide")) != NULL)
        { AnclaParseVec(p, &a->ruedaRR.centroide); a->ruedaRR.ok = true; }
    if ((p = AnclaFind(js, "rueda_RL", "centroide")) != NULL)
        { AnclaParseVec(p, &a->ruedaRL.centroide); a->ruedaRL.ok = true; }
    if ((p = AnclaFind(js, "aleron", "centroide")) != NULL)
        { AnclaParseVec(p, &a->aleron.centroide); a->aleron.ok = true; }
    if ((p = AnclaFind(js, "capo", "centroide")) != NULL)
        { AnclaParseVec(p, &a->capo.centroide); a->capo.ok = true; }
    if ((p = AnclaFind(js, "bumper_front", "centroide")) != NULL)
        { AnclaParseVec(p, &a->bfront.centroide); a->bfront.ok = true; }
    if ((p = AnclaFind(js, "bumper_rear", "centroide")) != NULL)
        { AnclaParseVec(p, &a->brear.centroide); a->brear.ok = true; }
    a->valid = true;
    return a->bfront.ok || a->brear.ok || a->capo.ok || a->aleron.ok;
}

static bool PartAnchor(const ModelSlot *slot, int kind, int idx,
                       Vector3 *base, float *outS, BoundingBox *outPb)
{
    Model *g = PartGlbModel(kind, idx);
    if (g == NULL) return false;
    TuningEnsureDims((ModelSlot *)slot);
    const TuningState *t = &slot->tuning;
    BoundingBox pb = GetModelBoundingBox(*g);
    float px = pb.max.x - pb.min.x;
    float pz = pb.max.z - pb.min.z;
    float cx = 0.5f * (t->bmin.x + t->bmax.x);
    float s;
    Vector3 a;

    AnclajesCar anc;
    bool hasAnc = AnclajesLoad(slot->path, &anc);

    if (kind == TUNING_PART_BUMPERF || kind == TUNING_PART_BUMPERR) {
        s = (px > 1e-6f) ? 0.94f * t->wid / px : 1.0f;
        a.x = cx;
        a.y = t->bmin.y + 0.16f * t->hgt;
        if (kind == TUNING_PART_BUMPERF) {
            if (hasAnc && anc.bfront.ok) {
                a.x = cx + anc.bfront.centroide.x;
                a.y = t->bmin.y + anc.bfront.centroide.z;
                a.z = -anc.bfront.centroide.y + 0.35f * pz * s;
            } else
                a.z = t->bmin.z + 0.35f * pz * s;
        } else {
            if (hasAnc && anc.brear.ok) {
                a.x = cx + anc.brear.centroide.x;
                a.y = t->bmin.y + anc.brear.centroide.z;
                a.z = -anc.brear.centroide.y - 0.35f * pz * s;
            } else
                a.z = t->bmax.z - 0.35f * pz * s;
        }
    } else if (kind == TUNING_PART_ESCAPE) {
        if (pz > 2.0f) {
            /* sistema completo: escala por longitud del coche, acotada
               por altura (el GLB trae un tramo vertical muy alto) */
            float py = pb.max.y - pb.min.y;
            float sLen = (pz > 1e-6f) ? 0.35f * t->len / pz : 1.0f;
            float sHgt = (py > 1e-6f) ? 0.35f * t->hgt / py : 1.0f;
            s = (sLen < sHgt) ? sLen : sHgt;
            a.x = cx;
        } else if (px > 0.8f) {
            /* muffler ancho: escala por anchura */
            s = (px > 1e-6f) ? 0.30f * t->wid / px : 1.0f;
            a.x = cx;
        } else {
            /* punta: diametro ~7.5% de la via, montada a un lado */
            s = (px > 1e-6f) ? 0.075f * t->wid / px : 1.0f;
            a.x = cx + 0.18f * t->wid;
        }
        a.y = t->bmin.y + 0.10f * t->hgt;
        a.z = t->bmax.z + 0.03f * t->len - 0.5f * pz * s;
    } else {
        /* capo: sobre el capo delantero (hood ~68% de la altura total) */
        s = (px > 1e-6f) ? 0.32f * t->wid / px : 1.0f;
        a.x = cx;
        if (hasAnc && anc.capo.ok) {
            a.x = cx + anc.capo.centroide.x;
            a.y = t->bmin.y + anc.capo.centroide.z;
            a.z = -anc.capo.centroide.y;
        } else {
            a.y = t->bmax.y * 0.68f - 0.02f * t->hgt;
            a.z = t->bmin.z + 0.20f * t->len;
        }
        /* la pieza no debe sobresalir del morro (soarer81: kit de vinilos
           con capas apiladas y pieza de capo larga, sin zona capo medida) */
        float frontEdge = a.z + pb.min.z * s;
        float zMinOk = t->bmin.z - 0.02f * t->len;
        if (frontEdge < zMinOk) a.z += zMinOk - frontEdge;
    }
    *base = a;
    *outS = s;
    if (outPb) *outPb = pb;
    return true;
}

int TuningPartAABB(const ModelSlot *slot, int kind, int v,
                   Vector3 *omin, Vector3 *omax)
{
    if (v <= 0) return -1;
    int idx = v - 1;
    Vector3 base;
    float s;
    BoundingBox pb;
    if (!PartAnchor(slot, kind, idx, &base, &s, &pb)) return -1;
    Vector3 c[8] = {
        { pb.min.x, pb.min.y, pb.min.z }, { pb.max.x, pb.min.y, pb.min.z },
        { pb.min.x, pb.max.y, pb.min.z }, { pb.max.x, pb.max.y, pb.min.z },
        { pb.min.x, pb.min.y, pb.max.z }, { pb.max.x, pb.min.y, pb.max.z },
        { pb.min.x, pb.max.y, pb.max.z }, { pb.max.x, pb.max.y, pb.max.z },
    };
    Vector3 mn = { 1e9f, 1e9f, 1e9f }, mx = { -1e9f, -1e9f, -1e9f };
    for (int i = 0; i < 8; i++) {
        Vector3 p = { base.x + c[i].x * s, base.y + c[i].y * s,
                      base.z + c[i].z * s };
        if (p.x < mn.x) mn.x = p.x;
        if (p.y < mn.y) mn.y = p.y;
        if (p.z < mn.z) mn.z = p.z;
        if (p.x > mx.x) mx.x = p.x;
        if (p.y > mx.y) mx.y = p.y;
        if (p.z > mx.z) mx.z = p.z;
    }
    if (omin) *omin = mn;
    if (omax) *omax = mx;
    return 0;
}

const char *TuningPartName(int kind, int v)
{
    if (kind < 0 || kind >= TUNING_PART_KIND_COUNT) return "?";
    if (v < 0 || v > kPartCounts[kind]) return "?";
    return kPartNames[kind][v];
}

static void TuningCyclePart(int *field, int count)
{
    *field = (*field + 1) % (count + 1);
}

void TuningCycleBumperF(ModelSlot *slot)
{
    (void)slot;
    TuningCyclePart(&slot->tuning.bumperF, TUNING_BUMPERF_COUNT);
}

void TuningCycleBumperR(ModelSlot *slot)
{
    (void)slot;
    TuningCyclePart(&slot->tuning.bumperR, TUNING_BUMPERR_COUNT);
}

void TuningCycleEscape(ModelSlot *slot)
{
    (void)slot;
    TuningCyclePart(&slot->tuning.escape, TUNING_ESCAPE_COUNT);
}

void TuningCycleCapo(ModelSlot *slot)
{
    (void)slot;
    TuningCyclePart(&slot->tuning.capo, TUNING_CAPO_COUNT);
}

typedef struct {
    Vector3 *pos;
    Vector3 *nrm;
    unsigned short *idx;
    int vcount, icount;
    int vcap, icap;
} Builder;

static void BuilderInit(Builder *b)
{
    b->vcap = 128;
    b->icap = 192;
    b->pos = (Vector3 *)MemAlloc(b->vcap * sizeof(Vector3));
    b->nrm = (Vector3 *)MemAlloc(b->vcap * sizeof(Vector3));
    b->idx = (unsigned short *)MemAlloc(b->icap * sizeof(unsigned short));
    b->vcount = 0;
    b->icount = 0;
}

static void BuilderBox(Builder *b, Vector3 c, Vector3 half, float rotXDeg)
{
    if (b->vcount + 24 > b->vcap) {
        b->vcap *= 2;
        b->pos = (Vector3 *)MemRealloc(b->pos, b->vcap * sizeof(Vector3));
        b->nrm = (Vector3 *)MemRealloc(b->nrm, b->vcap * sizeof(Vector3));
    }
    if (b->icount + 36 > b->icap) {
        b->icap *= 2;
        b->idx = (unsigned short *)MemRealloc(b->idx, b->icap * sizeof(unsigned short));
    }
    float a = rotXDeg * DEG2RAD;
    float ca = cosf(a), sa = sinf(a);
    int base = b->vcount;
    /* 6 caras, 4 vertices por cara, normales rotadas en X */
    Vector3 normals[6] = {
        { 0, 0, -1 }, { 0, 0, 1 }, { 0, 1, 0 },
        { 0, -1, 0 }, { -1, 0, 0 }, { 1, 0, 0 },
    };
    Vector3 corners[6][4] = {
        { { -1, -1, -1 }, { 1, -1, -1 }, { 1, 1, -1 }, { -1, 1, -1 } },
        { { 1, -1, 1 }, { -1, -1, 1 }, { -1, 1, 1 }, { 1, 1, 1 } },
        { { -1, 1, -1 }, { 1, 1, -1 }, { 1, 1, 1 }, { -1, 1, 1 } },
        { { -1, -1, 1 }, { 1, -1, 1 }, { 1, -1, -1 }, { -1, -1, -1 } },
        { { -1, -1, 1 }, { -1, -1, -1 }, { -1, 1, -1 }, { -1, 1, 1 } },
        { { 1, -1, -1 }, { 1, -1, 1 }, { 1, 1, 1 }, { 1, 1, -1 } },
    };
    for (int f = 0; f < 6; f++) {
        Vector3 n = normals[f];
        Vector3 rn = { n.x, ca * n.y - sa * n.z, sa * n.y + ca * n.z };
        for (int k = 0; k < 4; k++) {
            Vector3 p = { c.x + corners[f][k].x * half.x,
                          c.y + corners[f][k].y * half.y,
                          c.z + corners[f][k].z * half.z };
            /* rotar el offset respecto al centro en X */
            Vector3 o = { p.x - c.x, p.y - c.y, p.z - c.z };
            Vector3 ro = { o.x, ca * o.y - sa * o.z, sa * o.y + ca * o.z };
            b->pos[b->vcount] = (Vector3){ c.x + ro.x, c.y + ro.y, c.z + ro.z };
            b->nrm[b->vcount] = rn;
            b->vcount++;
        }
        unsigned short s = (unsigned short)base;
        unsigned short quad[6] = { 0, 1, 2, 0, 2, 3 };
        for (int k = 0; k < 6; k++)
            b->idx[b->icount++] = (unsigned short)(s + (unsigned short)quad[k]);
        base += 4;
    }
}

static void TuningBuildMesh(ModelSlot *slot)
{
    TuningState *t = &slot->tuning;
    if (t->meshBuilt) {
        UnloadMesh(t->mesh);
        t->meshBuilt = false;
    }
    if (t->spoiler <= 0) return;

    if (!t->dimsValid) {
        BoundingBox bb = GetModelBoundingBox(slot->model);
        t->bmin = bb.min;
        t->bmax = bb.max;
        t->len = bb.max.z - bb.min.z;
        t->wid = bb.max.x - bb.min.x;
        t->hgt = bb.max.y - bb.min.y;
        t->dimsValid = true;
    }

    Builder b;
    BuilderInit(&b);
    float cx = 0.5f * (t->bmin.x + t->bmax.x);
    float tailZ = t->bmax.z;
    float deckY = t->bmax.y * 0.72f;
    float wingW = 0.66f * t->wid;
    float wingThick = 0.030f * t->len;

    /* Hito 2: alerones GLB en coordenadas de pieza (origen en la base de
       los soportes, centro XY del coche, ancho normalizado 1.7/1.8 m,
       arriba = +Y, largo del coche = Z). El anclaje se deriva SIEMPRE del
       bbox del coche (B4: nada de offsets fijos globales): escala por el
       ancho de via (0.66*wid, igual que el GT procedural) y apoyo en
       deckY/tailZ medidos del modelo del slot. */
    if (t->spoiler >= 5 && t->spoiler <= TUNING_SPOILER_COUNT) {
        Model *g = SpoilerGlbModel(t->spoiler - 5);
        if (g == NULL || g->meshCount <= 0 || g->meshes[0].vertices == NULL)
            return;
        Mesh src = g->meshes[0];
        BoundingBox pb = GetModelBoundingBox(*g);
        float pw = pb.max.x - pb.min.x;
        float s = (pw > 1e-6f) ? wingW / pw : 1.0f;
        float mountY = deckY;
        float mountZ = tailZ - 0.055f * t->len;
        AnclajesCar anc;
        if (AnclajesLoad(slot->path, &anc) && anc.aleron.ok) {
            mountY = t->bmin.y + anc.aleron.centroide.z;
            mountZ = -anc.aleron.centroide.y;
        }
        int vc = src.vertexCount;
        Mesh dst;
        memset(&dst, 0, sizeof(Mesh));
        dst.vertexCount = vc;
        dst.triangleCount = src.triangleCount;
        dst.vertices = (float *)MemAlloc(vc * 3 * sizeof(float));
        for (int i = 0; i < vc; i++) {
            dst.vertices[i * 3 + 0] = cx + src.vertices[i * 3 + 0] * s;
            dst.vertices[i * 3 + 1] = mountY + src.vertices[i * 3 + 1] * s;
            dst.vertices[i * 3 + 2] = mountZ + src.vertices[i * 3 + 2] * s;
        }
        if (src.texcoords != NULL) {
            dst.texcoords = (float *)MemAlloc(vc * 2 * sizeof(float));
            memcpy(dst.texcoords, src.texcoords, vc * 2 * sizeof(float));
        }
        if (src.normals != NULL) {
            dst.normals = (float *)MemAlloc(vc * 3 * sizeof(float));
            memcpy(dst.normals, src.normals, vc * 3 * sizeof(float));
        }
        if (src.indices != NULL) {
            dst.indices = (unsigned short *)MemAlloc(src.triangleCount * 3 * sizeof(unsigned short));
            memcpy(dst.indices, src.indices, src.triangleCount * 3 * sizeof(unsigned short));
        }
        /* Hito 2 fix: NO pasar colors propios. En el camino GL11/software
           (PLATFORM_MEMORY) DrawMesh activa GL_COLOR_ARRAY si la malla trae
           colors y el color por-vertice SOBRESCRIBE rlColor4ub (el color del
           material): una malla con colors blancos se dibuja BLANCA sobre
           fondo claro = invisible. Sin array de colors manda el color del
           material (baseColorFactor del GLB), que es lo correcto aqui. */
        dst.colors = NULL;
        /* En GL33/desktop el dibujado va por VAO: sin UploadMesh la copia
           no existe en GPU. En software (PLATFORM_MEMORY) UploadMesh es
           no-op (vaoId queda 0 y DrawMesh GL11 lee los punteros CPU), asi
           que esta llamada es segura en ambas plataformas. */
        UploadMesh(&dst, false);
        t->mesh = dst;
        t->meshBuilt = true;
        return;
    }

    if (t->spoiler == 1) {
        /* ducktail: plano bajo pegado a la cola, con attack angle */
        BuilderBox(&b,
                   (Vector3){ cx, deckY + 1.6f * wingThick, tailZ - 0.075f * t->len },
                   (Vector3){ 0.5f * wingW, wingThick, 0.065f * t->len }, -14.0f);
    } else if (t->spoiler == 4) {
        /* B4: lip - lamina fina pegada al canto de la cola, sin soportes
           ni attack angle agresivo (estetica discreta) */
        BuilderBox(&b,
                   (Vector3){ cx, deckY + 0.8f * wingThick, tailZ - 0.018f * t->len },
                   (Vector3){ 0.46f * wingW, 0.45f * wingThick, 0.030f * t->len },
                   -6.0f);
    } else if (t->spoiler == 2 || t->spoiler == 3) {
        /* GT y biplano: plano elevado + 2 soportes inclinados */
        float wingY = deckY + 0.075f * t->len;
        float wingZ = tailZ - 0.055f * t->len;
        float rot = -10.0f;
        BuilderBox(&b, (Vector3){ cx, wingY, wingZ },
                   (Vector3){ 0.5f * wingW, wingThick, 0.075f * t->len }, rot);
        float supX = 0.30f * wingW;
        for (int s = 0; s < 2; s++) {
            float px = (s == 0) ? cx - supX : cx + supX;
            BuilderBox(&b, (Vector3){ px, 0.5f * (deckY + wingY), wingZ + 0.012f * t->len },
                       (Vector3){ 0.014f * t->len, 0.5f * (wingY - deckY), 0.014f * t->len },
                       0.0f);
        }
        if (t->spoiler == 3) {
            /* segundo plano (bi-plane) por debajo del principal */
            BuilderBox(&b, (Vector3){ cx, deckY + 0.030f * t->len, wingZ + 0.030f * t->len },
                       (Vector3){ 0.5f * wingW, wingThick, 0.055f * t->len }, rot);
        }
    }

    Mesh mesh = { 0 };
    mesh.vertexCount = b.vcount;
    mesh.triangleCount = b.icount / 3;
    mesh.vertices = (float *)MemAlloc(b.vcount * 3 * sizeof(float));
    mesh.normals = (float *)MemAlloc(b.vcount * 3 * sizeof(float));
    mesh.texcoords = (float *)MemAlloc(b.vcount * 2 * sizeof(float));
    for (int i = 0; i < b.vcount; i++) {
        mesh.vertices[3 * i] = b.pos[i].x;
        mesh.vertices[3 * i + 1] = b.pos[i].y;
        mesh.vertices[3 * i + 2] = b.pos[i].z;
        mesh.normals[3 * i] = b.nrm[i].x;
        mesh.normals[3 * i + 1] = b.nrm[i].y;
        mesh.normals[3 * i + 2] = b.nrm[i].z;
        mesh.texcoords[2 * i] = 0.5f;
        mesh.texcoords[2 * i + 1] = 0.5f;
    }
    mesh.indices = (unsigned short *)MemAlloc(b.icount * sizeof(unsigned short));
    memcpy(mesh.indices, b.idx, b.icount * sizeof(unsigned short));
    MemFree(b.pos);
    MemFree(b.nrm);
    MemFree(b.idx);
    UploadMesh(&mesh, false);
    t->mesh = mesh;
    t->meshBuilt = true;
}

void TuningCycleSpoiler(ModelSlot *slot)
{
    TuningState *t = &slot->tuning;
    t->spoiler = (t->spoiler + 1) % (TUNING_SPOILER_COUNT + 1);
    TuningBuildMesh(slot);
}

void TuningCycleSpoilerColor(ModelSlot *slot)
{
    slot->tuning.colorIdx = (slot->tuning.colorIdx + 1) % SPOILER_COL_COUNT;
}

void TuningDraw(const ModelSlot *slot)
{
    const TuningState *t = &slot->tuning;
    static Material mat = { 0 };
    static int lastColor = -1;
    if (mat.shader.id == 0) {
        mat = LoadMaterialDefault();
    }
    if (lastColor != t->colorIdx) {
        mat.maps[MATERIAL_MAP_ALBEDO].color = kSpoilerCols[t->colorIdx];
        lastColor = t->colorIdx;
    }
    /* mismas caras internas que ModelDrawBody (QUEJAS 2026-12-12): los
       bumpers son carcasas huecas y el aleron mesh tiene pared simple;
       con backface culling activo se ve el piso a traves de la pieza */
    rlDisableBackfaceCulling();
    if (t->spoiler > 0 && t->meshBuilt) {
        rlTranslatef(slot->ox, slot->oy, slot->oz);
        DrawMesh(t->mesh, mat, MatrixIdentity());
        rlTranslatef(-slot->ox, -slot->oy, -slot->oz);
    }

    /* piezas GLB universales: con SU material del GLB (texturas/factor de
       color de origen), no con el tinte del aleron */
    static const int kKinds[TUNING_PART_KIND_COUNT] = {
        TUNING_PART_BUMPERF, TUNING_PART_BUMPERR,
        TUNING_PART_ESCAPE, TUNING_PART_CAPO
    };
    for (int k = 0; k < TUNING_PART_KIND_COUNT; k++) {
        int kind = kKinds[k];
        int v;
        switch (kind) {
        case TUNING_PART_BUMPERF: v = t->bumperF; break;
        case TUNING_PART_BUMPERR: v = t->bumperR; break;
        case TUNING_PART_ESCAPE:  v = t->escape;  break;
        default:                  v = t->capo;    break;
        }
        if (v <= 0) continue;
        Vector3 a;
        float s;
        BoundingBox pb;
        if (!PartAnchor(slot, kind, v - 1, &a, &s, &pb)) continue;
        Model *g = PartGlbModel(kind, v - 1);
        if (g == NULL) continue;
        rlTranslatef(slot->ox + a.x, slot->oy + a.y, slot->oz + a.z);
        rlScalef(s, s, s);
        Material *pm = &mat;
        DrawMesh(g->meshes[0], *pm, MatrixIdentity());
        rlScalef(1.0f / s, 1.0f / s, 1.0f / s);
        rlTranslatef(-(slot->ox + a.x), -(slot->oy + a.y), -(slot->oz + a.z));
    }
    rlEnableBackfaceCulling();
}

void TuningUnload(TuningState *t)
{
    if (t->meshBuilt) {
        UnloadMesh(t->mesh);
        t->meshBuilt = false;
    }
    t->dimsValid = false;
}

/* --- M5: llantas reemplazables (Kenney Car Kit, CC0) -------------------
   Cada set Kenney se carga UNA vez (cache estatico, nunca se libera) y por
   rueda del coche se hornea una copia escalada a medida del mesh: pivote en
   origen, eje del axle = X y plano Y-Z, igual que la convencion de
   ModelDrawWheels. Los sub-Modelos originales comparten buffers del padre
   (nunca UnloadModel/UnloadMesh sobre ellos): se respaldan tal cual y se
   restauran con memcpy; solo los meshes horneados (copias independientes)
   se liberan con UnloadMesh. */

static const char *kWheelPaths[TUNING_WHEELSET_COUNT] = {
    "assets/tuning/llantas/wheel-dark.glb",
    "assets/tuning/llantas/wheel-default.glb",
    "assets/tuning/llantas/wheel-racing.glb",
    "assets/tuning/llantas/wheel-tractor-back.glb",
    "assets/tuning/llantas/wheel-tractor-dark-back.glb",
    "assets/tuning/llantas/wheel-tractor-dark-front.glb",
    "assets/tuning/llantas/wheel-tractor-front.glb",
    "assets/tuning/llantas/wheel-truck.glb",
};
static const char *kWheelNames[TUNING_WHEELSET_COUNT] = {
    "deportiva", "clasica", "racing", "tractor A",
    "tractor B", "tractor C", "tractor D", "camion",
};
static Model g_wheelCache[TUNING_WHEELSET_COUNT];
static bool  g_wheelTried[TUNING_WHEELSET_COUNT];

/* Hito 2: sets de rin GLB (DevPoly3D, CC-BY) montados DESPUES de los rines
   procedurales para no remapear los wheelSet guardados. Cada GLB es una
   rueda completa (neumatico + rin + pinza de freno) en coordenadas de
   pieza: pivote en el centro, eje del axle = X y plano Y-Z, igual que los
   sets Kenney. BakeWheel se escala a las medidas de cada rueda del coche. */
static const char *kRimGlbPaths[TUNING_RIMGLB_COUNT] = {
    "assets/tuning/rines/rin-devpoly-a.glb",
    "assets/tuning/rines/rin-devpoly-b.glb",
    "assets/tuning/rines/rin-devpoly-c.glb",
    "assets/tuning/rines/rin-devpoly-d.glb",
    "assets/tuning/rines/rin-devpoly-e.glb",
    "assets/tuning/rines/rin-devpoly-f.glb",
    "assets/tuning/rines/rin-devpoly-g.glb",
    "assets/tuning/rines/rin-devpoly-h.glb",
    "assets/tuning/rines/rin-devpoly-i.glb",
    "assets/tuning/rines/rin-devpoly-j.glb",
};
static const char *kRimGlbNames[TUNING_RIMGLB_COUNT] = {
    "devpoly A", "devpoly B", "devpoly C", "devpoly D", "devpoly E",
    "devpoly F", "devpoly G", "devpoly H", "devpoly I", "devpoly J",
};
static Model g_rimGlbCache[TUNING_RIMGLB_COUNT];
static bool  g_rimGlbTried[TUNING_RIMGLB_COUNT];

static int RimGlbBase(void)
{
    return TUNING_WHEELSET_COUNT + ModelRimStyleCount();
}

/* A4: rines procedurales (ModelRimMake, 3 estilos sin GLB) montables como
   sets wheelSet = TUNING_WHEELSET_COUNT+1..: cada rueda queda compuesta por
   el neumatico original horneado + la malla del rin construida a su medida
   (dia/wid medidos de la rueda, tinte del coche). */
int TuningWheelSetCount(void)
{
    return RimGlbBase() + TUNING_RIMGLB_COUNT;
}

/* Precios de los sets de rin GLB DevPoly (wheelSet = RimGlbBase()+1 ..
 * TuningWheelSetCount(), hoy 12-16), progresivos por encima de los rines
 * procedurales de garage (950/1400/1900). GarageWsetPrecio solo cubre
 * llantas Kenney + 3 rines procedurales (kRimPrecio[3]), asi que los
 * sets 12-16 del Hito 2 quedaban sin precio (-1): la fuente de verdad de
 * SU precio vive aqui y garage cae en ella con el patch sugerido de la
 * ENTREGA (mientras tanto devuelve su precio y garage lo ignora). */
static const int kRimGlbPrecio[TUNING_RIMGLB_COUNT] = {
    1600, 1800, 2000, 2200, 2400, 2600, 2800, 3000, 3200, 3400
};

int TuningWheelSetPrecio(int idx)
{
    if (idx <= 0) return -1;
    if (idx <= TUNING_WHEELSET_COUNT) return -1;
    int rb = RimGlbBase();
    if (idx <= rb) return -1;
    if (idx <= TuningWheelSetCount())
        return kRimGlbPrecio[idx - rb - 1];
    return -1;
}

const char *TuningWheelName(int v)
{
    if (v <= 0) return "originales";
    if (v <= TUNING_WHEELSET_COUNT) return kWheelNames[v - 1];
    int rb = RimGlbBase();
    if (v <= rb)
        return ModelRimName(v - TUNING_WHEELSET_COUNT - 1);
    if (v <= TuningWheelSetCount())
        return kRimGlbNames[v - rb - 1];
    return "?";
}

static Model *WheelSetBase(int idx)
{
    if (idx < 0 || idx >= TUNING_WHEELSET_COUNT) return NULL;
    if (!g_wheelTried[idx]) {
        g_wheelTried[idx] = true;
        Model m;
        if (ModelTryLoadRel(kWheelPaths[idx], &m) && m.meshCount > 0)
            g_wheelCache[idx] = m;
        else
            memset(&g_wheelCache[idx], 0, sizeof(Model));
    }
    return (g_wheelCache[idx].meshCount > 0) ? &g_wheelCache[idx] : NULL;
}

static float WheelMeshDiameter(const Mesh *m)
{
    BoundingBox bb = GetMeshBoundingBox(*m);
    float dy = bb.max.y - bb.min.y;
    float dz = bb.max.z - bb.min.z;
    return fmaxf(dy, dz);
}

static float MeshWidth(const Mesh *m)
{
    BoundingBox bb = GetMeshBoundingBox(*m);
    return bb.max.x - bb.min.x;
}

/* E2: Z-fighting de rines. El rin procedural (ModelRimBuildMesh) pone su
 * cara/radios en los planos laterales X = +-hw (RimFace/RimBand a +-hw,
 * hub/radios a +-0.95hw): exactamente los planos de las caras del GLB
 * (medido: caras GLB en +-0.94..1.00*hw). Se descartan solo las caras
 * AXIALES coplanares con esos planos (|nx|>0.85 y centroide a <0.06*wid
 * de +-hw): el rin procedural queda sin geometria coplanar debajo y el
 * resto del neumatico (barril/hombros, no coplanar) se conserva. Guard:
 * si el descarte dejaria <4 tris, no se toca (malla degenerada; el GLB
 * puede traer sub-mallas de 6 tris por pieza). */
static bool StripRimFaces(Mesh *m)
{
    if (m->vertices == NULL || m->vertexCount < 9) return false;
    float xmin = 1e9f, xmax = -1e9f, ymin = 1e9f, ymax = -1e9f;
    float zmin = 1e9f, zmax = -1e9f;
    for (int v = 0; v < m->vertexCount; v++) {
        float x = m->vertices[v * 3 + 0], y = m->vertices[v * 3 + 1], z = m->vertices[v * 3 + 2];
        if (x < xmin) xmin = x;
        if (x > xmax) xmax = x;
        if (y < ymin) ymin = y;
        if (y > ymax) ymax = y;
        if (z < zmin) zmin = z;
        if (z > zmax) zmax = z;
    }
    float rO = 0.5f * fmaxf(ymax - ymin, zmax - zmin);
    float hw = 0.5f * (xmax - xmin);
    float band = 0.06f * (xmax - xmin);
    if (rO <= 0.0f || hw <= 0.0f) return false;

    int triCount = (m->indices != NULL) ? m->triangleCount : m->vertexCount / 3;
    if (triCount < 4) return false;
    unsigned short *idx = (unsigned short *)MemAlloc(triCount * 3 * sizeof(unsigned short));
    int kept = 0;
    for (int t = 0; t < triCount; t++) {
        unsigned short i0, i1, i2;
        if (m->indices != NULL) {
            i0 = m->indices[t * 3 + 0]; i1 = m->indices[t * 3 + 1]; i2 = m->indices[t * 3 + 2];
        } else {
            i0 = (unsigned short)(t * 3); i1 = (unsigned short)(t * 3 + 1); i2 = (unsigned short)(t * 3 + 2);
        }
        float ax = m->vertices[i0 * 3 + 0], ay = m->vertices[i0 * 3 + 1], az = m->vertices[i0 * 3 + 2];
        float bx = m->vertices[i1 * 3 + 0], by = m->vertices[i1 * 3 + 1], bz = m->vertices[i1 * 3 + 2];
        float cx = m->vertices[i2 * 3 + 0], cyy = m->vertices[i2 * 3 + 1], cz2 = m->vertices[i2 * 3 + 2];
        float ux = bx - ax, uy = by - ay, uz = bz - az;
        float vx = cx - ax, vy = cyy - ay, vz = cz2 - az;
        float nx = uy * vz - uz * vy;
        float ny = uz * vx - ux * vz;
        float nz = ux * vy - uy * vx;
        float len = sqrtf(nx * nx + ny * ny + nz * nz);
        bool axial = (len > 1e-9f) && (fabsf(nx) > 0.85f * len);
        float mx = (ax + bx + cx) / 3.0f;
        /* el mesh vive en coordenadas de coche (no centrado): los planos
           del rin (pivote wheelCtr +- hw) coinciden con los EXTREMOS del
           bbox del mesh, no con 0 */
        bool coplanar = axial &&
            (fabsf(mx - xmax) < band || fabsf(mx - xmin) < band);
        if (!coplanar) {
            idx[kept * 3 + 0] = i0;
            idx[kept * 3 + 1] = i1;
            idx[kept * 3 + 2] = i2;
            kept++;
        }
    }
    if (kept < 4) {
        MemFree(idx);
        return false;
    }
    if (m->indices != NULL) {
        memcpy(m->indices, idx, kept * 3 * sizeof(unsigned short));
        MemFree(idx);
        m->triangleCount = kept;
        /* raylib usa triangleCount para el draw con indices */
    } else {
        /* no indexado: compactar vertices de los triangulos conservados */
        int vcNew = kept * 3;
        float *v = (float *)MemAlloc(vcNew * 3 * sizeof(float));
        float *n = m->normals ? (float *)MemAlloc(vcNew * 3 * sizeof(float)) : NULL;
        float *t2 = m->texcoords ? (float *)MemAlloc(vcNew * 2 * sizeof(float)) : NULL;
        unsigned char *c = m->colors ? (unsigned char *)MemAlloc(vcNew * 4 * sizeof(unsigned char)) : NULL;
        for (int t = 0; t < kept; t++) {
            for (int j = 0; j < 3; j++) {
                unsigned short si = idx[t * 3 + j];
                int di = t * 3 + j;
                v[di * 3 + 0] = m->vertices[si * 3 + 0];
                v[di * 3 + 1] = m->vertices[si * 3 + 1];
                v[di * 3 + 2] = m->vertices[si * 3 + 2];
                if (n) { n[di * 3 + 0] = m->normals[si * 3 + 0]; n[di * 3 + 1] = m->normals[si * 3 + 1]; n[di * 3 + 2] = m->normals[si * 3 + 2]; }
                if (t2) { t2[di * 2 + 0] = m->texcoords[si * 2 + 0]; t2[di * 2 + 1] = m->texcoords[si * 2 + 1]; }
                if (c) { c[di * 4 + 0] = m->colors[si * 4 + 0]; c[di * 4 + 1] = m->colors[si * 4 + 1]; c[di * 4 + 2] = m->colors[si * 4 + 2]; c[di * 4 + 3] = m->colors[si * 4 + 3]; }
            }
        }
        MemFree(m->vertices);
        m->vertices = v;
        if (n) { MemFree(m->normals); m->normals = n; }
        if (t2) { MemFree(m->texcoords); m->texcoords = t2; }
        if (c) { MemFree(m->colors); m->colors = c; }
        m->vertexCount = vcNew;
        m->triangleCount = kept;
    }
    return true;
}

static Texture2D s_whiteTex = { 0 };
static bool     s_whiteTexTried = false;

static Texture2D WhiteTex(void)
{
    if (!s_whiteTexTried) {
        s_whiteTexTried = true;
        Image img = GenImageColor(1, 1, WHITE);
        s_whiteTex = LoadTextureFromImage(img);
        UnloadImage(img);
    }
    return s_whiteTex;
}

static bool BakeWheel(const Model *base, float scale, float wclamp, Color tint,
                      bool stripRim, Vector3 shift, Model *out)
{
    if (base->meshCount <= 0 || base->meshes == NULL) return false;
    memset(out, 0, sizeof(Model));
    /* Hito 2: horneado de TODAS las sub-mallas del set (los GLB de rines
       traen una sub-malla por material; el anterior solo copiaba la [0] y
       perdia rin/pinza). Los materiales del cache son compartidos: clon
       profundo por sub-modelo para poder teñir cada coche sin tocar el
       cache (mismo criterio que ApplyTint: solo materiales con textura). */
    out->meshCount = base->meshCount;
    out->meshes = (Mesh *)MemAlloc(base->meshCount * sizeof(Mesh));
    out->meshMaterial = (int *)MemAlloc(base->meshCount * sizeof(int));
    memcpy(out->meshMaterial, base->meshMaterial,
           base->meshCount * sizeof(int));
    for (int mi = 0; mi < base->meshCount; mi++) {
        Mesh src = base->meshes[mi];
        Mesh dst;
        int vc = src.vertexCount;
        if (vc <= 0 || src.vertices == NULL) return false;
        memset(&dst, 0, sizeof(Mesh));
        dst.vertexCount = src.vertexCount;
        dst.triangleCount = src.triangleCount;
        dst.vertices = (float *)MemAlloc(vc * 3 * sizeof(float));
        for (int i = 0; i < vc; i++) {
            dst.vertices[i * 3 + 0] = src.vertices[i * 3 + 0] * scale * wclamp + shift.x;
            dst.vertices[i * 3 + 1] = src.vertices[i * 3 + 1] * scale + shift.y;
            dst.vertices[i * 3 + 2] = src.vertices[i * 3 + 2] * scale + shift.z;
        }
        if (src.texcoords != NULL) {
            dst.texcoords = (float *)MemAlloc(vc * 2 * sizeof(float));
            memcpy(dst.texcoords, src.texcoords, vc * 2 * sizeof(float));
        }
        if (src.normals != NULL) {
            dst.normals = (float *)MemAlloc(vc * 3 * sizeof(float));
            memcpy(dst.normals, src.normals, vc * 3 * sizeof(float));
        }
        if (src.indices != NULL) {
            dst.indices = (unsigned short *)MemAlloc(src.triangleCount * 3 * sizeof(unsigned short));
            memcpy(dst.indices, src.indices, src.triangleCount * 3 * sizeof(unsigned short));
        }
        if (stripRim) StripRimFaces(&dst);
        UploadMesh(&dst, false);
        out->meshes[mi] = dst;
    }
    out->materialCount = base->materialCount;
    out->materials = (Material *)MemAlloc(out->materialCount * sizeof(Material));
    memcpy(out->materials, base->materials, out->materialCount * sizeof(Material));
    for (int mi = 0; mi < out->materialCount; mi++) {
        Material *m = &out->materials[mi];
        const Material *sm = &base->materials[mi];
        m->maps = (MaterialMap *)MemAlloc(TUNING_MAX_MATERIAL_MAPS * sizeof(MaterialMap));
        memcpy(m->maps, sm->maps, TUNING_MAX_MATERIAL_MAPS * sizeof(MaterialMap));
        if ((tint.r != 255 || tint.g != 255 || tint.b != 255)
            && m->maps[MATERIAL_MAP_ALBEDO].texture.id != 0)
            m->maps[MATERIAL_MAP_ALBEDO].color = tint;
        /* Hito 2 fix: los materiales del cache GLB salen del loader con
           shader.id=0 (ModelApplyCarShader solo se aplica al coche) y el
           DrawModel no rasteriza nada: ruedas GLB enteras invisibles.
           Asignar el shader del coche y textura blanca 1x1 a los mapas
           sin albedo (el FS muestrea texture0 siempre; el color de la
           pieza vive en maps[ALBEDO].color -> colDiffuse). */
        if (m->maps[MATERIAL_MAP_ALBEDO].texture.id == 0)
            m->maps[MATERIAL_MAP_ALBEDO].texture = WhiteTex();
    }
    ModelApplyCarShader(out);
    out->transform = MatrixIdentity();
    return true;
}

/* Propiedad de buffers del sub-modelo de rueda: los horneados por
   BakeWheel son duenos (malla + materiales clonados); los ORIGINALES
   comparten malla y array de materiales con el modelo del padre
   (ModelSplitWheels). Liberar un original aqui duplica frees del padre
   (crash del selector: double free en UnloadMesh/UnloadMaterial). */
static bool WheelOwnsData(const ModelSlot *slot, int k)
{
    const Model *w = &slot->wheelM[k];
    if (w->meshes == NULL) return false;
    if (w->materials == slot->model.materials) return false;
    if (slot->wheelOrigSaved && slot->wheelOrig[k].meshes != NULL
        && w->meshCount > 0 && slot->wheelOrig[k].meshes[0].vertices != NULL
        && w->meshes[0].vertices == slot->wheelOrig[k].meshes[0].vertices)
        return false;
    return true;
}

static void FreeBakedWheels(ModelSlot *slot)
{
    for (int k = 0; k < slot->wheelCount; k++) {
        Model *w = &slot->wheelM[k];
        if (!WheelOwnsData(slot, k)) continue;
        if (w->meshes != NULL) {
            for (int mi = 0; mi < w->meshCount; mi++)
                UnloadMesh(w->meshes[mi]);
            MemFree(w->meshes);
            w->meshes = NULL;
        }
        if (w->materials != NULL) {
            for (int mi = 0; mi < w->materialCount; mi++)
                MemFree(w->materials[mi].maps);
            MemFree(w->materials);
            w->materials = NULL;
        }
        if (w->meshMaterial != NULL) {
            MemFree(w->meshMaterial);
            w->meshMaterial = NULL;
        }
        memset(w, 0, sizeof(Model));
    }
}

void TuningResetWheels(ModelSlot *slot)
{
    if (slot->tuning.wheelSet != 0) FreeBakedWheels(slot);
    if (slot->wheelOrigSaved) {
        memcpy(slot->wheelM, slot->wheelOrig, sizeof(Model) * slot->wheelCount);
        memset(slot->wheelOrig, 0, sizeof(Model) * slot->wheelCount);
        slot->wheelOrigSaved = false;
    }
    slot->tuning.wheelSet = 0;
    slot->tuning.wheelDiaValid = false;
}

/* A4: rin procedural por rueda: neumatico original horneado (escala 1: la
   rueda del coche ya esta a su medida) + malla del rin a su dia/wid. */
static bool ApplyRimSet(ModelSlot *slot, int style)
{
    if (style < 0 || style >= ModelRimStyleCount()) return false;
    if (!slot->wheelOrigSaved || slot->wheelCount <= 0) return false;
    TuningState *t = &slot->tuning;
    for (int k = 0; k < slot->wheelCount; k++) {
        Model baked = { 0 };
        if (!BakeWheel(&slot->wheelOrig[k], 1.0f, 1.0f, slot->tint, true,
                       (Vector3) { 0, 0, 0 }, &baked))
            return false;
        Mesh rim = { 0 };
        float dia = t->wheelDiaValid ? t->wheelDia[k] : 0.0f;
        float wid = t->wheelDiaValid ? t->wheelWid[k] : 0.0f;
        if (dia <= 0.05f || wid <= 0.02f) {
            BoundingBox wb = GetMeshBoundingBox(baked.meshes[0]);
            dia = fmaxf(wb.max.y - wb.min.y, wb.max.z - wb.min.z);
            wid = wb.max.x - wb.min.x;
        }
        if (!ModelRimBuildMesh(style, dia, wid, slot->tint, &rim)) {
            /* pieza demasiado fina para rin (sub-mallas tipo caliper del
               N1): se conserva el neumatico horneado sin rin en vez de
               fallar el set entero (antes caia a wheelSet=0 y el coche
               quedaba sin rines proceduralmente). */
            slot->wheelM[k] = baked;
            continue;
        }
        UploadMesh(&rim, false);
        Mesh *ms = (Mesh *)MemAlloc(2 * sizeof(Mesh));
        ms[0] = baked.meshes[0];
        ms[1] = rim;
        MemFree(baked.meshes);
        baked.meshes = ms;
        baked.meshCount = 2;
        int *mm = (int *)MemAlloc(2 * sizeof(int));
        mm[0] = baked.meshMaterial[0];
        mm[1] = baked.meshMaterial[0];
        MemFree(baked.meshMaterial);
        baked.meshMaterial = mm;
        slot->wheelM[k] = baked;
    }
    return true;
}

/* Hito 2: set de rin GLB (rueda completa DevPoly3D) escalado a las medidas
   de cada rueda del coche. Union del bbox de todas las sub-mallas para el
   dia/wid del estilo. */
static Model *RimGlbModel(int idx)
{
    if (idx < 0 || idx >= TUNING_RIMGLB_COUNT) return NULL;
    if (!g_rimGlbTried[idx]) {
        g_rimGlbTried[idx] = true;
        Model m;
        if (ModelTryLoadRel(kRimGlbPaths[idx], &m) && m.meshCount > 0)
            g_rimGlbCache[idx] = m;
        else
            memset(&g_rimGlbCache[idx], 0, sizeof(Model));
    }
    return (g_rimGlbCache[idx].meshCount > 0) ? &g_rimGlbCache[idx] : NULL;
}

static bool ApplyRimGlbSet(ModelSlot *slot, int idx)
{
    Model *g = RimGlbModel(idx);
    if (g == NULL) return false;
    if (!slot->wheelOrigSaved || slot->wheelCount <= 0) return false;
    TuningState *t = &slot->tuning;
    BoundingBox gb = GetModelBoundingBox(*g);
    float kdia = fmaxf(gb.max.y - gb.min.y, gb.max.z - gb.min.z);
    float kwid = gb.max.x - gb.min.x;
    /* Hito 2 fix: el GLB viene centrado en su origen, pero ModelDrawWheels
       pivotea y recoloca alrededor de wheelCtr[k] en espacio cuerpo (las
       ruedas nativas ya viven ahi). Sin este traslado el rin horneado se
       queda en el origen del coche: enterrado en la carroceria / fuera de
       camara (sets GLB invisibles en el A/B). */
    Vector3 gc = { 0.5f * (gb.min.x + gb.max.x),
                   0.5f * (gb.min.y + gb.max.y),
                   0.5f * (gb.min.z + gb.max.z) };
    for (int k = 0; k < slot->wheelCount; k++) {
        float s = (kdia > 1e-6f && t->wheelDia[k] > 1e-6f) ? t->wheelDia[k] / kdia : 1.0f;
        float wclamp = 1.0f;
        if (kwid > 1e-6f && t->wheelWid[k] > 1e-6f)
            wclamp = fminf(1.15f, t->wheelWid[k] / (kwid * s));
        Vector3 shift = {
            slot->wheelCtr[k].x - gc.x * s * wclamp,
            slot->wheelCtr[k].y - gc.y * s,
            slot->wheelCtr[k].z - gc.z * s,
        };
        if (!BakeWheel(g, s, wclamp, slot->tint, false, shift, &slot->wheelM[k]))
            return false;
    }
    return true;
}

static bool ApplyWheelSet(ModelSlot *slot, int set)
{
    int rb = RimGlbBase();
    if (set > rb)
        return ApplyRimGlbSet(slot, set - rb - 1);
    if (set > TUNING_WHEELSET_COUNT)
        return ApplyRimSet(slot, set - TUNING_WHEELSET_COUNT - 1);
    Model *base = WheelSetBase(set - 1);
    if (base == NULL) return false;
    TuningState *t = &slot->tuning;
    float kdia = WheelMeshDiameter(&base->meshes[0]);
    float kwid = MeshWidth(&base->meshes[0]);
    /* Hito 2 fix: mismo traslado que ApplyRimGlbSet — los GLB Kenney vienen
       centrados en su origen y sin esto no llegan a la rueda del coche. */
    BoundingBox kb = GetModelBoundingBox(*base);
    Vector3 kc = { 0.5f * (kb.min.x + kb.max.x),
                   0.5f * (kb.min.y + kb.max.y),
                   0.5f * (kb.min.z + kb.max.z) };
    for (int k = 0; k < slot->wheelCount; k++) {
        float s = (kdia > 1e-6f && t->wheelDia[k] > 1e-6f) ? t->wheelDia[k] / kdia : 1.0f;
        /* sets anchos (tractores): limitar el ancho horneado al original
           (tope +15%) para que el neumatico no atraviese la carroceria */
        float wclamp = 1.0f;
        if (kwid > 1e-6f && t->wheelWid[k] > 1e-6f)
            wclamp = fminf(1.15f, t->wheelWid[k] / (kwid * s));
        Vector3 shift = {
            slot->wheelCtr[k].x - kc.x * s * wclamp,
            slot->wheelCtr[k].y - kc.y * s,
            slot->wheelCtr[k].z - kc.z * s,
        };
        if (!BakeWheel(base, s, wclamp, slot->tint, false, shift, &slot->wheelM[k])) return false;
    }
    return true;
}

static void MeasureWheels(ModelSlot *slot)
{
    TuningState *t = &slot->tuning;
    if (!t->wheelDiaValid) {
        for (int k = 0; k < slot->wheelCount; k++) {
            BoundingBox wb = GetMeshBoundingBox(slot->wheelM[k].meshes[0]);
            t->wheelDia[k] = WheelMeshDiameter(&slot->wheelM[k].meshes[0]);
            t->wheelWid[k] = wb.max.x - wb.min.x;
        }
        t->wheelDiaValid = true;
    }
    if (!slot->wheelOrigSaved) {
        memcpy(slot->wheelOrig, slot->wheelM, sizeof(Model) * slot->wheelCount);
        slot->wheelOrigSaved = true;
    }
}

void TuningRestore(ModelSlot *slot, const char *carId)
{
    if (!slot->loaded || !carId) return;
    TuningState *t = &slot->tuning;
    int sp = 0, sc = 0, ws = 0;
    SaveGetCarTuning(carId, &sp, &sc, &ws);
    if (sp < 0 || sp > TUNING_SPOILER_COUNT) sp = 0;
    if (sc < 0 || sc >= SPOILER_COL_COUNT) sc = 0;
    if (ws < 0 || ws > TuningWheelSetCount()) ws = 0;
    t->spoiler = sp;
    t->colorIdx = sc;
    t->wheelSet = 0;
    if (t->spoiler > 0) TuningBuildMesh(slot);
    if (!slot->hasWheels || slot->wheelCount <= 0) return;
    if (ws <= 0) return;
    MeasureWheels(slot);
    if (ApplyWheelSet(slot, ws)) t->wheelSet = ws;
    else
        memcpy(slot->wheelM, slot->wheelOrig,
               sizeof(Model) * slot->wheelCount);
}

void TuningCycleWheels(ModelSlot *slot)
{
    if (!slot->loaded || !slot->hasWheels || slot->wheelCount <= 0) return;
    TuningState *t = &slot->tuning;

    MeasureWheels(slot);

    if (t->wheelSet != 0) FreeBakedWheels(slot);
    t->wheelSet = (t->wheelSet + 1) % (TuningWheelSetCount() + 1);

    if (t->wheelSet == 0) {
        memcpy(slot->wheelM, slot->wheelOrig, sizeof(Model) * slot->wheelCount);
        return;
    }

    if (!ApplyWheelSet(slot, t->wheelSet)) {
        t->wheelSet = 0;
        memcpy(slot->wheelM, slot->wheelOrig, sizeof(Model) * slot->wheelCount);
    }
}

void TuningRebakeWheels(ModelSlot *slot)
{
    if (!slot->loaded || !slot->hasWheels || slot->wheelCount <= 0) return;
    TuningState *t = &slot->tuning;
    if (t->wheelSet == 0 || !slot->wheelOrigSaved) return;
    int set = t->wheelSet;
    FreeBakedWheels(slot);
    memcpy(slot->wheelM, slot->wheelOrig, sizeof(Model) * slot->wheelCount);
    t->wheelSet = 0;
    if (ApplyWheelSet(slot, set)) t->wheelSet = set;
    else
        memcpy(slot->wheelM, slot->wheelOrig,
               sizeof(Model) * slot->wheelCount);
}

/* B3: montar un set de rines/ruedas concreto desde la UI del garage.
   A diferencia de asignar tuning.wheelSet + TuningRebakeWheels, esta API
   mide las ruedas originales si el save era fresco (wheelSet=0 en carga
   dejaba wheelOrigSaved=0 y el rebake era un no-op silencioso). */
int TuningApplyWheelSet(ModelSlot *slot, int set)
{
    if (!slot->loaded || !slot->hasWheels || slot->wheelCount <= 0) return 0;
    if (set < 0 || set > TuningWheelSetCount()) return 0;
    MeasureWheels(slot);
    if (slot->tuning.wheelSet != 0) FreeBakedWheels(slot);
    memcpy(slot->wheelM, slot->wheelOrig, sizeof(Model) * slot->wheelCount);
    slot->tuning.wheelSet = 0;
    if (set == 0) return 1;
    if (!ApplyWheelSet(slot, set)) {
        memcpy(slot->wheelM, slot->wheelOrig,
               sizeof(Model) * slot->wheelCount);
        return 0;
    }
    slot->tuning.wheelSet = set;
    return 1;
}
