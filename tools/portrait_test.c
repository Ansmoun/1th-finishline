/* portrait_test - A6 (#14): presupuesto de personajes VRM en carrera.
   Verifica headless (PLATFORM_MEMORY, GL software) que:
   - PortraitsSetBudget fija el tope y lo devuelve PortraitsBudgetMax.
   - Con presupuesto 2, cargar 3 VRM deja la cache en 2 (LRU desaloja
     el menos usado) y las metricas cuadran.
   - Con presupuesto 0 la cache queda vacia y no se admiten cargas nuevas.
   - Con presupuesto -1 (sin limite) se vuelve a admitir carga.
   Salida esperada: "TODO OK" y exit 0. */
#include "raylib.h"
#include "portrait.h"
#include <stdio.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *what, bool ok)
{
    printf("%s : %s\n", ok ? "OK  " : "FALLO", what);
    if (!ok) g_fails++;
}

int main(void)
{
    SetTraceLogLevel(LOG_ERROR);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 240, "portrait_test");

    PortraitsSetBudget(2);
    Check("budget devuelto = 2", PortraitsBudgetMax() == 2);

    RenderTexture t;
    int count = -1, max = -1, tris = -1, draws = -1;

    bool a = LoadPortraitVrm("1747537329115334711.vrm", &t);
    Check("carga VRM 1 ok", a);
    PortraitsMetrics(&count, &max, &tris, &draws);
    Check("cache = 1 tras primera carga", count == 1);
    Check("metricas coherentes (tris>0, draws>0)", tris > 0 && draws > 0);
    Check("metricas: max = budget", max == 2);

    bool b = LoadPortraitVrm("1483167862239011394.vrm", &t);
    Check("carga VRM 2 ok", b);
    PortraitsMetrics(&count, &max, &tris, &draws);
    Check("cache = 2 (en el presupuesto)", count == 2);

    bool c = LoadPortraitVrm("1671762933147905481.vrm", &t);
    Check("carga VRM 3 ok (desaloja LRU)", c);
    PortraitsMetrics(&count, &max, &tris, &draws);
    Check("cache sigue en 2 tras la 3a carga", count == 2);

    /* segunda carga del 1: el 2 era el LRU, desaloja al 2 y cuenta 2 */
    bool a2 = LoadPortraitVrm("1747537329115334711.vrm", &t);
    Check("recarga VRM 1 ok", a2);
    PortraitsMetrics(&count, &max, &tris, &draws);
    Check("cache = 2 tras recarga", count == 2);

    PortraitsSetBudget(0);
    PortraitsMetrics(&count, &max, &tris, &draws);
    Check("budget 0 vacia la cache", count == 0);
    bool d = LoadPortraitVrm("1747537329115334711.vrm", &t);
    Check("con budget 0 no se admite carga nueva", !d);
    PortraitsMetrics(&count, &max, &tris, &draws);
    Check("cache = 0 tras intento con budget 0", count == 0);

    PortraitsSetBudget(-1);
    Check("budget -1 = sin limite", PortraitsBudgetMax() == -1);
    bool e = LoadPortraitVrm("1747537329115334711.vrm", &t);
    Check("sin limite se vuelve a cargar", e);

    PortraitsUnloadAll();
    PortraitsMetrics(&count, &max, &tris, &draws);
    Check("UnloadAll deja la cache a 0", count == 0);

    CloseWindow();
    printf("portrait_test: %d fallos\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
