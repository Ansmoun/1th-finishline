/* F2: API de trafico para carrera rapida (patch pedido por ALFA,
 * ENTREGA-ALFA-2026-12-09 §17). Valida los modos AUTO / OFF / densidad
 * manual y que OFF no dibuje ni colisione (TrafficRunning centralizado). */
#include "japon.h"
#include "raylib.h"
#include <stdio.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

int main(void)
{
    InitWindow(320, 240, "traffic_api_test");
    SetTargetFPS(60);

    if (!JaponLoadData() || !JaponBuild()) {
        printf("FAIL: datos japon\n");
        CloseWindow();
        return 1;
    }
    JaponSetTimeOfDay(12.0f);
    char buf[160];

    /* AUTO por defecto: hora 12 -> densidad 1.0 -> flota completa */
    int nAuto = JaponTrafficActiveCount();
    snprintf(buf, sizeof(buf), "hora 12 auto = %d (esperado 14)", nAuto);
    Check("AUTO por hora (F2)", nAuto == 14, buf);

    /* OFF: sin trafico ni aparcados */
    JaponTrafficSetEnabled(false);
    int nOff = JaponTrafficActiveCount();
    snprintf(buf, sizeof(buf), "off = %d", nOff);
    Check("OFF desactiva la flota (F2)", nOff == 0 && !JaponTrafficEnabled(),
          buf);

    /* densidad manual 0.5 -> 7 coches; 0.0 -> 0; fuera de rango se satura */
    JaponTrafficSetEnabled(true);
    JaponTrafficSetDensity(0.5f);
    int nHalf = JaponTrafficActiveCount();
    JaponTrafficSetDensity(0.0f);
    int nZero = JaponTrafficActiveCount();
    JaponTrafficSetDensity(1.5f);
    int nFull = JaponTrafficActiveCount();
    snprintf(buf, sizeof(buf), "0.5=%d 0.0=%d 1.5=%d", nHalf, nZero, nFull);
    Check("densidad manual 0.5/0/1.5 (F2)",
          nHalf == 7 && nZero == 0 && nFull == 14, buf);

    /* volver a AUTO: densidad negativa restaura el modo por hora */
    JaponTrafficSetDensity(-1.0f);
    int nAuto2 = JaponTrafficActiveCount();
    snprintf(buf, sizeof(buf), "auto restaurado = %d", nAuto2);
    Check("densidad < 0 vuelve a AUTO (F2)",
          nAuto2 == 14 && JaponTrafficDensity() < 0.0f, buf);

    /* getter coherente con el set */
    JaponTrafficSetDensity(0.3f);
    Check("getter densidad (F2)", JaponTrafficDensity() > 0.29f &&
                                       JaponTrafficDensity() < 0.31f, "0.3");
    JaponTrafficSetDensity(-1.0f);

    JaponDataUnload();
    CloseWindow();
    if (g_fails) {
        printf("HAY FALLOS (%d fallos)\n", g_fails);
        return 1;
    }
    printf("TODO OK (0 fallos)\n");
    return 0;
}
