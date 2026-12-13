/* QA de mallas de las pistas modelo (Torcs) — queja admin 2026-12-12:
 * "todos los mapas de Torcs estan mal exportados, con muchas fallas
 * graficas". Diagnostico numerico de los GLB (sin render, sin analisis
 * de imagen): por malla y por pista cuenta
 *   - vertices NaN / infinitos,
 *   - triangulos degenerados (area ~ 0),
 *   - normales ausentes (todo 0) o no unitarias (iluminacion rota),
 *   - UV fuera de [0,64] (mazos UDIM legtimos aparte: rango razonable),
 *   - triangulos DUPLICADOS en otra malla con las 3 posiciones identicas
 *     (z-fighting: dos superficies coplanares peleando por el pixel).
 * usage: track_mesh_qa  ->  exit 1 si aparece alguna anomalia. */
#include "raylib.h"
#include "track_model.h"
#include "track.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *name, int ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static int Same3(const Vector3 *a, const Vector3 *b)
{
    const float eps = 1e-4f;
    return fabsf(a->x - b->x) < eps && fabsf(a->y - b->y) < eps
        && fabsf(a->z - b->z) < eps;
}

/* Devuelve 1 si el triangulo (v0,v1,v2) existe tambien en otra malla j. */
static int DuplicatedInOther(const Model *m, int mi, int i0, int i1, int i2,
                             const Vector3 *v0, const Vector3 *v1,
                             const Vector3 *v2)
{
    for (int j = 0; j < m->meshCount; j++) {
        if (j == mi) continue;
        const Mesh *mj = &m->meshes[j];
        int nj = mj->vertexCount / 3;
        for (int t = 0; t < nj; t++) {
            const Vector3 *a = (const Vector3 *)&mj->vertices[(t * 3 + 0) * 3];
            const Vector3 *b = (const Vector3 *)&mj->vertices[(t * 3 + 1) * 3];
            const Vector3 *c = (const Vector3 *)&mj->vertices[(t * 3 + 2) * 3];
            if ((Same3(v0, a) && Same3(v1, b) && Same3(v2, c))
                || (Same3(v0, b) && Same3(v1, c) && Same3(v2, a))
                || (Same3(v0, c) && Same3(v1, a) && Same3(v2, b)))
                return 1;
        }
    }
    (void)i0; (void)i1; (void)i2;
    return 0;
}

static void AuditTrack(const char *name)
{
    Model *m = TrackModelGet();
    if (m == NULL || m->meshCount == 0) {
        char d[64];
        snprintf(d, sizeof(d), "%s: modelo no cargado", name);
        Check("modelo cargado", 0, d);
        return;
    }
    int nanV = 0, degen = 0, badNorm = 0, badUv = 0, dup = 0;
    long tris = 0;
    for (int mi = 0; mi < m->meshCount; mi++) {
        const Mesh *mesh = &m->meshes[mi];
        int nv = mesh->vertexCount;
        int ntri = nv / 3;
        tris += ntri;
        bool hasNormals = mesh->normals != NULL;
        bool hasUv = mesh->texcoords != NULL;
        for (int t = 0; t < ntri; t++) {
            const Vector3 *v0 = (const Vector3 *)&mesh->vertices[(t * 3 + 0) * 3];
            const Vector3 *v1 = (const Vector3 *)&mesh->vertices[(t * 3 + 1) * 3];
            const Vector3 *v2 = (const Vector3 *)&mesh->vertices[(t * 3 + 2) * 3];
            if (isnan(v0->x) || isnan(v0->y) || isnan(v0->z)
                || isnan(v1->x) || isnan(v1->y) || isnan(v1->z)
                || isnan(v2->x) || isnan(v2->y) || isnan(v2->z)) {
                nanV++;
                continue;
            }
            Vector3 e1 = { v1->x - v0->x, v1->y - v0->y, v1->z - v0->z };
            Vector3 e2 = { v2->x - v0->x, v2->y - v0->y, v2->z - v0->z };
            Vector3 cr = { e1.y * e2.z - e1.z * e2.y,
                           e1.z * e2.x - e1.x * e2.z,
                           e1.x * e2.y - e1.y * e2.x };
            float area2 = sqrtf(cr.x * cr.x + cr.y * cr.y + cr.z * cr.z);
            if (area2 < 1e-6f) { degen++; continue; }
            if (hasNormals) {
                const Vector3 *n0 = (const Vector3 *)&mesh->normals[(t * 3) * 3];
                float len = sqrtf(n0->x * n0->x + n0->y * n0->y + n0->z * n0->z);
                if (len < 0.5f || len > 1.5f || (n0->x == 0 && n0->y == 0 && n0->z == 0))
                    badNorm++;
            }
            if (hasUv) {
                for (int k = 0; k < 3; k++) {
                    float u = mesh->texcoords[(t * 3 + k) * 2 + 0];
                    float v = mesh->texcoords[(t * 3 + k) * 2 + 1];
                    if (!(u >= -64.0f && u <= 64.0f) || !(v >= -64.0f && v <= 64.0f)
                        || isnan(u) || isnan(v)) { badUv++; break; }
                }
            }
            if (DuplicatedInOther(m, mi, t * 3, t * 3 + 1, t * 3 + 2, v0, v1, v2))
                dup++;
        }
    }
    char d[160];
    snprintf(d, sizeof(d), "%s: %d mallas, %ld tris, NaN=%d degen=%d norm=%d uv=%d dup=%d",
             name, m->meshCount, tris, nanV, degen, badNorm, badUv, dup);
    Check("malla sana (sin NaN ni degenerados)", nanV == 0 && degen == 0, d);
    Check("normales validas", badNorm == 0, d);
    Check("UVs en rango", badUv == 0, d);
    Check("sin triangulos duplicados entre mallas (z-fighting)", dup == 0, d);
}

int main(void)
{
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(64, 64, "track_mesh_qa");
    /* kTracks: alpine-1(0), alpine-2(1), aalborg(10), ole-road-1(11),
     * ruudskogen(12), etrack4(13) */
    const int kIdx[6] = { 0, 1, 10, 11, 12, 13 };
    const char *names[6] = { "alpine-1", "alpine-2", "aalborg", "ole-road-1",
                             "ruudskogen", "etrack4" };
    for (int t = 0; t < 6; t++) {
        TrackSelect(kIdx[t]);
        AuditTrack(names[t]);
        TrackModelUnload();
    }
    CloseWindow();
    if (g_fails == 0) printf("TRACK_MESH TODO OK\n");
    else printf("TRACK_MESH FALLOS: %d\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
