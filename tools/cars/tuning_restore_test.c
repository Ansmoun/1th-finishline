/* tuning_restore_test - verifica la persistencia del tuning por la ruta
   REAL de carga del juego: escribe tuning+tinte en el save, recarga y
   carga el coche preferido con ModelLoadPreferred (LoadSlotModel ->
   TuningRestore), comprobando spoiler/color/wheelSet/tinte.
   Compilar a mano como tools/cars/wheeltest.c (misma receta).
   Salida esperada: "RESTORE OK" y exit 0. Limpia build/save.ini. */
#include "raylib.h"
#include "model.h"
#include "save.h"

extern void SaveResetForTest(void);
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <stdlib.h>

int main(void)
{
    SetTraceLogLevel(LOG_ERROR);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 240, "restoretest");
    mkdir("build", 0755);
    remove("build/save.ini");
    SaveInit();
    SaveSetCarTuning("assets/cars/ae86.glb", 2, 3, 6);
    SaveSetCarColor("assets/cars/ae86.glb", 4);
    SavePersist();
    SaveResetForTest();
    SaveInit();

    ModelSlot *slots = calloc(MODEL_COUNT, sizeof(ModelSlot));
    ModelInitSlots(slots);
    int cur = -1;
    if (!ModelLoadPreferred(slots, &cur)) { printf("FAIL carga\n"); return 1; }
    ModelSlot *sl = &slots[cur];
    const TuningState *t = &sl->tuning;
    printf("spoiler=%d (esp 2) colorIdx=%d (esp 3) wheelSet=%d (esp 6)\n",
           t->spoiler, t->colorIdx, t->wheelSet);
    printf("tint=%s (esp verde) meshBuilt=%d hasWheels=%d\n",
           sl->tintName, t->meshBuilt, sl->hasWheels);
    int ok = (t->spoiler == 2 && t->colorIdx == 3 && t->wheelSet == 6
              && t->meshBuilt && strcmp(sl->tintName, "verde") == 0);
    printf("%s\n", ok ? "RESTORE OK" : "RESTORE FAIL");
    ModelUnloadAll(slots);
    free(slots);
    remove("build/save.ini");
    CloseWindow();
    return ok ? 0 : 1;
}
