#define _POSIX_C_SOURCE 200809L
/* uisnap_rimcycle: verificacion del ciclo de vida del preview 3D del rin (A9).
   Comprueba, por pantalla y con captura final:
     1. el preview nace con el estilo apuntado por env (gen 1);
     2. cambiar el tint del coche regenera el modelo (clave de cache con tint);
     3. cambiar de estilo regenera;
     4. cambiar de pestana libera el preview (style = -1).
   usage: uisnap_rimcycle <w> <h> <out_prefix> */
#include "raylib.h"
#include "rlgl.h"
#include "garage.h"
#include "model.h"
#include "save.h"
#include "ui_core.h"
#include "audio_sys.h"
#include <stdio.h>
#include <stdlib.h>

static int g_fails = 0;

static void Check(const char *name, bool ok)
{
    printf("%s: %s\n", name, ok ? "OK" : "FALLO");
    if (!ok) g_fails++;
}

int main(int argc, char **argv)
{
    if (argc < 4) {
        printf("usage: %s <w> <h> <out_prefix>\n", argv[0]);
        return 1;
    }
    int w = atoi(argv[1]), h = atoi(argv[2]);
    const char *prefix = argv[3];
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "uisnap_rimcycle");
    {
        float uiS = (float)w / 960.0f;
        float uiSy = (float)h / 540.0f;
        if (uiSy < uiS) uiS = uiSy;
        if (uiS > 1.0f) uiS = 1.0f;
        if (uiS < 0.55f) uiS = 0.55f;
        UI_SetScale(uiS);
    }
    SaveInit();
    AudioSysInit();

    ModelSlot slots[MODEL_COUNT] = { 0 };
    ModelInitSlots(slots);
    int curSlot = -1;
    ModelLoadPreferred(slots, &curSlot);

    /* 1) item fuera del rango de rines no crea preview */
    setenv("1TH_GARAGE_TAB", "3", 1);
    {
        char item[8];
        snprintf(item, sizeof(item), "%d", TUNING_WHEELSET_COUNT + 1 + 99);
        setenv("1TH_GARAGE_ITEM", item, 1);
    }
    GarageApplyDebugEnv();
    Check("estilo fuera de rango no crea preview", GarageRimPreviewStyle() == -1);

    {
        char item[8];
        snprintf(item, sizeof(item), "%d", TUNING_WHEELSET_COUNT + 1);
        setenv("1TH_GARAGE_ITEM", item, 1);
    }
    GarageApplyDebugEnv();
    BeginDrawing();
    ClearBackground((Color){ 18, 18, 24, 255 });
    DrawGarageScene(slots, curSlot);
    EndDrawing();
    Check("preview nace con el estilo pedido", GarageRimPreviewStyle() == 0);
    Check("gen 1 tras la primera carga", GarageRimPreviewGen() == 1);

    /* 2) cambiar el tint del coche regenera (misma pestana, mismo item) */
    if (curSlot >= 0 && slots[curSlot].loaded)
        slots[curSlot].tint = (Color){ 200, 60, 60, 255 };
    BeginDrawing();
    ClearBackground((Color){ 18, 18, 24, 255 });
    DrawGarageScene(slots, curSlot);
    EndDrawing();
    Check("cambio de tint regenera el preview", GarageRimPreviewGen() == 2);
    Check("el estilo se mantiene tras el tint", GarageRimPreviewStyle() == 0);

    /* 3) cambiar de estilo regenera */
    {
        char item[8];
        snprintf(item, sizeof(item), "%d", TUNING_WHEELSET_COUNT + 2);
        setenv("1TH_GARAGE_ITEM", item, 1);
    }
    GarageApplyDebugEnv();
    BeginDrawing();
    ClearBackground((Color){ 18, 18, 24, 255 });
    DrawGarageScene(slots, curSlot);
    EndDrawing();
    Check("cambio de estilo regenera", GarageRimPreviewGen() == 3);
    Check("el estilo nuevo queda cacheado", GarageRimPreviewStyle() == 1);

    /* captura final: rin 1 con tinte del coche + overlay, como en el juego.
       NOTA RLSW: el rasterizador software interpreta los colores de vertice
       en orden BGR, asi que el tinte rojo del rin se ve azulado en las
       capturas headless; en GL de escritorio el orden es correcto. */
    BeginDrawing();
    ClearBackground((Color){ 18, 18, 24, 255 });
    DrawGarageScene(slots, curSlot);
    {
        Camera3D cam = { { 4.6f, 2.1f, 4.6f }, { 0.0f, 0.55f, 0.0f }, { 0, 1, 0 }, 45.0f, 0 };
        Vector2 sp = GetWorldToScreen((Vector3){ 2.35f, 0.9f, 0.0f }, cam);
        printf("sonda: proyeccion centro rin = (%.0f, %.0f)\n", sp.x, sp.y);
        printf("sonda: estilo=%d gen=%d tab=%d item=%d\n", GarageRimPreviewStyle(),
               GarageRimPreviewGen(), (int)GarageDebugTab(), GarageDebugItem());
    }
    DrawGarageOverlay(curSlot, slots);
    EndDrawing();
    char path[256];
    snprintf(path, sizeof(path), "%s_%dx%d.png", prefix, w, h);
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
    printf("captura %s\n", path);

    /* 4) salir de la pestana de rines libera */
    setenv("1TH_GARAGE_TAB", "0", 1);
    GarageApplyDebugEnv();
    BeginDrawing();
    ClearBackground((Color){ 18, 18, 24, 255 });
    DrawGarageScene(slots, curSlot);
    EndDrawing();
    Check("cambio de pestana libera el preview", GarageRimPreviewStyle() == -1);

    printf("rimcycle: %d fallos\n", g_fails);
    ModelUnloadAll(slots);
    AudioSysShutdown();
    return g_fails == 0 ? 0 : 1;
}
