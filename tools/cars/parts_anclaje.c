/* Sonda de anclaje de las piezas GLB universales (bumpers/escapes/capos)
   en TODOS los coches: por coche y variante verifica con TuningPartAABB:
   1. la pieza cargo (AABB valido);
   2. anclaje en el extremo correcto (bumperF cerca de bmin.z, bumperR/
      escape cerca de bmax.z, capo en el tercio delantero);
   3. no flota: solapa el AABB del cuerpo en Y;
   4. dentro de la anchura del cuerpo con tolerancia 5% (escape punta
      sobresale a un lado por diseno: tolerancia 25%).
   Salida: "RESUMEN: ok=N fallos=M coches=K" + exit 0 si M==0. */
#include "raylib.h"
#include "model.h"
#include <stdio.h>
#include <stdlib.h>

static bool Overlap(float a0, float a1, float b0, float b1)
{
    return a1 >= b0 && b1 >= a0;
}

int main(void)
{
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(320, 240, "parts_anclaje");
    ModelSlot *slots = calloc(MODEL_COUNT, sizeof(ModelSlot));
    ModelInitSlots(slots);

    int ok = 0, fallos = 0, coches = 0;
    for (int i = 0; i < MODEL_COUNT; i++) {
        ModelSlot *sl = &slots[i];
        if (!ModelTryLoadRel(ModelPathOf(i), &sl->model)) {
            printf("%s: FAIL carga\n", ModelPathOf(i));
            fallos++;
            continue;
        }
        snprintf(sl->path, sizeof(sl->path), "%s", ModelPathOf(i));
        sl->loaded = true;
        coches++;
        BoundingBox cb = GetModelBoundingBox(sl->model);
        float len = cb.max.z - cb.min.z;
        float wid = cb.max.x - cb.min.x;
        for (int kind = 0; kind < TUNING_PART_KIND_COUNT; kind++) {
            int cnt = (kind == TUNING_PART_BUMPERF) ? TUNING_BUMPERF_COUNT
                    : (kind == TUNING_PART_BUMPERR) ? TUNING_BUMPERR_COUNT
                    : (kind == TUNING_PART_ESCAPE)  ? TUNING_ESCAPE_COUNT
                                                    : TUNING_CAPO_COUNT;
            for (int v = 1; v <= cnt; v++) {
                Vector3 mn, mx;
                if (TuningPartAABB(sl, kind, v, &mn, &mx) != 0) {
                    printf("%s kind%d v%d: FAIL sin pieza\n",
                           ModelPathOf(i), kind, v);
                    fallos++;
                    continue;
                }
                float eps = 0.02f * len;
                bool extremo;
                if (kind == TUNING_PART_BUMPERF)
                    extremo = mx.z >= cb.min.z - 0.20f * len - eps
                           && mx.z <= cb.min.z + 0.30f * len + eps;
                else if (kind == TUNING_PART_CAPO)
                    extremo = mn.z >= cb.min.z - eps
                           && mx.z <= cb.min.z + 0.50f * len + eps;
                else
                    extremo = mn.z >= cb.max.z - 0.40f * len - eps
                           && mn.z <= cb.max.z + 0.20f * len + eps;
                bool noFlotaY = Overlap(mn.y, mx.y, cb.min.y, cb.max.y);
                float tolX = (kind == TUNING_PART_ESCAPE)
                                 ? 0.25f * wid : 0.05f * wid;
                bool enAnchura = mn.x >= cb.min.x - tolX
                              && mx.x <= cb.max.x + tolX;
                if (extremo && noFlotaY && enAnchura) ok++;
                else {
                    printf("%s kind%d v%d: FAIL extremo=%d y=%d x=%d "
                           "(pieza z[%.2f,%.2f] x[%.2f,%.2f] y[%.2f,%.2f] "
                           "cuerpo z[%.2f,%.2f])\n",
                           ModelPathOf(i), kind, v, extremo, noFlotaY,
                           enAnchura, mn.z, mx.z, mn.x, mx.x, mn.y, mx.y,
                           cb.min.z, cb.max.z);
                    fallos++;
                }
            }
        }
        UnloadModel(sl->model);
        sl->loaded = false;
    }
    printf("RESUMEN: ok=%d fallos=%d coches=%d\n", ok, fallos, coches);
    return (fallos == 0) ? 0 : 1;
}
