/* Hito 3: sonda numerica de entorno — guardarraya W-beam a lo largo de la
 * trazada (densidad de postes en curvas) y rocas instanciadas con
 * composicion. Uso: ./japon_entorno_probe [min_rocas] ; exit 0 = PASS.
 * Criterios del admin (ORDEN-BRAVO hito 3):
 *   - postes cada <= 12 m en tramos de curva con guardarraya
 *   - rocas >= 30 instancias con composicion (talud + near-field)
 */
#include "raylib.h"
#include "japon.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    int minRocks = (argc > 1) ? atoi(argv[1]) : 30;
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 240, "japon_entorno_probe");
    if (!JaponLoadData()) {
        printf("FAIL: JaponLoadData\n");
        return 1;
    }
    if (!JaponBuild()) {
        printf("FAIL: JaponBuild\n");
        return 1;
    }
    JpnEntornoQA qa;
    JaponEntornoQA(&qa);
    printf("ROUTE segs=%d curvas(r<40m)=%d railSegs=%d curvasConRail=%d\n",
           qa.routeSegs, qa.curveSegs, qa.railSegs, qa.wallCurveSegs);
    printf("RAIL hueco_max_postes=%.2f m\n", qa.maxPostGap);
    printf("ROCAS bush3d=%d talud=%d total=%d\n",
           qa.rockBushInst, qa.rockSlopeInst,
           qa.rockBushInst + qa.rockSlopeInst);

    int fail = 0;
    float cover = (qa.curveSegs > 0)
                      ? (float)qa.wallCurveSegs / (float)qa.curveSegs
                      : 0.0f;
    printf("cobertura rail en curvas: %.1f%%\n", cover * 100.0f);
    if (qa.curveSegs > 0 && qa.wallCurveSegs == 0) {
        printf("FALLO: ninguna curva con guardarraya\n");
        fail = 1;
    }
    if (qa.maxPostGap > 12.0f) {
        printf("FALLO: hueco entre postes %.2f m > 12 m\n", qa.maxPostGap);
        fail = 1;
    }
    if (qa.rockBushInst + qa.rockSlopeInst < minRocks) {
        printf("FALLO: %d rocas < %d\n",
               qa.rockBushInst + qa.rockSlopeInst, minRocks);
        fail = 1;
    }
    if (qa.rockSlopeInst == 0 || qa.rockBushInst == 0) {
        printf("FALLO: sin composicion (falta talud o near-field)\n");
        fail = 1;
    }
    printf(fail ? "SONDA ENTORNO: FAIL\n" : "SONDA ENTORNO: PASS\n");
    JaponUnload();
    CloseWindow();
    return fail;
}
