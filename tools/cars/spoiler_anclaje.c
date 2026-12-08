/* B4: chequeo numerico de anclaje del aleron en TODOS los coches.
   Criterio de la orden: "sin flotar ni atravesar la carroceria en los
   14 coches (chequeo numerico de anclaje)".
   Por la ruta real (save -> TuningRestore -> bake) para cada coche y
   cada variante (1=ducktail, 2=GT, 3=biplano, 4=lip) verifica:
   1. mesh construido;
   2. cerca de la cola: min.z del aleron >= bmax.z - 0.15*len;
   3. no flota: el AABB del aleron solapa el AABB del cuerpo en x, y y z
      (ducktail/lip pegan a la cubierta; GT/biplano tienen soportes que
      bajan hasta deckY, asi que el solape vertical es por diseno);
   4. dentro de la anchura del cuerpo (con tolerancia 1% de len).
   Uso: spoiler_anclaje  (igual que wheeltest: ventana + software OK).
   Salida: "RESUMEN: ok=N fallos=M coches=K" + exit 0 si M==0. */
#include "raylib.h"
#include "model.h"
#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { float minx, miny, minz, maxx, maxy, maxz; } AABB;

static AABB MeshBBox(const Mesh *m)
{
    AABB b = { 1e9f, 1e9f, 1e9f, -1e9f, -1e9f, -1e9f };
    for (int i = 0; i < m->vertexCount; i++) {
        float x = m->vertices[3 * i + 0];
        float y = m->vertices[3 * i + 1];
        float z = m->vertices[3 * i + 2];
        if (x < b.minx) b.minx = x;
        if (y < b.miny) b.miny = y;
        if (z < b.minz) b.minz = z;
        if (x > b.maxx) b.maxx = x;
        if (y > b.maxy) b.maxy = y;
        if (z > b.maxz) b.maxz = z;
    }
    return b;
}

static bool Overlap(float a0, float a1, float b0, float b1)
{
    return a1 >= b0 && b1 >= a0;
}

int main(void)
{
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(320, 240, "spoiler_anclaje");
    ModelSlot *slots = calloc(MODEL_COUNT, sizeof(ModelSlot));
    ModelInitSlots(slots);

    int ok = 0, fallos = 0, coches = 0;
    for (int i = 0; i < MODEL_COUNT; i++) {
        ModelSlot *sl = &slots[i];
        const char *carId = ModelPathOf(i);
        if (!ModelTryLoadRel(carId, &sl->model)) {
            printf("%s: FAIL carga\n", carId);
            fallos++;
            continue;
        }
        sl->loaded = true;
        coches++;
        const TuningState *t = &sl->tuning;
        for (int v = 1; v <= TUNING_SPOILER_COUNT; v++) {
            SaveSetCarTuning(carId, v, 0, 0);
            TuningRestore(sl, carId);
            if (!t->meshBuilt || t->mesh.vertexCount <= 0) {
                printf("%s v%d: FAIL sin mesh\n", carId, v);
                fallos++;
                continue;
            }
            AABB m = MeshBBox(&t->mesh);
            float eps = 0.01f * t->len;
            bool cercaCola = m.minz >= t->bmax.z - 0.15f * t->len - eps;
            bool noFlotaX = Overlap(m.minx, m.maxx, t->bmin.x, t->bmax.x);
            bool noFlotaY = Overlap(m.miny, m.maxy, t->bmin.y, t->bmax.y);
            bool noFlotaZ = Overlap(m.minz, m.maxz, t->bmin.z, t->bmax.z);
            bool enAnchura = m.minx >= t->bmin.x - eps && m.maxx <= t->bmax.x + eps;
            if (cercaCola && noFlotaX && noFlotaY && noFlotaZ && enAnchura) {
                ok++;
            } else {
                printf("%s v%d: FAIL cola=%d flotax=%d flotay=%d flotaz=%d anch=%d "
                       "(aleron y %.3f..%.3f z %.3f..%.3f | cuerpo y %.3f..%.3f z %.3f..%.3f)\n",
                       carId, v, cercaCola, noFlotaX, noFlotaY, noFlotaZ, enAnchura,
                       m.miny, m.maxy, m.minz, m.maxz, t->bmin.y, t->bmax.y, t->bmin.z, t->bmax.z);
                fallos++;
            }
        }
        SaveSetCarTuning(carId, 0, 0, 0);
        TuningRestore(sl, carId);
        TuningUnload(&sl->tuning);
        UnloadModel(sl->model);
        sl->loaded = false;
        MemFree(sl->wheelMask);
        sl->wheelMask = NULL;
    }
    printf("RESUMEN: ok=%d fallos=%d coches=%d\n", ok, fallos, coches);
    ModelUnloadAll(slots);
    free(slots);
    CloseWindow();
    return fallos == 0 ? 0 : 1;
}
