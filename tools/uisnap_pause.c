/* uisnap_pause: verificacion del bloque de clasificacion del campeonato
   en el menu de PAUSA (Hito 9, pulido). A/B numerico: con 2 fechas
   puntuadas el bloque dibuja GOLD; con el reset el bloque desaparece.
   Metrica: DELTA de pixeles dorados (A-B), porque UI_ACCENT es ambar
   cercano. usage:
   uisnap_pause <w> <h> <out_prefix> */
#define _POSIX_C_SOURCE 200809L
#include "raylib.h"
#include "menu.h"
#include "ui_core.h"
#include "save.h"
#include "campeonato.h"
#include "liga.h"
#include "track.h"
#include <stdio.h>
#include <stdlib.h>

static int CountGold(const char *path)
{
    Image img = LoadImage(path);
    if (img.data == NULL) return -1;
    Color *px = LoadImageColors(img);
    int n = img.width * img.height, hits = 0;
    for (int i = 0; i < n; i++)
        if (px[i].r > 200 && px[i].g > 160 && px[i].b < 70) hits++;
    UnloadImageColors(px);
    UnloadImage(img);
    return hits;
}

static void Shot(const char *out)
{
    BeginDrawing();
    ClearBackground(BLACK);
    DrawPauseState();
    EndDrawing();
    TakeScreenshot(out);
    Image shot = LoadImage(out);
    ImageFlipVertical(&shot);
    ExportImage(shot, out);
    UnloadImage(shot);
}

int main(int argc, char **argv)
{
    int w = (argc > 1) ? atoi(argv[1]) : 960;
    int h = (argc > 2) ? atoi(argv[2]) : 540;
    const char *prefix = (argc > 3) ? argv[3] : "/tmp/pausa";
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "uisnap_pause");
    SaveInit();
    float uiS = (float)w / 960.0f;
    float uiSy = (float)h / 540.0f;
    if (uiSy < uiS) uiS = uiSy;
    if (uiS > 1.0f) uiS = 1.0f;
    if (uiS < 0.55f) uiS = 0.55f;
    UI_SetScale(uiS);
    TrackBuild();

    /* A: campeonato con 2 fechas puntuadas -> bloque dorado visible */
    ChampResetForTest();
    ChampNotifyDuel(LigaGet(0)->pista, 1);
    ChampNotifyDuel(LigaGet(1)->pista, 2);
    char outA[512];
    snprintf(outA, sizeof(outA), "%s_con_%dx%d.png", prefix, w, h);
    Shot(outA);
    int goldA = CountGold(outA);

    /* B: campeonato sin puntuar -> bloque oculto, 0 dorado */
    ChampResetForTest();
    char outB[512];
    snprintf(outB, sizeof(outB), "%s_sin_%dx%d.png", prefix, w, h);
    Shot(outB);
    int goldB = CountGold(outB);

    /* UI_ACCENT (255,179,0) es ambar y satura el contador: la metrica es
       el DELTA de dorado (bloque campeonato = GOLD 255,215,0, unico uso
       de GOLD en DrawPauseState). */
    int ok = (goldA - goldB > 300 && goldB > 0);
    printf("%s: campeonato en pausa dorado con=%d sin=%d delta=%d (%s)\n",
           ok ? "OK  " : "FAIL", goldA, goldB, goldA - goldB, outA);
    CloseWindow();
    return ok ? 0 : 1;
}
