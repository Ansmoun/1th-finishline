/* Hito 13 (opciones por secciones): matriz opcion->seccion completa.
 * usage: options_sec_test
 */
#include "raylib.h"
#include "options.h"
#include <stdio.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

int main(void)
{
    InitWindow(320, 200, "options_sec_test");

    int nsec = OptionsSectionCount();
    int nlines = OptionsLineCount();
    char buf[96];
    snprintf(buf, sizeof(buf), "%d secciones, %d lineas", nsec, nlines);
    Check(">= 4 secciones", nsec >= 4, buf);

    /* primeras lineas estrictamente crecientes y dentro de rango */
    bool mono = true;
    for (int i = 0; i < nsec; i++) {
        int f = OptionsSectionFirst(i);
        if (f < 0 || f >= nlines) mono = false;
        if (i > 0 && f <= OptionsSectionFirst(i - 1)) mono = false;
    }
    Check("inicios de seccion crecientes", mono, "first[]");

    /* cobertura completa: cada linea pertenece a EXACTAMENTE una seccion
       (la matriz opcion->seccion cubre todas las opciones existentes) */
    bool covered = true;
    for (int line = 0; line < nlines; line++) {
        int sec = OptionsSectionOf(line);
        if (sec < 0 || sec >= nsec) covered = false;
        else {
            int next = (sec + 1 < nsec) ? OptionsSectionFirst(sec + 1) : nlines;
            if (line < OptionsSectionFirst(sec) || line >= next) covered = false;
        }
    }
    Check("cobertura completa opcion->seccion", covered, "24/24 lineas");

    /* nombres no vacios */
    bool names = true;
    for (int i = 0; i < nsec; i++)
        if (OptionsSectionName(i) == NULL || OptionsSectionName(i)[0] == '\0')
            names = false;
    Check("nombres de seccion", names, "no vacios");

    printf("%s\n", g_fails == 0 ? "OPTIONS_SEC TODO OK" : "OPTIONS_SEC FALLOS");
    CloseWindow();
    return g_fails == 0 ? 0 : 1;
}
