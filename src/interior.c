/* E1 (FEEDBACK): interior simple parametrico. Ver include/interior.h.
 * Patron de geometria copiado de ModelRimBuildMesh (src/model.c): buffer
 * de quads/tris con normales por cara y color por vertice, sin textura
 * (rlsw no necesita texcoords: los rines procedurales ya se dibujan asi). */
#include "interior.h"

#include <math.h>
#include <stdlib.h>

#ifndef PI
#define PI 3.14159265358979f
#endif

typedef struct {
    float *v, *n;
    unsigned char *c;
    unsigned short *idx;
    int nv, ni, cap;
} IntBuf;

static bool IntPush(IntBuf *b, int addV, int addI)
{
    if (b->nv + addV > b->cap) {
        int nc = b->cap ? b->cap * 2 : 512;
        while (nc < b->nv + addV) nc *= 2;
        float *nv = (float *)realloc(b->v, sizeof(float) * 3 * (size_t)nc);
        if (!nv) return false;
        b->v = nv;
        nv = (float *)realloc(b->n, sizeof(float) * 3 * (size_t)nc);
        if (!nv) return false;
        b->n = nv;
        unsigned char *ncol =
            (unsigned char *)realloc(b->c, 4u * (size_t)nc);
        if (!ncol) return false;
        b->c = ncol;
        b->cap = nc;
    }
    if (b->ni + addI > 6144) return false;
    unsigned short *nidx =
        (unsigned short *)realloc(b->idx,
                                  sizeof(unsigned short) * (size_t)(b->ni + addI));
    if (!nidx) return false;
    b->idx = nidx;
    return true;
}

static void IntVert(IntBuf *b, float x, float y, float z,
                    float nx, float ny, float nz, float r, float g, float bl)
{
    int i = b->nv;
    b->v[i * 3 + 0] = x;
    b->v[i * 3 + 1] = y;
    b->v[i * 3 + 2] = z;
    b->n[i * 3 + 0] = nx;
    b->n[i * 3 + 1] = ny;
    b->n[i * 3 + 2] = nz;
    b->c[i * 4 + 0] = (unsigned char)(r * 255.0f + 0.5f);
    b->c[i * 4 + 1] = (unsigned char)(g * 255.0f + 0.5f);
    b->c[i * 4 + 2] = (unsigned char)(bl * 255.0f + 0.5f);
    b->c[i * 4 + 3] = 255;
    b->nv++;
}

static void IntTri(IntBuf *b, float v[3][3], float r, float g, float bl)
{
    if (!IntPush(b, 3, 3)) return;
    float e1[3] = { v[1][0] - v[0][0], v[1][1] - v[0][1], v[1][2] - v[0][2] };
    float e2[3] = { v[2][0] - v[0][0], v[2][1] - v[0][1], v[2][2] - v[0][2] };
    float nx = e1[1] * e2[2] - e1[2] * e2[1];
    float ny = e1[2] * e2[0] - e1[0] * e2[2];
    float nz = e1[0] * e2[1] - e1[1] * e2[0];
    float len = sqrtf(nx * nx + ny * ny + nz * nz);
    if (len > 1e-8f) { nx /= len; ny /= len; nz /= len; }
    else { nx = 0.0f; ny = 1.0f; nz = 0.0f; }
    int base = b->nv;
    for (int i = 0; i < 3; i++) {
        IntVert(b, v[i][0], v[i][1], v[i][2], nx, ny, nz, r, g, bl);
        b->idx[b->ni++] = (unsigned short)(base + i);
    }
}

static void IntQuad(IntBuf *b, float v[4][3], float r, float g, float bl)
{
    float t1[3] = { v[0][0], v[0][1], v[0][2] };
    float t2[3] = { v[1][0], v[1][1], v[1][2] };
    float t3[3] = { v[2][0], v[2][1], v[2][2] };
    float t4[3] = { v[3][0], v[3][1], v[3][2] };
    float q1[3][3] = { { t1[0], t1[1], t1[2] }, { t2[0], t2[1], t2[2] },
                       { t3[0], t3[1], t3[2] } };
    float q2[3][3] = { { t1[0], t1[1], t1[2] }, { t3[0], t3[1], t3[2] },
                       { t4[0], t4[1], t4[2] } };
    IntTri(b, q1, r, g, bl);
    IntTri(b, q2, r, g, bl);
}

/* Caja con 6 caras de winding hacia fuera (normal = (v1-v0)x(v3-v0),
 * misma convencion que RimQuad). */
