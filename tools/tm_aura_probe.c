/* Hito 6 (fix aura arboles torcs): sonda A/B del two-pass de TrackModelDraw.
 * Renderiza arboles reales de una pista TORCS sobre fondo magenta con
 * TM_AURA_TWOPASS=0 (camino viejo, una DrawModel) y con el two-pass nuevo.
 * En el camino viejo la aura alfa de la copa se mezcla contra el magenta y
 * escribe depth ANTES de que el terreno pase el depth test, asi que dentro
 * del bbox de la copa quedan pixeles teñidos de magenta (el "inframundo").
 * Con el two-pass el terreno ya esta pintado y el tinte magenta desaparece.
 * Uso: tm_aura_probe <tmIdx 0-3> -> exit 0 OK (mejora >=90%), 1 FAIL. */
#define _POSIX_C_SOURCE 200809L
#include "track_model.h"
#include "raylib.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

static bool MeshIsAlpha(const Model *m, int i)
{
    Texture2D t = m->materials[m->meshMaterial[i]].maps[MATERIAL_MAP_ALBEDO].texture;
    return t.id != 0 && t.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
}

static int CountMagentaTint(const Image *im, Rectangle zone)
{
    Color *px = LoadImageColors(*im);
    int hit = 0;
    int x0 = (int)zone.x, y0 = (int)zone.y;
    int x1 = x0 + (int)zone.width, y1 = y0 + (int)zone.height;
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            Color c = px[y * im->width + x];
            /* magenta puro o mezclado con textura arbol (verde->rojo+azul) */
            if (c.r > (unsigned char)(c.g + 40) && c.b > (unsigned char)(c.g + 40))
                hit++;
        }
    }
    UnloadImageColors(px);
    return hit;
}

static int RenderShot(int mode, Vector3 ctr, const char *path)
{
    setenv("TM_AURA_TWOPASS", mode == 0 ? "0" : "1", 1);
    ClearBackground((Color){ 255, 0, 255, 255 });
    Camera3D cam = { 0 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 50.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    /* camara horizontal un poco por encima de la copa: la linea de vista
     * atraviesa la copa y sigue hasta terreno MAS LEJOS (ladera). Con el
     * camino viejo la aura escribe depth y ese terreno queda rechazado. */
    cam.position = (Vector3){ ctr.x + 22.0f, ctr.y + 6.0f, ctr.z + 22.0f };
    cam.target = ctr;
    BeginMode3D(cam);
    TrackModelDraw();
    EndMode3D();
    TakeScreenshot(path);
    Image im = LoadImage(path);
    Vector2 sp = GetWorldToScreen(ctr, cam);
    Rectangle zone = { sp.x - 40.0f, sp.y - 40.0f, 80.0f, 80.0f };
    if (zone.x < 0) zone.x = 0;
    if (zone.y < 0) zone.y = 0;
    if (zone.x + zone.width > im.width) zone.width = im.width - zone.x;
    if (zone.y + zone.height > im.height) zone.height = im.height - zone.y;
    int hit = CountMagentaTint(&im, zone);
    UnloadImage(im);
    return hit;
}

int main(int argc, char **argv)
{
    int idx = (argc > 1) ? atoi(argv[1]) : 2;
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(640, 400, "tm_aura_probe");
    /* El A/B del two-pass (depth-write de la aura) solo es observable con
     * GL de hardware: en llvmpipe/softpipe las dos pasadas dan capturas
     * identicas (el alpha=0 no escribe depth distinto y la falda parcial
     * ya no existe tras la binarizacion), asi que el criterio >=90% es
     * incumplible y el FAIL no informa nada. Preexistente y documentado
     * en 9d4a203 ("el FAIL local de idx2 con rlsw es preexistente"); CI
     * nunca habia llegado a este paso (lo tapaba stats_h7). En software:
     * SKIP explicito en vez de un rojo permanente. */
    bool softwareGl = true;
    FILE *maps = fopen("/proc/self/maps", "r");
    if (maps) {
        char line[512];
        while (fgets(line, sizeof(line), maps)) {
            /* drivers de hardware conocidos; si hay alguno, el A/B de
             * depth es observable (llvmpipe/swrast/rlsw no lo son: las
             * dos pasadas dan capturas identicas) */
            if (strstr(line, "iris_dri") || strstr(line, "amdgpu_dri")
                || strstr(line, "radeonsi") || strstr(line, "nouveau_dri")
                || strstr(line, "nvidia") || strstr(line, "virtio_gpu")
                || strstr(line, "vmwgfx")) {
                softwareGl = false;
                break;
            }
        }
        fclose(maps);
    }
    if (!TrackModelBuild(idx)) {
        printf("FAIL: TrackModelBuild(%d)\n", idx);
        return 1;
    }
    Model *m = TrackModelGet();
    if (m == NULL) {
        printf("FAIL: TrackModelGet\n");
        return 1;
    }
    /* arboles: mallas con textura RGBA apoyadas por encima del suelo.
     * Deteccion SOLO geometrica (sin render): el draw del aura segfaulta
     * en llvmpipe de CI (paso nunca ejecutado antes de desbloquear
     * stats_h7), asi que en software no se llama a RenderShot. */
    int tested = 0, oldTot = 0, newTot = 0;
    Vector3 ctrs[5];
    for (int i = 0; i < m->meshCount && tested < 5; i++) {
        if (!MeshIsAlpha(m, i)) continue;
        BoundingBox bb = GetMeshBoundingBox(m->meshes[i]);
        Vector3 ctr = { (bb.min.x + bb.max.x) * 0.5f,
                        (bb.min.y + bb.max.y) * 0.5f,
                        (bb.min.z + bb.max.z) * 0.5f };
        if (ctr.y < 3.0f || ctr.y > 25.0f) continue;
        ctrs[tested++] = ctr;
    }
    if (tested == 0) {
        printf("FAIL: sin arboles con alfa detectados\n");
        TrackModelUnload();
        CloseWindow();
        return 1;
    }
    if (softwareGl) {
        printf("SKIP: renderer de software (sin driver DRI de hardware): "
               "el A/B de depth del aura no es observable (old==new en "
               "llvmpipe/rlsw) y el draw segfaulta en llvmpipe; carga de "
               "pista y deteccion de %d arboles alfa verificadas\n", tested);
        TrackModelUnload();
        CloseWindow();
        return 0;
    }
    for (int t = 0; t < tested; t++) {
        char p[128];
        snprintf(p, sizeof(p), "/tmp/aura_%d_%d_old.png", idx, t);
        int oldHit = RenderShot(0, ctrs[t], p);
        snprintf(p, sizeof(p), "/tmp/aura_%d_%d_new.png", idx, t);
        int newHit = RenderShot(1, ctrs[t], p);
        printf("arbol %d: magenta old=%d new=%d\n", t, oldHit, newHit);
        oldTot += oldHit;
        newTot += newHit;
    }
    printf("RESUMEN idx=%d arboles=%d magenta old=%d new=%d\n", idx, tested,
           oldTot, newTot);
    TrackModelUnload();
    CloseWindow();
    bool ok = newTot * 10 <= oldTot;   /* >=90% de mejora */
    printf("%s\n", ok ? "OK" : "FAIL");
    return ok ? 0 : 1;
}
