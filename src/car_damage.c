#include "car_damage.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* Copia CPU de los vertices originales del cuerpo, por mesh (solo los
 * que no son rueda). La deformacion muta mesh.vertices EN SITIO: el
 * renderer software (DrawMesh) lee mesh.vertices cada frame y el GL de
 * escritorio refresca con UpdateMeshBuffer (no-op seguro en RLSW). */
typedef struct {
    Mesh   *mesh;
    float  *orig;      /* 3*vertexCount floats */
    int     vertCount;
} DamageMesh;

static DamageMesh *s_dm = NULL;
static int         s_dmCount = 0;
static int         s_vertsMoved = 0;
static float       s_maxDisp = 0.0f;
static int         s_dents = 0;

#define DAMAGE_MAX_DISP 0.18f

bool CarDamageBind(ModelSlot *slot)
{
    if (slot == NULL || !slot->loaded) return false;
    CarDamageRelease();
    s_dm = (DamageMesh *)calloc((size_t)slot->model.meshCount, sizeof(DamageMesh));
    if (s_dm == NULL) return false;
    s_dmCount = 0;
    for (int i = 0; i < slot->model.meshCount; i++) {
        if (slot->wheelMask != NULL && i < slot->wheelMaskCount
            && slot->wheelMask[i]) continue;
        Mesh *m = &slot->model.meshes[i];
        if (m->vertices == NULL || m->vertexCount <= 0) continue;
        size_t bytes = sizeof(float) * 3 * (size_t)m->vertexCount;
        s_dm[s_dmCount].mesh = m;
        s_dm[s_dmCount].orig = (float *)malloc(bytes);
        if (s_dm[s_dmCount].orig == NULL) continue;
        memcpy(s_dm[s_dmCount].orig, m->vertices, bytes);
        s_dm[s_dmCount].vertCount = m->vertexCount;
        s_dmCount++;
    }
    s_vertsMoved = 0;
    s_maxDisp = 0.0f;
    s_dents = 0;
    return s_dmCount > 0;
}

void CarDamageApply(ModelSlot *slot, Vector3 hit, Vector3 dir, float strength)
{
    (void)slot;
    if (s_dm == NULL || s_dmCount <= 0) return;
    float k = strength / 18.0f;
    if (k > 1.0f) k = 1.0f;
    float radius = 0.55f + 0.35f * k;
    float depth = 0.025f + 0.09f * k;
    float dl = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
    if (dl < 1e-5f) return;
    dir.x /= dl; dir.y /= dl; dir.z /= dl;

    int moved = 0;
    for (int mi = 0; mi < s_dmCount; mi++) {
        DamageMesh *dm = &s_dm[mi];
        Mesh *m = dm->mesh;
        for (int v = 0; v < dm->vertCount; v++) {
            float *p = &m->vertices[3 * (size_t)v];
            float dx = p[0] - hit.x, dy = p[1] - hit.y, dz = p[2] - hit.z;
            float d = sqrtf(dx * dx + dy * dy + dz * dz);
            if (d > radius) continue;
            float fall = 1.0f - d / radius;
            fall = fall * fall;
            float want = depth * fall;
            /* ya desplazado respecto del original (impactos acumulan) */
            const float *o = &dm->orig[3 * (size_t)v];
            float ux = p[0] - o[0], uy = p[1] - o[1], uz = p[2] - o[2];
            float used = sqrtf(ux * ux + uy * uy + uz * uz);
            float room = DAMAGE_MAX_DISP - used;
            if (room <= 0.0f) continue;
            float disp = (want < room) ? want : room;
            p[0] += dir.x * disp;
            p[1] += dir.y * disp;
            p[2] += dir.z * disp;
            float total = used + disp;
            if (total > s_maxDisp) s_maxDisp = total;
            moved++;
        }
        UpdateMeshBuffer(*m, 0, m->vertices,
                         (int)(sizeof(float) * 3 * (size_t)m->vertexCount), 0);
    }
    if (moved > 0) {
        s_vertsMoved += moved;
        s_dents++;
    }
}

/* Reparacion total (taller): restaura vertices originales SIN soltar
 * la copia CPU (sigue ligado para futuros impactos). */
void CarDamageRestore(ModelSlot *slot)
{
    (void)slot;
    for (int mi = 0; mi < s_dmCount; mi++) {
        DamageMesh *dm = &s_dm[mi];
        memcpy(dm->mesh->vertices, dm->orig,
               sizeof(float) * 3 * (size_t)dm->vertCount);
        UpdateMeshBuffer(*dm->mesh, 0, dm->mesh->vertices,
                         (int)(sizeof(float) * 3 * (size_t)dm->vertCount), 0);
    }
    s_vertsMoved = 0;
    s_maxDisp = 0.0f;
    s_dents = 0;
}

/* Suelta la copia CPU (al descargar el coche). */
void CarDamageRelease(void)
{
    for (int mi = 0; mi < s_dmCount; mi++) {
        free(s_dm[mi].orig);
        s_dm[mi].orig = NULL;
    }
    free(s_dm);
    s_dm = NULL;
    s_dmCount = 0;
    s_vertsMoved = 0;
    s_maxDisp = 0.0f;
    s_dents = 0;
}

int CarDamageVertsMoved(void) { return s_vertsMoved; }
float CarDamageMaxDisp(void) { return s_maxDisp; }
int CarDamageDents(void) { return s_dents; }
