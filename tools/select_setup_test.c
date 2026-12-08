/* F2: test del setup de ambiente de carrera rapida. Verifica que
 * SelectApplyRaceAmbience (src/select.c) consume la API de BRAVO
 * (include/japon.h) sin tocar japon.c:
 *   - hora_sel 0 (AUTO)  -> reloj automatico y salida 17.5h (default C5)
 *   - hora_sel 3 (NOCHE) -> reloj congelado en 21.0h
 *   - clima_sel 0 (AUTO) -> ciclo de clima automatico, seco al inicio
 *   - clima_sel 2 (LLUVIA) -> lluvia fija a nivel 0.7
 * La persistencia de hora_sel/clima_sel usa SaveSetOptionInt (cubierto
 * por save_test); aqui se fija la opcion y se comprueba el efecto. */
#include "raylib.h"
#include "common.h"
#include "select.h"
#include "japon.h"
#include "save.h"
#include <stdio.h>
#include <math.h>

extern void SaveResetForTest(void);

static int fails = 0;

static void Check(const char *name, int ok)
{
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) fails++;
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    SaveInit();

    SaveSetOptionInt("hora_sel", 3);
    SaveSetOptionInt("clima_sel", 2);
    SelectApplyRaceAmbience();
    Check("NOCHE fija reloj en 21.0h", fabsf(JaponGetTimeOfDay() - 21.0f) < 0.01f);
    Check("NOCHE congela el reloj (auto off)", !JaponClockAuto());
    Check("LLUVIA fija nivel 0.7", fabsf(JaponRainLevel() - 0.7f) < 0.01f);

    SaveSetOptionInt("hora_sel", 1);
    SaveSetOptionInt("clima_sel", 1);
    SelectApplyRaceAmbience();
    Check("MANANA fija reloj en 8.0h", fabsf(JaponGetTimeOfDay() - 8.0f) < 0.01f);
    Check("DESPEJADO deja nivel 0.0", JaponRainLevel() < 0.01f);

    SaveSetOptionInt("hora_sel", 0);
    SaveSetOptionInt("clima_sel", 0);
    SelectApplyRaceAmbience();
    Check("AUTO vuelve a salida 17.5h (C5)", fabsf(JaponGetTimeOfDay() - 17.5f) < 0.01f);
    Check("AUTO reactiva reloj automatico", JaponClockAuto());
    Check("AUTO reinicia en seco (nivel 0.0)", JaponRainLevel() < 0.01f);

    /* F2: trafico NPC del setup (JaponTrafficSetEnabled/SetDensity) */
    SaveSetOptionInt("trafico_sel", 1);
    SelectApplyRaceAmbience();
    Check("OFF desactiva el trafico NPC", !JaponTrafficEnabled());

    SaveSetOptionInt("trafico_sel", 2);
    SelectApplyRaceAmbience();
    Check("LIGERO activa trafico con densidad 0.3",
          JaponTrafficEnabled() && fabsf(JaponTrafficDensity() - 0.3f) < 0.01f);

    SaveSetOptionInt("trafico_sel", 3);
    SelectApplyRaceAmbience();
    Check("DENSO activa trafico con densidad 1.0",
          JaponTrafficEnabled() && fabsf(JaponTrafficDensity() - 1.0f) < 0.01f);

    SaveSetOptionInt("trafico_sel", 0);
    SelectApplyRaceAmbience();
    Check("AUTO vuelve a densidad por hora (d<0, trafico on)",
          JaponTrafficEnabled() && JaponTrafficDensity() < 0.0f);

    if (fails == 0) printf("TODO OK (0 fallos)\n");
    else printf("FALLOS: %d\n", fails);
    return fails == 0 ? 0 : 1;
}
