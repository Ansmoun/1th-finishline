#define _POSIX_C_SOURCE 200809L
/* Hito 2: sonda numerica de los sets de rin GLB (DevPoly3D).
 * Para cada coche con ruedas: aplica cada set GLB (TUNING_WHEELSET_COUNT +
 * ModelRimStyleCount() + 1 .. +TUNING_RIMGLB_COUNT) y verifica por sonda:
 *   1. la aplicacion devuelve 1 (el GLB cargo y se horneo)
 *   2. las 4 esquinas quedan con sub-mallas > 0 tris (rin visible en las 4)
 *   3. el bbox horneado de cada rueda respeta el diametro medido del coche
 *      (Y-Z dentro del 6%) y el ancho no excede el original +15%
 * Devuelve 0 si todo pasa. */
#include "../include/model.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

int main(void)
{
    SetTraceLogLevel(LOG_WARNING);
    /* Contexto GL ANTES de cargar modelos: sin InitWindow el upload lazy de
       raylib revienta en software GL (segfault en CI con llvmpipe, exit 139;
       leccion de wheeltest, que siempre inicializa la ventana primero). */
    InitWindow(320, 240, "rin_glb_probe");
    static ModelSlot slots[MODEL_COUNT];
    ModelInitSlots(slots);
    int total = 0, fallos = 0;
    int base = TUNING_WHEELSET_COUNT + ModelRimStyleCount();
    for (int c = 0; c < MODEL_COUNT; c++) {
        if (!ModelLoadSlot(slots, c)) continue;
        ModelSlot *sl = &slots[c];
        if (!sl->hasWheels || sl->wheelCount <= 0) continue;
        float diaOrig[CAR_MAX_WHEEL_MESHES], widOrig[CAR_MAX_WHEEL_MESHES];
        for (int k = 0; k < sl->wheelCount; k++) {
            BoundingBox wb = GetModelBoundingBox(sl->wheelM[k]);
            diaOrig[k] = fmaxf(wb.max.y - wb.min.y, wb.max.z - wb.min.z);
            widOrig[k] = wb.max.x - wb.min.x;
        }
        for (int gi = 0; gi < TUNING_RIMGLB_COUNT; gi++) {
            int set = base + 1 + gi;
            total++;
            if (!TuningApplyWheelSet(sl, set)) {
                printf("FALLO %s: set %d (%s) no aplico\n",
                       ModelDisplayName(c), set, TuningWheelName(set));
                fallos++;
                continue;
            }
            if (sl->tuning.wheelSet != set) {
                printf("FALLO %s: set %d no quedo montado (%d)\n",
                       ModelDisplayName(c), set, sl->tuning.wheelSet);
                fallos++;
                continue;
            }
            for (int k = 0; k < sl->wheelCount; k++) {
                Model *w = &sl->wheelM[k];
                if (w->meshCount <= 0) {
                    printf("FALLO %s set %d: rueda %d sin mallas\n",
                           ModelDisplayName(c), set, k);
                    fallos++;
                    continue;
                }
                int tris = 0;
                for (int mi = 0; mi < w->meshCount; mi++)
                    tris += w->meshes[mi].triangleCount;
                if (tris <= 0) {
                    printf("FALLO %s set %d: rueda %d sin tris\n",
                           ModelDisplayName(c), set, k);
                    fallos++;
                }
                BoundingBox wb = GetModelBoundingBox(*w);
                float dia = fmaxf(wb.max.y - wb.min.y, wb.max.z - wb.min.z);
                float wid = wb.max.x - wb.min.x;
                if (fabsf(dia - diaOrig[k]) > 0.06f * diaOrig[k]) {
                    printf("FALLO %s set %d: rueda %d dia %.3f vs %.3f\n",
                           ModelDisplayName(c), set, k, dia, diaOrig[k]);
                    fallos++;
                }
                if (wid > widOrig[k] * 1.16f && widOrig[k] > 0.02f) {
                    /* placas planas (ancho 0, discos traseros de rin de
                     * modelos pre-separados tipo S14/MX5): comparar el
                     * ancho del rin montado contra 0 no informa nada;
                     * el check de diametro sigue aplicando. */
                    printf("FALLO %s set %d: rueda %d ancho %.3f vs %.3f\n",
                           ModelDisplayName(c), set, k, wid, widOrig[k]);
                    fallos++;
                }
            }
            TuningApplyWheelSet(sl, 0);
        }
        printf("%s: 4 esquinas ok con %d sets GLB (ruedas=%d)\n",
               ModelDisplayName(c), TUNING_RIMGLB_COUNT, sl->wheelCount);
    }
    printf("RESUMEN: sets=%d fallos=%d\n", total, fallos);
    CloseWindow();
    return (fallos == 0 && total > 0) ? 0 : 1;
}
