/* Hito 8: danos — deformacion de malla + desgaste y reparacion.
 *  A) impacto deforma la zona: sonda de vertices desplazados + max disp
 *  B) deformacion VISIBLE: render A/B (checksum de pantalla) antes/despues
 *  C) la deformacion persiste durante la carrera (no se deshace sola)
 *  D) ciclo desgaste->reparacion con numeros y persistencia en save
 *  E) coste por impacto dentro de presupuesto (ms)
 * usage: danio_h8_test
 */
#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include "model.h"
#include "car_damage.h"
#include "save.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static unsigned int ScreenChecksum(void)
{
    Image img = LoadImageFromScreen();
    unsigned int h = 2166136261u;
    for (int y = 0; y < img.height; y += 4)
        for (int x = 0; x < img.width; x += 4) {
            Color c = GetImageColor(img, x, y);
            h = (h ^ c.r) * 16777619u;
            h = (h ^ c.g) * 16777619u;
            h = (h ^ c.b) * 16777619u;
        }
    UnloadImage(img);
    return h;
}

int main(void)
{
    InitWindow(320, 240, "danio_h8_test");
    SetTargetFPS(60);

    ModelSlot slot;
    memset(&slot, 0, sizeof(slot));
    /* slot minimo: cargar el modelo directamente via la API de ModelSlot */
    slot.loaded = false;
    /* cargar un coche del catalogo en el slot 0 */
    {
        Model m = LoadModel("assets/cars/s15_toon.glb");
        if (m.meshCount == 0) { printf("FAIL: modelo no cargo\n"); return 1; }
        slot.model = m;
        slot.loaded = true;
        slot.scale = 1.0f;
        slot.wheelMask = NULL;
    }

    /* ---- A: el impacto deforma la zona (sonda de vertices) ---- */
    bool bound = CarDamageBind(&slot);
    Check("bind de la malla", bound, "copia CPU creada");

    int verts0 = CarDamageVertsMoved();
    float disp0 = CarDamageMaxDisp();
    Vector3 hitNose = { 0.0f, 0.0f, -1.9f };  /* morro (front = -Z) */
    Vector3 dirIn  = { 0.0f, 0.0f, 1.0f };    /* el muro empuja hacia atras */
    CarDamageApply(&slot, hitNose, dirIn, 14.0f);
    int verts1 = CarDamageVertsMoved();
    float disp1 = CarDamageMaxDisp();
    char buf[128];
    snprintf(buf, sizeof(buf), "vertices %d -> %d, disp max %.3f -> %.3f m",
             verts0, verts1, disp0, disp1);
    Check("A impacto deforma la zona", verts1 > 10 && disp1 > 0.02f, buf);

    /* ---- B: la deformacion es VISIBLE (checksum A/B de pantalla) ---- */
    Camera3D cam = { 0 };
    cam.position = (Vector3){ 4.0f, 2.0f, -4.0f };
    cam.target = (Vector3){ 0.0f, 0.0f, 0.0f };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    BeginDrawing();
    ClearBackground((Color){ 40, 90, 140, 255 });
    BeginMode3D(cam);
    /* la deformacion puede caer en cualquier malla (el morro de un coche
     * toon no siempre es meshes[0]): se dibujan todas */
    for (int mi = 0; mi < slot.model.meshCount; mi++)
        DrawMesh(slot.model.meshes[mi], LoadMaterialDefault(), MatrixIdentity());
    EndMode3D();
    EndDrawing();
    unsigned int before = ScreenChecksum();

    CarDamageRestore(&slot);
    BeginDrawing();
    ClearBackground((Color){ 40, 90, 140, 255 });
    BeginMode3D(cam);
    /* la deformacion puede caer en cualquier malla (el morro de un coche
     * toon no siempre es meshes[0]): se dibujan todas */
    for (int mi = 0; mi < slot.model.meshCount; mi++)
        DrawMesh(slot.model.meshes[mi], LoadMaterialDefault(), MatrixIdentity());
    EndMode3D();
    EndDrawing();
    unsigned int after = ScreenChecksum();
    snprintf(buf, sizeof(buf), "checksum %08x vs %08x", before, after);
    Check("B deformacion visible A/B", before != after, buf);

    /* ---- C: persistente durante la carrera (no se deshace sola) ---- */
    CarDamageApply(&slot, hitNose, dirIn, 14.0f);
    float dispMid = CarDamageMaxDisp();
    for (int f = 0; f < 120; f++) {
        BeginDrawing();
        ClearBackground(BLACK);
        EndDrawing();
    }
    float dispLate = CarDamageMaxDisp();
    snprintf(buf, sizeof(buf), "disp %.3f -> %.3f tras 120 frames", dispMid, dispLate);
    Check("C persiste en la carrera", fabsf(dispLate - dispMid) < 1e-6f, buf);

    /* ---- D: ciclo desgaste -> reparacion con numeros + save ---- */
    SaveInit();
    const char *cid = ModelPathOf(0);
    if (!cid) cid = "test_h8";
    SaveSetCarWear(cid, 0);
    int w0 = SaveGetCarWear(cid);
    SaveSetCarWear(cid, 37);
    int w1 = SaveGetCarWear(cid);
    int cost = SaveGetCarWear(cid) * 12;
    SavePersist();
    SaveInit();
    int w2 = SaveGetCarWear(cid);
    SaveSetCarWear(cid, 0);
    SavePersist();
    snprintf(buf, sizeof(buf), "wear %d -> %d, coste %d, tras recargar %d",
             w0, w1, cost, w2);
    Check("D ciclo desgaste/reparacion", w0 == 0 && w1 == 37 && w2 == 37, buf);

    /* ---- E: coste por impacto ---- */
    double t0 = GetTime();
    for (int i = 0; i < 20; i++) {
        Vector3 hh = { 0.5f * (float)(i % 5) - 1.0f, 0.2f, -1.8f + 0.2f * (float)i };
        CarDamageApply(&slot, hh, dirIn, 10.0f);
    }
    double ms = (GetTime() - t0) * 1000.0 / 20.0;
    snprintf(buf, sizeof(buf), "%.3f ms por impacto", ms);
    Check("E coste por impacto", ms < 2.0, buf);

    CarDamageRelease();
    UnloadModel(slot.model);
    printf("%s\n", g_fails == 0 ? "DANIO_H8 TODO OK" : "DANIO_H8 FALLOS");
    CloseWindow();
    return g_fails == 0 ? 0 : 1;
}
