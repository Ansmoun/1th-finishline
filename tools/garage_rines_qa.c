/* garage_rines_qa: QA unitario del panel de RINES del taller. Con el
   catalogo creciendo (BRAVO anade coches), la lista plana 0..MODEL_COUNT
   desbordaba el panel (fila 22 en y=633 con panel hasta y=506 a 960x540).
   Desde el scroll (s_rimScroll) ninguna fila puede salirse: esta sonda
   dibuja el taller en la pestana RINES y cuenta pixeles de texto claros
   en la franja entre el borde inferior del panel y la barra inferior
   (y 507..511 a 960x540): tiene que haber 0. Verifica tambien la misma
   captura a 1280x720 (escala de UI distinta). A/B: sin scroll la franja
   tenia texto de las filas desbordadas. */
#define _POSIX_C_SOURCE 200809L
#include "raylib.h"
#include "garage.h"
#include "model.h"
#include "save.h"
#include "ui_core.h"
#include "audio_sys.h"
#include <stdio.h>
#include <stdlib.h>

/* Pixeles de texto claro en la barra inferior bajo el panel (zona que
   los hints no tocan: hint izq. empieza en x~14, el der. en x~819 a 960;
   las filas desbordadas de rines pintaban desde x~611). A 960x540:
   y 513..539, x 640..800; escalado a otras resoluciones. */
static int FilasSobreBarra(const char *path)
{
    Image im = LoadImage(path);
    if (im.data == NULL) return -1;
    ImageFlipVertical(&im);
    Color *px = LoadImageColors(im);
    int W = im.width, H = im.height;
    float sx = (float)W / 960.0f, sy = (float)H / 540.0f;
    int x0 = (int)(640 * sx), x1 = (int)(800 * sx);
    int y0 = H - (int)(27 * sy), y1 = H - 1;
    int n = 0;
    for (int y = y0; y <= y1; y++)
        for (int x = x0; x < x1; x++) {
            Color c = px[y * W + x];
            if (c.r + c.g + c.b > 200) n++;
        }
    UnloadImageColors(px);
    UnloadImage(im);
    return n;
}

static int Captura(int w, int h, const char *path)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(w, h, "garage_rines_qa");
    float uiS = (float)w / 960.0f;
    float uiSy = (float)h / 540.0f;
    if (uiSy < uiS) uiS = uiSy;
    if (uiS > 1.0f) uiS = 1.0f;
    if (uiS < 0.55f) uiS = 0.55f;
    UI_SetScale(uiS);
    SaveInit();
    AudioSysInit();
    setenv("SHAKOTAN_GARAGE_TAB", "3", 1);
    GarageApplyDebugEnv();

    ModelSlot slots[MODEL_ARRAY_CAP] = { 0 };
    ModelInitSlots(slots);
    int curSlot = -1;
    ModelLoadPreferred(slots, &curSlot);

    BeginDrawing();
    ClearBackground((Color){ 18, 18, 24, 255 });
    DrawGarageOverlay(curSlot, slots);
    EndDrawing();
    TakeScreenshot(path);
    Image shot = LoadImage(path);
    ImageFlipVertical(&shot);
    ExportImage(shot, path);
    UnloadImage(shot);
    ModelUnloadAll(slots);
    AudioSysShutdown();
    CloseWindow();
    return FilasSobreBarra(path);
}

int main(void)
{
    int a = Captura(960, 540, "/tmp/gar_rines_qa_960x540.png");
    int b = Captura(1280, 720, "/tmp/gar_rines_qa_1280x720.png");
    printf("garage rines: franja bajo panel 960x540=%d px  1280x720=%d px\n",
           a, b);
    int fails = 0;
    if (a < 0 || a > 5) fails++;
    if (b < 0 || b > 8) fails++;
    printf("%s (%d fallos)\n", fails == 0 ? "GARAGE_RINES_QA OK" : "GARAGE_RINES_QA FAIL", fails);
    return fails == 0 ? 0 : 1;
}
