/* wheeltest - regresion del sistema de llantas de tuning (M5).
   Carga TODOS los coches del juego, separa ruedas, cicla los sets GLB
   (0 = originales, 1-8 = sets Kenney; A4: los rines procedurales alargan
   el ciclo total) y verifica por coche que el ciclo envuelva a 0 exacto
   comparando el frame restaurado contra el original
   (0 px de diferencia = restauracion por memcpy correcta).
   Uso (compilar a mano, ver deuda #3 del reporte):
     gcc -Wall -Wextra -std=c99 -O2 -I<raylib>/src -Iinclude \
         tools/cars/wheeltest.c $(find src -maxdepth 1 -name '*.c' ! -name 'main.c') \
         <raylib>/src/libraylib.a -o build/wheeltest \
         -lGL -lm -lpthread -ldl -lrt -lX11
     DISPLAY=:99 ./build/wheeltest
   Salida esperada: "RESUMEN: ok=14 sinRuedas=0 de 14 coches" + OK. */
#include "raylib.h"
#include "model.h"

extern int TuningWheelSetCount(void);
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(640, 480, "wheeltest_all");
    ModelSlot *slots = calloc(MODEL_COUNT, sizeof(ModelSlot));
    ModelInitSlots(slots);

    int totalOk = 0, totalNoWheels = 0, totalFail = 0;
    /* Coches sin ruedas de motor ACEPTADOS y documentados (DECISIONES
       2026-12-13): sus ruedas van fusionadas en mallas de carroceria con
       nombres genericos y el corte por cluster produce fragmentos que no
       pasan el filtro geometrico; el coche se ve bien. Cualquier coche
       FUERA de esta lista que pierda ruedas deja el test en rojo. */
    static const char *kSinRuedasOk[] = { "soarerz30" };
    for (int i = 0; i < MODEL_COUNT; i++) {
        ModelSlot *sl = &slots[i];
        if (!ModelTryLoadRel(ModelPathOf(i), &sl->model)) {
            printf("%s: FAIL carga\n", ModelPathOf(i));
            totalFail++;
            continue;
        }
        sl->loaded = true;
        ModelSplitWheels(sl);
        if (!sl->hasWheels) {
            const char *base = strrchr(ModelPathOf(i), '/');
            base = base ? base + 1 : ModelPathOf(i);
            int ok = 0;
            for (size_t k = 0; k < sizeof(kSinRuedasOk) / sizeof(kSinRuedasOk[0]);
                 k++) {
                const char *dot = strstr(base, ".glb");
                size_t n = dot ? (size_t)(dot - base) : strlen(base);
                if (strlen(kSinRuedasOk[k]) == n
                    && strncmp(base, kSinRuedasOk[k], n) == 0) {
                    ok = 1;
                    break;
                }
            }
            printf("%s: sin ruedas detectadas (wheelCount=0)%s\n",
                   ModelPathOf(i), ok ? " [aceptado]" : "");
            if (ok) totalOk++; else totalNoWheels++;
            continue;
        }
        int before = sl->wheelCount;
        unsigned char ref[640*480*4];
        Camera3D cam = { 0 };
        cam.position = (Vector3){ 3.5f, 2.2f, 4.5f };
        cam.target = (Vector3){ 0.0f, 0.6f, 0.0f };
        cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };
        cam.fovy = 45.0f;
        Vector3 off = { sl->ox, sl->oy, sl->oz };
        BeginDrawing(); ClearBackground(GRAY); BeginMode3D(cam);
        ModelDrawBody(sl, off, WHITE);
        ModelDrawWheels(sl, off, 0.0f, 0.0f, 0.0f, 0.0f);
        EndMode3D(); EndDrawing();
        Image img = LoadImageFromScreen();
        memcpy(ref, img.data, sizeof(ref));
        UnloadImage(img);

        int bad = 0;
        int invisibleSets = 0;
        printf("%s diffs por set:", ModelPathOf(i));
        for (int s = 1; s <= TUNING_WHEELSET_COUNT; s++) {
            TuningCycleWheels(sl);
            if (sl->tuning.wheelSet != s) { bad++; break; }
            BeginDrawing(); ClearBackground(GRAY); BeginMode3D(cam);
            ModelDrawBody(sl, off, WHITE);
            ModelDrawWheels(sl, off, 0.0f, 0.0f, 0.0f, 0.0f);
            EndMode3D(); EndDrawing();
            /* visibilidad: el set debe cambiar px respecto al original */
            Image imgS = LoadImageFromScreen();
            Color *cs = LoadImageColors(imgS);
            int dpx = 0;
            for (int p = 0; p < 640*480; p++) {
                Color r = ((Color*)ref)[p];
                if (abs(r.r - cs[p].r) > 8 || abs(r.g - cs[p].g) > 8 || abs(r.b - cs[p].b) > 8) dpx++;
            }
            UnloadImageColors(cs);
            UnloadImage(imgS);
            printf(" s%d=%d", s, dpx);
            if (dpx == 0) invisibleSets++;
        }
        printf("\n");
        if (invisibleSets > 0) {
            printf("%s: %d set(s) SIN cambio visible respecto al original\n",
                   ModelPathOf(i), invisibleSets);
            bad += invisibleSets;
        }
        /* A4: los rines procedurales alargan el ciclo
           (0..TuningWheelSetCount()); envolver hasta volver a 0. */
        int guard = TuningWheelSetCount() + 2;
        TuningCycleWheels(sl);
        while (sl->tuning.wheelSet != 0 && guard-- > 0) TuningCycleWheels(sl);
        if (sl->tuning.wheelSet != 0) bad++;

        /* comparar frame restaurado contra el original */
        BeginDrawing(); ClearBackground(GRAY); BeginMode3D(cam);
        ModelDrawBody(sl, off, WHITE);
        ModelDrawWheels(sl, off, 0.0f, 0.0f, 0.0f, 0.0f);
        EndMode3D(); EndDrawing();
        Image img2 = LoadImageFromScreen();
        int diffpx = 0;
        Color *c2 = LoadImageColors(img2);
        for (int p = 0; p < 640*480; p++) {
            Color r = ((Color*)ref)[p];
            if (abs(r.r - c2[p].r) > 8 || abs(r.g - c2[p].g) > 8 || abs(r.b - c2[p].b) > 8) diffpx++;
        }
        UnloadImageColors(c2);
        UnloadImage(img2);

        if (bad == 0 && diffpx == 0) {
            printf("%s: OK ruedas=%d ciclo envuelto a 0 exacto\n", ModelPathOf(i), before);
            totalOk++;
        } else {
            printf("%s: PROBLEMA ruedas=%d bad=%d diffpx=%d\n", ModelPathOf(i), before, bad, diffpx);
            totalFail++;
        }
        TuningResetWheels(sl);
        /* liberar por iteracion: con 100+ coches el conjunto cargado
           simultaneamente supera la memoria del sandbox (cgroup 4 GB) y
           el test muere de OOM a mitad de flota. wheelM/wheelOrig comparten
           mallas y materiales con sl->model: solo se suelta el modelo. */
        UnloadModel(sl->model);
        sl->loaded = false;
    }
    printf("RESUMEN: ok=%d problemas=%d sinRuedas=%d de %d coches\n", totalOk, totalFail, totalNoWheels, MODEL_COUNT);
    TuningResetWheels(slots);
    ModelUnloadAll(slots);
    CloseWindow();
    free(slots);
    if (totalOk == MODEL_COUNT && totalFail == 0 && totalNoWheels == 0) {
        printf("OK\n");
        return 0;
    }
    printf("FALLO\n");
    return 1;
}
