/* portrait_gate_probe: verificacion #14 (mitigacion ALFA) — PortraitsUpdate
   solo re-renderiza los retratos marcados con PortraitsMarkVisible. Carga
   dos VRMs, los dibuja en pantalla y compara frames del framebuffer:
   el marcado visible cambia (animacion), el oculto queda congelado.
   (LoadImageFromTexture no funciona en RLSW; se verifica por pantalla.)
   usage: portrait_gate_probe <vrmA> <vrmB> <shot0.png> <shot1.png> <shot2.png> */
#include "raylib.h"
#include "portrait.h"
#include "model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void Shot(const char *path)
{
    TakeScreenshot(path);
    Image img = LoadImage(path);
    ImageFlipVertical(&img);
    ExportImage(img, path);
    UnloadImage(img);
    printf("captura %s\n", path);
}

/* diff de la mitad (izq/der) entre dos capturas 960x540 */
static int DiffHalf(const char *fa, const char *fb, bool leftHalf)
{
    Image a = LoadImage(fa);
    Image b = LoadImage(fb);
    if (a.width != b.width || a.height != b.height) { UnloadImage(a); UnloadImage(b); return -1; }
    int x0 = leftHalf ? 0 : a.width / 2;
    int x1 = leftHalf ? a.width / 2 : a.width;
    int diff = 0;
    for (int y = 0; y < a.height; y += 2)
        for (int x = x0; x < x1; x += 2) {
            Color ca = GetImageColor(a, x, y);
            Color cb = GetImageColor(b, x, y);
            if (abs((int)ca.r - (int)cb.r) + abs((int)ca.g - (int)cb.g)
                + abs((int)ca.b - (int)cb.b) > 16)
                diff++;
        }
    UnloadImage(a);
    UnloadImage(b);
    return diff;
}

static void DrawPortraits(RenderTexture *ta, RenderTexture *tb)
{
    BeginDrawing();
    ClearBackground(BLACK);
    DrawTexturePro(ta->texture,
                   (Rectangle){ 0, 0, (float)ta->texture.width,
                                -(float)ta->texture.height },
                   (Rectangle){ 60, 120, 320, 320 }, (Vector2){ 0, 0 }, 0, WHITE);
    DrawTexturePro(tb->texture,
                   (Rectangle){ 0, 0, (float)tb->texture.width,
                                -(float)tb->texture.height },
                   (Rectangle){ 580, 120, 320, 320 }, (Vector2){ 0, 0 }, 0, WHITE);
    EndDrawing();
}

int main(int argc, char **argv)
{
    const char *vrmA = (argc > 1) ? argv[1] : "1017081504982463872.vrm";
    const char *vrmB = (argc > 2) ? argv[2] : "1483167862239011394.vrm";
    const char *f0 = (argc > 3) ? argv[3] : "/tmp/pg0.png";
    const char *f1 = (argc > 4) ? argv[4] : "/tmp/pg1.png";
    const char *f2 = (argc > 5) ? argv[5] : "/tmp/pg2.png";
    InitWindow(960, 540, "portrait_gate_probe");

    RenderTexture ta, tb;
    bool okA = LoadPortraitVrm(vrmA, &ta);
    bool okB = LoadPortraitVrm(vrmB, &tb);
    printf("carga A=%d B=%d\n", okA, okB);
    if (!okA || !okB) {
        printf("FALLO: sin los dos retratos\n");
        CloseWindow();
        return 1;
    }

    PortraitsSetAnimated(true);

    /* fase 0: sin animar (nadie visible) */
    DrawPortraits(&ta, &tb);
    Shot(f0);

    /* fase 1: solo A visible (se expira la ventana keep-alive previa) */
    PortraitsUpdate(0.5f);
    for (int f = 0; f < 45; f++) {
        PortraitsUpdate(1.0f / 30.0f);
        PortraitsMarkVisible(vrmA);
        BeginDrawing();
        EndDrawing();
    }
    DrawPortraits(&ta, &tb);
    Shot(f1);

    /* fase 2: solo B visible (A debe congelarse tras expirar su ventana) */
    PortraitsUpdate(0.5f);
    for (int f = 0; f < 45; f++) {
        PortraitsUpdate(1.0f / 30.0f);
        PortraitsMarkVisible(vrmB);
        BeginDrawing();
        EndDrawing();
    }
    DrawPortraits(&ta, &tb);
    Shot(f2);

    PortraitsUnloadAll();
    CloseWindow();

    int dA1 = DiffHalf(f0, f1, true);
    int dB1 = DiffHalf(f0, f1, false);
    int dA2 = DiffHalf(f1, f2, true);
    int dB2 = DiffHalf(f1, f2, false);
    printf("A visible:  izq diff=%d (debe >0)  der diff=%d (debe 0)\n", dA1, dB1);
    printf("B visible:  izq diff=%d (debe 0)   der diff=%d (debe >0)\n", dA2, dB2);
    bool ok = dA1 > 0 && dB1 == 0 && dA2 == 0 && dB2 > 0;
    printf("ok=%d\n", ok);
    return ok ? 0 : 1;
}