static void IntBox(IntBuf *b, float x0, float x1, float y0, float y1,
                   float z0, float z1, float r, float g, float bl)
{
    float px[4][3] = {
        { x1, y0, z0 }, { x1, y1, z0 }, { x1, y1, z1 }, { x1, y0, z1 } };
    float nx[4][3] = {
        { x0, y0, z1 }, { x0, y1, z1 }, { x0, y1, z0 }, { x0, y0, z0 } };
    float py[4][3] = {
        { x0, y1, z1 }, { x1, y1, z1 }, { x1, y1, z0 }, { x0, y1, z0 } };
    float ny[4][3] = {
        { x0, y0, z0 }, { x1, y0, z0 }, { x1, y0, z1 }, { x0, y0, z1 } };
    float pz[4][3] = {
        { x0, y0, z1 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z1 } };
    float nz[4][3] = {
        { x1, y0, z0 }, { x0, y0, z0 }, { x0, y1, z0 }, { x1, y1, z0 } };
    IntQuad(b, px, r, g, bl);
    IntQuad(b, nx, r, g, bl);
    IntQuad(b, py, r, g, bl);
    IntQuad(b, ny, r, g, bl);
    IntQuad(b, pz, r, g, bl);
    IntQuad(b, nz, r, g, bl);
}

bool InteriorFalta(const ModelSlot *slot)
{
    if (slot == NULL || !slot->loaded || slot->meshRegion == NULL) return false;
    for (int i = 0; i < slot->meshRegionCount; i++)
        if (slot->meshRegion[i] == MODEL_REGION_INTERIOR) return false;
    return true;
}

/* Cache de una sola malla: la clave son las dimensiones del bbox; los
 * coches tienen dims distintas, asi que al cambiar de coche se reconstruye
 * (una vez por cambio, ~100 tris). */
static Mesh s_mesh = { 0 };
static bool s_built = false;
static float s_key[6] = { 0 };
static Material s_mat;

static void BuildInterior(const BoundingBox *bb)
{
    float len = bb->max.z - bb->min.z;
    float wid = bb->max.x - bb->min.x;
    float hgt = bb->max.y - bb->min.y;
    if (len < 1.0f || wid < 0.8f || hgt < 0.8f) return;

    float z0 = bb->min.z + 0.24f * len;   /* base del parabrisas */
    float z1 = bb->min.z + 0.58f * len;   /* detras de los asientos */
    float floorY = bb->min.y + 0.42f * hgt;
    float halfW = 0.34f * wid;
    float dashH = 0.14f * hgt;

    IntBuf b = { 0 };
    /* piso de la cabina (se ve a traves del cristal) */
    float fl[4][3] = {
        { -halfW, floorY, z0 }, { halfW, floorY, z0 },
        { halfW, floorY, z1 }, { -halfW, floorY, z1 } };
    IntQuad(&b, fl, 0.16f, 0.16f, 0.17f);
    /* salpicadero: caja que cruza la cabina junto al parabrisas */
    IntBox(&b, -halfW, halfW, floorY, floorY + dashH, z0 - 0.05f * len, z0,
           0.15f, 0.15f, 0.16f);
    /* consola central */
    IntBox(&b, -0.06f * wid, 0.06f * wid, floorY, floorY + 0.5f * dashH,
           z0, z0 + 0.16f * len, 0.13f, 0.13f, 0.14f);

    /* volante: octogono con radio/hub/spokes, plano inclinado hacia el
       conductor (lado izquierdo: forward=-Z -> izquierda=-X) */
    {
        float r1 = 0.09f * wid;
        float r0 = 0.62f * r1;
        float tilt = 0.35f;
        float ct = cosf(tilt), st = sinf(tilt);
        float cx = -0.52f * halfW;
        float cy = floorY + 0.30f * hgt;
        float cz = z0 + 0.07f * len;
        float wp[9][3];
        for (int i = 0; i < 8; i++) {
            float a = (float)i / 8.0f * 2.0f * PI;
            float px = r1 * cosf(a), py = r1 * sinf(a);
            wp[i][0] = cx + px;
            wp[i][1] = cy + py * ct;
            wp[i][2] = cz + py * st;
        }
        float wc[3] = { cx, cy, cz };
        /* aro: quads exteriores del tubo */
        for (int i = 0; i < 8; i++) {
            int j = (i + 1) & 7;
            float q[4][3] = {
                { wp[i][0], wp[i][1], wp[i][2] },
                { wp[j][0], wp[j][1], wp[j][2] },
                { cx + r0 * cosf((float)j / 8.0f * 2.0f * PI),
                  cy + r0 * sinf((float)j / 8.0f * 2.0f * PI) * ct,
                  cz + r0 * sinf((float)j / 8.0f * 2.0f * PI) * st },
                { cx + r0 * cosf((float)i / 8.0f * 2.0f * PI),
                  cy + r0 * sinf((float)i / 8.0f * 2.0f * PI) * ct,
                  cz + r0 * sinf((float)i / 8.0f * 2.0f * PI) * st },
            };
            IntQuad(&b, q, 0.10f, 0.10f, 0.11f);
        }
        /* cara trasera (hacia el conductor): fan de 6 tris */
        for (int i = 0; i < 6; i++) {
            int k0 = (int)((float)i * 8.0f / 6.0f);
            int k1 = (int)((float)(i + 1) * 8.0f / 6.0f);
            if (k1 > 7) k1 = 7;
            float f[3][3] = {
                { wc[0], wc[1], wc[2] },
                { wp[k0][0], wp[k0][1], wp[k0][2] },
                { wp[k1][0], wp[k1][1], wp[k1][2] } };
            IntTri(&b, f, 0.09f, 0.09f, 0.10f);
        }
        /* 3 radios planos */
        for (int s = 0; s < 3; s++) {
            float a = (float)s / 3.0f * 2.0f * PI + 0.5f;
            float px = r0 * cosf(a), py = r0 * sinf(a);
            float wx = cx + px, wy = cy + py * ct, wz = cz + py * st;
            float halfT = 0.035f * r1;
            float dx = -sinf(a) * halfT, dy = cosf(a) * halfT * ct;
            float dz = cosf(a) * halfT * st;
            float q[4][3] = {
                { cx - dx, cy - dy, cz - dz },
                { cx + dx, cy + dy, cz + dz },
                { wx + dx, wy + dy, wz + dz },
                { wx - dx, wy - dy, wz - dz } };
            IntQuad(&b, q, 0.12f, 0.12f, 0.13f);
        }
    }

    /* asientos: banqueta + respaldo, 2 unidades */
    for (int s = 0; s < 2; s++) {
        float sx = (s == 0) ? -0.48f * halfW : 0.48f * halfW;
        float sw = 0.40f * halfW;
        float zS = z0 + 0.26f * len;
        IntBox(&b, sx - sw, sx + sw, floorY, floorY + 0.06f * hgt,
               zS, zS + 0.14f * len, 0.24f, 0.22f, 0.20f);
        IntBox(&b, sx - sw, sx + sw, floorY + 0.06f * hgt,
               floorY + 0.30f * hgt, zS + 0.12f * len, zS + 0.16f * len,
               0.22f, 0.20f, 0.18f);
    }

    if (b.nv < 8 || b.ni < 12) {
        free(b.v); free(b.n); free(b.c); free(b.idx);
        return;
    }
    Mesh m = { 0 };
    m.vertexCount = b.nv;
    m.triangleCount = b.ni / 3;
    m.vertices = b.v;
    m.normals = b.n;
    m.indices = b.idx;
    m.colors = b.c;
    UploadMesh(&m, false);
    if (s_built) UnloadMesh(s_mesh);
    s_mesh = m;
    s_built = true;
}

