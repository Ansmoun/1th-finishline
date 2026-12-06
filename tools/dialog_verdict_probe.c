/* dialog_verdict_probe: verificacion H6 — los hitos narrativos (flags de
   dialogo) persisten en SaveVerdict y las cond de otras escenas/sesiones
   los leen. Crea una escena con set = h6_pacto, la recarga como escena
   nueva (flagCount=0) y comprueba que la cond h6_pacto sigue activa.
   usage: dialog_verdict_probe [save_h6_probe] */
#include "raylib.h"
#include "dialog.h"
#include "save.h"

#include <stdio.h>
#include <string.h>

static void WriteScene(const char *path, const char *flagName)
{
    FILE *f = fopen(path, "w");
    fprintf(f,
        "[retrato test]\nvrm = 1017081504982463872\n\n"
        "[inicio]\nhablante = test\ntexto = eliges\n"
        "opcion = aceptar -> pacto\nopcion = rechazar -> fin\n\n"
        "[pacto]\nhablante = test\ntexto = pacto sellado\nset = %s\nsiguiente = fin\n",
        flagName);
    fclose(f);
}

int main(void)
{
    const char *dir = "build";
    char pA[128], pB[128];
    snprintf(pA, sizeof(pA), "%s/h6_a.txt", dir);
    snprintf(pB, sizeof(pB), "%s/h6_b.txt", dir);
    WriteScene(pA, "h6_pacto");

    InitWindow(320, 240, "dialog_verdict_probe");

    DialogState d;
    SaveInit();
    bool ok1 = DialogSceneLoad(pA, &d);
    printf("carga escena A: %d\n", ok1);
    if (ok1) DialogJump(&d, "pacto");   /* ejecuta set = h6_pacto */
    printf("jump: cur=%d nodeCount=%d\n", d.cur, d.scene.nodeCount);
    printf("verdict tras jump = %d (esperado 1)\n", SaveGetVerdict("h6_pacto"));
    SavePersist();

    /* "sesion nueva": reset en memoria de flags y reload del save */
    SaveInit();
    memset(&d, 0, sizeof(d));
    bool ok2 = DialogSceneLoad(pA, &d);
    int enSesion = 0;
    for (int i = 0; i < d.flagCount; i++)
        if (strcmp(d.flags[i], "h6_pacto") == 0) enSesion = 1;
    bool cond = DialogFlagActive(&d, "h6_pacto");
    printf("flags en sesion fresca: %d (esperado 0), cond h6_pacto: %d (esperado 1)\n",
           enSesion, cond);

    int verdict = SaveGetVerdict("h6_pacto");
    printf("SaveGetVerdict(h6_pacto) = %d (esperado 1)\n", verdict);

    remove(pA);
    remove(pB);
    CloseWindow();
    bool ok = ok1 && ok2 && enSesion == 0 && cond && verdict == 1;
    printf("ok=%d\n", ok);
    return ok ? 0 : 1;
}
