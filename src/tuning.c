/* tuning.c - piezas visuales parametricas del bodykit (M3).
   Alerones generados en C a partir del bbox del modelo: sockets genericos
   para coches stock (frente = -Z, cola = +Z). El espacio de dibujo es el
   mismo que el del GLB: el juego ya aplica la traslacion de centrado
   (ox,oy,oz) y la escala al dibujar el cuerpo, y TuningDraw se inserta
   dentro de ese mismo transform. */
#include "model.h"
#include "rlgl.h"
#include "raymath.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

static const Color kSpoilerCols[] = {
    { 38, 38, 42, 255 },   /* carbono */
    { 235, 235, 240, 255 },/* blanco */
    { 200, 30, 30, 255 },  /* rojo */
    { 20, 20, 24, 255 },   /* negro */
};
static const char *kSpoilerColNames[] = { "carbono", "blanco", "rojo", "negro" };
#define SPOILER_COL_COUNT ((int)(sizeof(kSpoilerCols) / sizeof(kSpoilerCols[0])))

static const char *kSpoilerNames[] = { "oem", "ducktail", "GT", "biplano" };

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

    if (t->spoiler == 1) {
        /* ducktail: plano bajo pegado a la cola, con attack angle */
        BuilderBox(&b,
                   (Vector3){ cx, deckY + 1.6f * wingThick, tailZ - 0.075f * t->len },
                   (Vector3){ 0.5f * wingW, wingThick, 0.065f * t->len }, -14.0f);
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
    if (t->spoiler <= 0 || !t->meshBuilt) return;
    static Material mat = { 0 };
    static int lastColor = -1;
    if (mat.shader.id == 0) {
        mat = LoadMaterialDefault();
    }
    if (lastColor != t->colorIdx) {
        mat.maps[MATERIAL_MAP_ALBEDO].color = kSpoilerCols[t->colorIdx];
        lastColor = t->colorIdx;
    }
    rlTranslatef(slot->ox, slot->oy, slot->oz);
    DrawMesh(t->mesh, mat, MatrixIdentity());
    rlTranslatef(-slot->ox, -slot->oy, -slot->oz);
}

void TuningUnload(TuningState *t)
{
    if (t->meshBuilt) {
        UnloadMesh(t->mesh);
        t->meshBuilt = false;
    }
    t->dimsValid = false;
}
