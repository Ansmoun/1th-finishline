/* cap1_trigger_probe: verificacion H1 — el trigger de cap1 (record de
   Mundo) es alcanzable con el valor corregido (240 s): 200 s lo completa,
   300 s no. Limpia el save local para no depender de partidas previas.
   usage: cap1_trigger_probe */
#include "raylib.h"
#include "save.h"
#include "capitulos.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    InitWindow(320, 240, "cap1_trigger_probe");
    setenv("1TH_SAVE_NO_MIGRATE", "1", 1);
    remove("build/save.ini");
    remove("build/save.meta");

    SaveInit();
    CapitulosLoad();

    /* 300 s: NO debe completar cap1 */
    SaveSetRecord("Mundo (prototipo)", "ae86", 300.0f);
    const CapituloDef *hit = CapitulosCheckTriggers();
    bool cap1StillOpen = !CapitulosIsDone("cap1");
    printf("record 300 s: cap1 abierto=%s  (hit=%s)\n",
           cap1StillOpen ? "si" : "NO", hit ? hit->id : "-");

    /* 200 s: DEBE completar cap1 (record <= 240 s) */
    SaveSetRecord("Mundo (prototipo)", "ae86", 200.0f);
    hit = CapitulosCheckTriggers();
    bool cap1Done = CapitulosIsDone("cap1");
    printf("record 200 s: cap1 done=%s  (hit=%s)\n",
           cap1Done ? "si" : "NO", hit ? hit->id : "-");

    bool ok = cap1StillOpen && cap1Done && hit && strcmp(hit->id, "cap1") == 0;
    printf("ok=%d\n", ok);
    remove("build/save.ini");
    remove("build/save.meta");
    CloseWindow();
    return ok ? 0 : 1;
}
