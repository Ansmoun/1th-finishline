/* E1 (FEEDBACK): placa de chasis parametrica. Ver include/bajo.h.
 * Patron de geometria copiado de interior.c (quads con normal por cara,
 * color por vertice, sin texcoords); cache por dimensiones del bbox. */
#include "bajo.h"
#include "raymath.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    float *v, *n;
    unsigned char *c;
    unsigned short *idx;
    int nv, ni, cap;
} BajoBuf;

static bool BajoPush(BajoBuf *b, int addV, int addI)
{
    if (b->nv + addV > b->cap) {
        int nc = b->cap ? b->cap * 2 : 64;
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
    if (b->ni + addI > 512) return false;
    unsigned short *nidx =
        (unsigned short *)realloc(b->idx,
                                  sizeof(unsigned short) * (size_t)(b->ni + addI));
    if (!nidx) return false;
    b->idx = nidx;
    return true;
}

static void BajoVert(BajoBuf *b, float x, float y, float z,
                     float nx, float ny, float nz, unsigned char r,
                     unsigned char g, unsigned char bl)
{
    int i = b->nv;
    b->v[i * 3 + 0] = x;
    b->v[i * 3 + 1] = y;
    b->v[i * 3 + 2] = z;
    b->n[i * 3 + 0] = nx;
    b->n[i * 3 + 1] = ny;
    b->n[i * 3 + 2] = nz;
    b->c[i * 4 + 0] = r;
    b->c[i * 4 + 1] = g;
    b->c[i * 4 + 2] = bl;
    b->c[i * 4 + 3] = 255;
    b->nv++;
}

static void BajoTri(BajoBuf *b, float v[3][3], unsigned char r,
                    unsigned char g, unsigned char bl)
{
    if (!BajoPush(b, 3, 3)) return;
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
        BajoVert(b, v[i][0], v[i][1], v[i][2], nx, ny, nz, r, g, bl);
        b->idx[b->ni++] = (unsigned short)(base + i);
    }
}

/* Quad doble cara (ambos windings): la placa debe verse solo desde
 * abajo, pero RLSW puede cullear; 4 tris en total. */
static void BajoQuad2(BajoBuf *b, float v[4][3], unsigned char r,
                      unsigned char g, unsigned char bl)
{
    float a1[3][3] = { { v[0][0], v[0][1], v[0][2] },
                       { v[1][0], v[1][1], v[1][2] },
                       { v[2][0], v[2][1], v[2][2] } };
    float a2[3][3] = { { v[0][0], v[0][1], v[0][2] },
                       { v[2][0], v[2][1], v[2][2] },
                       { v[3][0], v[3][1], v[3][2] } };
    /* Solo los tris con normal hacia abajo (la placa se ve desde abajo);
       las copias invertidas z-fightean al mismo plano y renderizan
       brillantes desde abajo (medido: 231 en sr_hi). */
    BajoTri(b, a1, r, g, bl);
    BajoTri(b, a2, r, g, bl);
}

void BajoDrawPlate(const ModelSlot *slot)
{
    if (slot == NULL || !slot->loaded) return;
    Vector3 bmin, bmax;
    if (slot->dimsBodyValid) {
        bmin = slot->bminBody;
        bmax = slot->bmaxBody;
    }
    else if (slot->tuning.dimsValid) {
        bmin = slot->tuning.bmin;
        bmax = slot->tuning.bmax;
    }
    else return;
    float wid = bmax.x - bmin.x;
    float len = bmax.z - bmin.z;
    if (wid < 0.8f || len < 1.0f) return;

    float key[6] = { bmin.x, bmin.y, bmin.z, bmax.x, bmax.y, bmax.z };

    static Mesh s_mesh = { 0 };
    static Material s_mat;
    static bool s_built = false;
    static float s_key[6] = { 0 };

    if (!s_built || memcmp(key, s_key, sizeof(key)) != 0) {
        float y = bmin.y + 0.02f;
        float x0 = bmin.x + 0.03f * wid, x1 = bmax.x - 0.03f * wid;
        float z0 = bmin.z + 0.02f * len, z1 = bmax.z - 0.02f * len;
        float q[4][3] = {
            { x0, y, z0 }, { x1, y, z0 }, { x1, y, z1 }, { x0, y, z1 } };

        BajoBuf b = { 0 };
        BajoQuad2(&b, q, 24, 24, 26);
        if (b.ni == 0) {
            free(b.v); free(b.n); free(b.c); free(b.idx);
            return;
        }
        if (s_built) UnloadMesh(s_mesh);
        /* UnloadMesh deja vaoId/vboId STALE en el struct (libera la GPU y
           el heap pero no los pone a cero): sin este memset, UploadMesh
           aborta con "Trying to re-load an already loaded mesh", la placa
           nueva nunca se sube, DrawMesh pinta un VAO borrado (reciclado:
           corrompe meshes de otros coches) y el siguiente rebuild hace
           RL_FREE del vboId ya liberado (double free del selector). */
        memset(&s_mesh, 0, sizeof(Mesh));
        s_mesh.vertices = b.v;
        s_mesh.normals = b.n;
        s_mesh.colors = b.c;
        s_mesh.indices = b.idx;
        s_mesh.vertexCount = b.nv;
        s_mesh.triangleCount = b.ni / 3;
        UploadMesh(&s_mesh, false);
        if (!s_built) s_mat = LoadMaterialDefault();
        memcpy(s_key, key, sizeof(key));
        s_built = true;
    }
    DrawMesh(s_mesh, s_mat, MatrixIdentity());
}
