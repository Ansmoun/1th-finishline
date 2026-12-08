/* mundo_test: verificacion de colocacion de la vegetacion M9 con build real
 * del mundo (japon_test es data-level y no construye chunks). Comprueba el
 * gating por region de vallas y campos (solo rural), presencia de arboles en
 * monte y determinismo del conteo entre builds.
 * Compilar con build_tools.sh. */
#include "japon.h"
#include <stdio.h>
#include <stdlib.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

typedef struct {
    int trees, bushes, fences, fields;
} Counts;

static bool Build(Counts *out)
{
    if (!JaponLoadData()) return false;
    if (!JaponBuild()) return false;
    JaponSetTimeOfDay(14.0f);
    out->trees = JaponTree3DCount();
    out->bushes = JaponBush3DCount();
    out->fences = JaponFence3DCount();
    out->fields = JaponField3DCount();
    return true;
}

static void Look(Vector3 p)
{
    JaponSetListener(p);
    Camera3D cam = { 0 };
    cam.fovy = 62.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    cam.up = (Vector3) { 0, 1, 0 };
    cam.position = (Vector3) { p.x, p.y + 4.6f, p.z };
    cam.target = (Vector3) { p.x + 10.0f, p.y + 1.6f, p.z };
    BeginDrawing();
    BeginMode3D(cam);
    JaponDraw();
    EndMode3D();
    EndDrawing();
}

int main(void)
{
    char buf[192];
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 180, "mundo_test");

    Counts c;
    if (!Build(&c)) {
        printf("FAIL: no se pudo construir el mundo\n");
        return 1;
    }

    /* arranque del juego: zona de salida, cerca del pueblo 1 (region urbana);
     * los chunks se construyen al dibujar alrededor del listener */
    Vector3 start = JaponStartPos();
    Look(start);
    snprintf(buf, sizeof(buf), "vallas=%d campos=%d",
             JaponFence3DCount(), JaponField3DCount());
    Check("sin vallas/campos en el nucleo urbano",
          JaponFence3DCount() == 0 && JaponField3DCount() == 0, buf);

    JaponUnload();

    /* valle rural (s~42150, span rural real del criterio M4) */
    if (!Build(&c)) {
        printf("FAIL: segundo build\n");
        return 1;
    }
    Look((Vector3) { 11197.0f, JaponHeightAt(11197.0f, 10692.0f), 10692.0f });
    int f1 = JaponFence3DCount();
    int d1 = JaponField3DCount();
    int t1 = JaponTree3DCount();
    int b1 = JaponBush3DCount();
    snprintf(buf, sizeof(buf), "arboles=%d arbustos=%d vallas=%d campos=%d",
             t1, b1, f1, d1);
    Check("vegetacion completa en el valle rural",
          t1 > 0 && b1 > 0 && f1 > 0 && d1 > 0, buf);

    /* determinismo: reconstruir y comparar conteos */
    int f_prev = f1, d_prev = d1, t_prev = t1, b_prev = b1;
    JaponUnload();
    if (!Build(&c)) {
        printf("FAIL: tercer build\n");
        return 1;
    }
    Look((Vector3) { 11197.0f, JaponHeightAt(11197.0f, 10692.0f), 10692.0f });
    int t2 = JaponTree3DCount();
    int b2 = JaponBush3DCount();
    snprintf(buf, sizeof(buf), "arboles %d->%d arbustos %d->%d vallas %d->%d campos %d->%d",
             t_prev, t2, b_prev, b2, f_prev, JaponFence3DCount(),
             d_prev, JaponField3DCount());
    Check("conteo determinista entre builds",
          t2 == t_prev && b2 == b_prev &&
          JaponFence3DCount() == f_prev && JaponField3DCount() == d_prev, buf);

    JaponUnload();
    CloseWindow();
    printf("\n%s (%d fallos)\n", g_fails == 0 ? "TODO OK" : "HAY FALLOS", g_fails);
    return g_fails != 0;
}