static void EnsureBuilt(const ModelSlot *slot)
{
    BoundingBox bb = { 0 };
    bool ok = false;
    float xmin = 1e9f, xmax = -1e9f, ymin = 1e9f, ymax = -1e9f;
    float zmin = 1e9f, zmax = -1e9f;
    const Model *m = &slot->model;
    for (int i = 0; i < m->meshCount; i++) {
        if (slot->wheelMask != NULL && i < slot->wheelMaskCount
            && slot->wheelMask[i]) continue;
        const Mesh *ms = &m->meshes[i];
        if (ms->vertices == NULL || ms->vertexCount <= 0) continue;
        ok = true;
        for (int v = 0; v < ms->vertexCount; v++) {
            float x = ms->vertices[v * 3 + 0];
            float y = ms->vertices[v * 3 + 1];
            float z = ms->vertices[v * 3 + 2];
            if (x < xmin) xmin = x;
            if (x > xmax) xmax = x;
            if (y < ymin) ymin = y;
            if (y > ymax) ymax = y;
            if (z < zmin) zmin = z;
            if (z > zmax) zmax = z;
        }
    }
    if (!ok) return;
    bb.min = (Vector3){ xmin, ymin, zmin };
    bb.max = (Vector3){ xmax, ymax, zmax };
    float key[6] = { bb.min.x, bb.min.y, bb.min.z,
                     bb.max.x - bb.min.x, bb.max.y - bb.min.y,
                     bb.max.z - bb.min.z };
    if (s_built) {
        bool same = true;
        for (int k = 0; k < 6; k++)
            if (fabsf(key[k] - s_key[k]) > 0.0005f) { same = false; break; }
        if (same) return;
    }
    for (int k = 0; k < 6; k++) s_key[k] = key[k];
    BuildInterior(&bb);
}

void InteriorDrawMissing(const ModelSlot *slot)
{
    if (!InteriorFalta(slot)) return;
    EnsureBuilt(slot);
    if (!s_built) return;
    if (s_mat.maps == NULL) s_mat = LoadMaterialDefault();
    DrawMesh(s_mesh, s_mat, slot->model.transform);
}
