/* C8: test headless de rines procedurales.
 *
 * Verifica que los 3 estilos generan mallas CPU validas:
 *   - dimensiones: diametro en Y/Z, ancho en X, centrado
 *   - indices en rango, contadores coherentes
 *   - estilos distintos entre si y deterministicos
 *
 * Uso: ./rim_test
 */
#include "../include/model.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *name, int ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static int MeshValid(const Mesh *m, float dia, float wid, char *buf)
{
    if (m->vertexCount < 8 || m->triangleCount < 4) return 0;
    if (!m->vertices || !m->normals || !m->indices || !m->colors) return 0;
    if (m->vertexCount > 60000) return 0;
    for (int i = 0; i < m->vertexCount; i++) {
        float x = m->vertices[i * 3 + 0];
        float y = m->vertices[i * 3 + 1];
        float z = m->vertices[i * 3 + 2];
        if (fabsf(x) > 0.51f * wid + 0.02f) return 0;
        if (sqrtf(y * y + z * z) > 0.51f * dia + 0.02f) return 0;
    }
    for (int i = 0; i < m->triangleCount * 3; i++) {
        if (m->indices[i] >= (unsigned short)m->vertexCount) return 0;
    }
    snprintf(buf, 256, "v=%d tri=%d", m->vertexCount, m->triangleCount);
    return 1;
}

int main(void)
{
    char buf[256];
    Color tint = { 210, 190, 160, 255 };
    float dia = 0.62f, wid = 0.24f;
    Mesh ms[3];
    int tri[3];

    Check("3 estilos declarados", ModelRimStyleCount() == 3,
          "MODEL_RIM_STYLE_COUNT");
    Check("nombres no vacios", ModelRimName(0)[0] != 0 && ModelRimName(1)[0] != 0 &&
          ModelRimName(2)[0] != 0, "ModelRimName");
    Check("estilo invalido rechazado", !ModelRimBuildMesh(7, dia, wid, tint, &ms[0]),
          "style 7");
    Check("parametros invalidos rechazados",
          !ModelRimBuildMesh(0, 0.0f, wid, tint, &ms[0]), "dia 0");

    int allOk = 1;
    for (int s = 0; s < 3; s++) {
        if (!ModelRimBuildMesh(s, dia, wid, tint, &ms[s])) {
            allOk = 0;
            break;
        }
        if (!MeshValid(&ms[s], dia, wid, buf)) {
            allOk = 0;
            snprintf(buf, sizeof(buf), "estilo %d invalido", s);
            break;
        }
        tri[s] = ms[s].triangleCount;
    }
    Check("los 3 estilos generan mallas validas", allOk, buf);
    for (int s = 0; s < 3 && allOk; s++) {
        snprintf(buf, sizeof(buf), "estilo %d: %s v=%d tri=%d", s,
                 ModelRimName(s), ms[s].vertexCount, tri[s]);
        Check("malla valida (C8)", 1, buf);
    }
    Check("estilos distintos entre si",
          tri[0] != tri[1] && tri[1] != tri[2] && tri[0] != tri[2],
          "triangle counts");

    /* determinismo: misma entrada, mismos bytes de vertices */
    Mesh md;
    if (ModelRimBuildMesh(0, dia, wid, tint, &md) && allOk) {
        int same = md.vertexCount == ms[0].vertexCount &&
                   md.triangleCount == ms[0].triangleCount;
        if (same) {
            same = memcmp(md.vertices, ms[0].vertices,
                          sizeof(float) * 3 * (size_t)md.vertexCount) == 0;
        }
        Check("generacion determinista", same, "mismo input -> mismo output");
        free(md.vertices);
        free(md.normals);
        free(md.colors);
        free(md.indices);
    } else {
        Check("generacion determinista", 0, "regeneracion fallo");
    }

    /* escalas: una llanta grande y una pequenia mantienen proporciones */
    Mesh big, small;
    if (ModelRimBuildMesh(0, 0.80f, 0.30f, tint, &big) &&
        ModelRimBuildMesh(0, 0.40f, 0.15f, tint, &small) && allOk) {
        float ratioBig = big.vertexCount > 0 && small.vertexCount > 0
                             ? (float)big.triangleCount /
                                   (float)small.triangleCount
                             : 0.0f;
        snprintf(buf, sizeof(buf), "tris big=%d small=%d (ratio %.2f)",
                 big.triangleCount, small.triangleCount, ratioBig);
        Check("escala mantiene topologia", big.triangleCount == small.triangleCount,
              buf);
        free(big.vertices); free(big.normals); free(big.colors); free(big.indices);
        free(small.vertices); free(small.normals); free(small.colors); free(small.indices);
    } else {
        Check("escala mantiene topologia", 0, "generacion fallo");
    }

    for (int s = 0; s < 3; s++) {
        free(ms[s].vertices); free(ms[s].normals); free(ms[s].colors);
        free(ms[s].indices);
    }

    printf("\n%s (%d fallos)\n", g_fails == 0 ? "TODO OK" : "HAY FALLOS",
           g_fails);
    return g_fails == 0 ? 0 : 1;
}
