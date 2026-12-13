/* rimswap_test - regresion del montaje de llantas entre coches (queja del
   admin: "el sistema de llantas personalizadas esta roto").
   Para cada coche destino monta las llantas de un coche fuente distinto
   via ModelSetWheelFrom (mismo camino que la pestana RINES del garaje) y
   verifica: rc==0, mallas compartidas no nulas en las n esquinas, y que
   el offset calculado recompone el centro original de la rueda destino
   (ctr_dst = ctr_src + off). Despues restaura originales y comprueba que
   las ruedas propias vuelven (mismos centros).
   Compilar como wheeltest.c; salida: "RESUMEN: ok=N fail=M de N*F pares".
   Un fallo de carga del destino cuenta como SKIP (no falla). */
#include "raylib.h"
#include "model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define FUENTES 3

int main(void)
{
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(640, 480, "rimswap_test");
    ModelSlot *slots = calloc(MODEL_COUNT, sizeof(ModelSlot));
    ModelInitSlots(slots);

    int fuentes[FUENTES] = { 0, MODEL_COUNT / 2, MODEL_COUNT - 1 };
    int ok = 0, fail = 0, skip = 0;

    for (int d = 0; d < MODEL_COUNT; d++) {
        ModelSlot *dst = &slots[d];
        if (!ModelTryLoadRel(ModelPathOf(d), &dst->model)) {
            printf("%s: SKIP carga\n", ModelPathOf(d));
            skip++;
            continue;
        }
        dst->loaded = true;
        ModelSplitWheels(dst);
        if (!dst->hasWheels || dst->wheelCount <= 0) {
            printf("%s: SKIP sin ruedas\n", ModelPathOf(d));
            skip++;
            continue;
        }
        Vector3 ctrPropia[CAR_MAX_WHEEL_MESHES];
        int wc = dst->wheelCount < CAR_MAX_WHEEL_MESHES ? dst->wheelCount
                                                        : CAR_MAX_WHEEL_MESHES;
        for (int k = 0; k < wc; k++) ctrPropia[k] = dst->wheelCtr[k];

        for (int f = 0; f < FUENTES; f++) {
            int s = fuentes[f];
            if (s == d) continue;
            ModelSlot *src = &slots[s];
            if (!src->loaded) {
                if (!ModelTryLoadRel(ModelPathOf(s), &src->model)) {
                    printf("%s<-%s: SKIP fuente no carga\n", ModelPathOf(d),
                           ModelPathOf(s));
                    skip++;
                    continue;
                }
                src->loaded = true;
                ModelSplitWheels(src);
            }
            if (!src->hasWheels || src->wheelCount <= 0) {
                printf("%s<-%s: FAIL fuente sin ruedas\n", ModelPathOf(d),
                       ModelPathOf(s));
                fail++;
                continue;
            }
            int rc = ModelSetWheelFrom(d, s, 1);
            if (rc != 0) {
                printf("%s<-%s: FAIL rc=%d\n", ModelPathOf(d), ModelPathOf(s),
                       rc);
                fail++;
                continue;
            }
            int n = dst->wheelCount < src->wheelCount ? dst->wheelCount
                                                      : src->wheelCount;
            int bad = 0;
            for (int k = 0; k < n && k < CAR_MAX_WHEEL_MESHES; k++) {
                if (dst->wheelM[k].meshes == NULL
                    || !dst->wheelShared[k]) {
                    printf("%s<-%s: FAIL malla %d nula/no compartida\n",
                           ModelPathOf(d), ModelPathOf(s), k);
                    bad = 1;
                    break;
                }
                /* invariante real del motor (ModelDrawWheels): el pivote
                   queda en el ctr del src y wheelOff recoloca al destino,
                   asi que ctr_prestado + off == ctr_propio_original */
                float dx = dst->wheelCtr[k].x + dst->wheelOff[k].x
                           - ctrPropia[k].x;
                float dy = dst->wheelCtr[k].y + dst->wheelOff[k].y
                           - ctrPropia[k].y;
                float dz = dst->wheelCtr[k].z + dst->wheelOff[k].z
                           - ctrPropia[k].z;
                if (fabsf(dx) > 1e-3f || fabsf(dy) > 1e-3f
                    || fabsf(dz) > 1e-3f) {
                    printf("%s<-%s: FAIL offset rueda %d ctr=(%.3f,%.3f,%.3f) off=(%.3f,%.3f,%.3f) propia=(%.3f,%.3f,%.3f)\n",
                           ModelPathOf(d), ModelPathOf(s), k,
                           dst->wheelCtr[k].x, dst->wheelCtr[k].y,
                           dst->wheelCtr[k].z, dst->wheelOff[k].x,
                           dst->wheelOff[k].y, dst->wheelOff[k].z,
                           ctrPropia[k].x, ctrPropia[k].y, ctrPropia[k].z);
                    bad = 1;
                    break;
                }
            }
            if (bad) { fail++; continue; }
            /* restaurar originales (camino del garaje: fuente 0, set 0) */
            rc = ModelSetWheelFrom(d, 0, 0);
            if (rc != 0) {
                printf("%s: FAIL restauracion rc=%d\n", ModelPathOf(d), rc);
                fail++;
                continue;
            }
            int mal = 0;
            for (int k = 0; k < wc; k++) {
                if (dst->wheelShared[k]
                    || dst->wheelM[k].meshes == NULL
                    || fabsf(dst->wheelCtr[k].x - ctrPropia[k].x) > 1e-3f
                    || fabsf(dst->wheelCtr[k].y - ctrPropia[k].y) > 1e-3f
                    || fabsf(dst->wheelCtr[k].z - ctrPropia[k].z) > 1e-3f) {
                    mal = 1;
                    break;
                }
            }
            if (mal) {
                printf("%s: FAIL ruedas propias no restauradas\n",
                       ModelPathOf(d));
                fail++;
            } else {
                ok++;
            }
        }
    }
    printf("RESUMEN: ok=%d fail=%d skip=%d de %d pares\n", ok, fail, skip,
           ok + fail + skip);
    if (fail == 0) printf("OK\n");
    return fail == 0 ? 0 : 1;
}
