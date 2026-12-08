/* trafico_test: E2E del trafico NPC (F2) sobre pista cargada. Verifica el
   setup completo (trafico_sel -> SelectApplyRaceAmbience -> getters) y el
   spawn vivo en el touge (ActiveCount con datos cargados + movimiento por
   JaponTrafficTick). usage: trafico_test */
#include "raylib.h"
#include "track.h"
#include "japon.h"
#include "car.h"
#include "select.h"
#include "save.h"
#include <math.h>
#include <stdio.h>

static int fails = 0;

static void Check(const char *nombre, bool ok)
{
    printf("%s: %s\n", ok ? "OK  " : "FAIL", nombre);
    if (!ok) fails++;
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(320, 240, "trafico_test");
    SaveInit();
    SaveSetOptionInt("trafico_sel", 0);
    SavePersist();

    TrackSelect(3);
    Car car;
    CarInit(&car);
    car.position = TrackStartPos();
    car.yaw = TrackStartYaw();

    int n = JaponTrafficCount();
    printf("diag: pista=%s flota=%d\n", TrackName(TrackCurrent()), n);
    Check("flota NPC cargada en pista touge (14)", n == 14);

    /* OFF: flota activa 0 */
    SaveSetOptionInt("trafico_sel", 1);
    SelectApplyRaceAmbience();
    Check("OFF -> ActiveCount 0", JaponTrafficActiveCount() == 0);

    /* AUTO: activo por hora del dia (piso 4, tope 14) */
    SaveSetOptionInt("trafico_sel", 0);
    SelectApplyRaceAmbience();
    int a = JaponTrafficActiveCount();
    printf("diag: AUTO activos=%d densidad=%.2f\n", a,
           JaponTrafficDensity());
    Check("AUTO -> activos en [4,14] con densidad auto (d<0)",
          a >= 4 && a <= 14 && JaponTrafficDensity() < 0.0f);

    /* LIGERO: 14 * 0.3 + 0.5 -> 4 activos */
    SaveSetOptionInt("trafico_sel", 2);
    SelectApplyRaceAmbience();
    int l = JaponTrafficActiveCount();
    printf("diag: LIGERO activos=%d\n", l);
    Check("LIGERO -> 4 activos (14*0.3)", l == 4);

    /* DENSO: toda la flota */
    SaveSetOptionInt("trafico_sel", 3);
    SelectApplyRaceAmbience();
    int d = JaponTrafficActiveCount();
    printf("diag: DENSO activos=%d\n", d);
    Check("DENSO -> 14 activos (flota completa)", d == 14);

    /* movimiento vivo: con tick, un coche activo avanza por la ruta */
    Vector3 p0 = JaponTrafficPos(0);
    JaponSetListener(car.position);
    for (int i = 0; i < 120; i++)
        JaponTrafficTick(1.0f / 60.0f);
    Vector3 p1 = JaponTrafficPos(0);
    float ds = sqrtf((p1.x - p0.x) * (p1.x - p0.x) +
                     (p1.z - p0.z) * (p1.z - p0.z));
    printf("diag: pos0 desplaz %.2f m tras 120 ticks\n", ds);
    Check("trafico se mueve con JaponTrafficTick (ds>0.5 m)", ds > 0.5f);

    CloseWindow();
    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);
    return fails == 0 ? 0 : 1;
}
