/* dialog_check: valida todas las escenas de dialogo del juego (assets/dialogos).
   Comprueba que cada "siguiente"/objetivo de "opcion" apunta a un nodo
   existente (o "fin"/vacio) y que cada hablante tiene retrato declarado
   (aviso, no error). Exit 0 si todo ok, 1 si hay enlaces rotos.
   Se compila con tools/build_harnesses.sh. */
#include "raylib.h"
#include "dialog.h"
#include <stdio.h>
#include <string.h>
#include <dirent.h>

static int ValidateScene(const char *path)
{
    DialogState st;
    memset(&st, 0, sizeof(st));
    if (!DialogSceneLoad(path, &st)) {
        printf("ERROR: %s no parsea\n", path);
        return 1;
    }
    int errs = 0;
    for (int i = 0; i < st.scene.nodeCount; i++) {
        const DialogNode *n = &st.scene.nodes[i];
        for (int j = 0; j < i; j++) {
            if (strcmp(st.scene.nodes[j].id, n->id) == 0) {
                printf("ERROR: %s: id de nodo duplicado '%s'\n", path, n->id);
                errs++;
                break;
            }
        }
        if (n->text[0] == '\0' && n->optionCount == 0)
            printf("AVISO: %s: nodo '%s' sin texto\n", path, n->id);
        for (int k = 0; k < n->optionCount; k++) {
            const char *t = n->options[k].target;
            if (t[0] == '\0' || strcmp(t, "fin") == 0) continue;
            bool found = false;
            for (int j = 0; j < st.scene.nodeCount; j++)
                if (strcmp(st.scene.nodes[j].id, t) == 0) { found = true; break; }
            if (!found) {
                printf("ERROR: %s: opcion '%s' -> nodo inexistente '%s'\n",
                       path, n->options[k].label, t);
                errs++;
            }
        }
        const char *nx = n->next;
        if (nx[0] != '\0' && strcmp(nx, "fin") != 0) {
            bool found = false;
            for (int j = 0; j < st.scene.nodeCount; j++)
                if (strcmp(st.scene.nodes[j].id, nx) == 0) { found = true; break; }
            if (!found) {
                printf("ERROR: %s: nodo '%s' -> siguiente inexistente '%s'\n",
                       path, n->id, nx);
                errs++;
            }
        }
        if (n->speaker[0] != '\0' && n->optionCount == 0) {
            bool hasPortrait = false;
            for (int p = 0; p < st.scene.portraitCount; p++)
                if (strcmp(st.scene.portraits[p].speaker, n->speaker) == 0)
                    { hasPortrait = true; break; }
            if (!hasPortrait)
                printf("AVISO: %s: hablante '%s' sin retrato declarado\n",
                       path, n->speaker);
        }
    }
    if (st.scene.anim[0] != '\0') {
        char rel[160];
        snprintf(rel, sizeof(rel), "assets/animations/%s.anim", st.scene.anim);
        FILE *f = fopen(rel, "r");
        if (!f) {
            printf("ERROR: %s: anim '%s' no existe (%s)\n", path,
                   st.scene.anim, rel);
            errs++;
        } else {
            fclose(f);
        }
    }
    printf("%s: %d nodos, %d retratos%s, %s\n", path, st.scene.nodeCount,
           st.scene.portraitCount,
           st.scene.anim[0] ? " (anim)" : "", errs ? "CON ERRORES" : "ok");
    DialogUnload(&st);
    return errs;
}

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    const char *dir = "assets/dialogos";
    DIR *d = opendir(dir);
    if (!d) { printf("sin directorio %s\n", dir); return 1; }
    int errs = 0, scenes = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        size_t n = strlen(e->d_name);
        if (n > 4 && strcmp(e->d_name + n - 4, ".txt") == 0) {
            char path[512];
            snprintf(path, sizeof(path), "%s/%s", dir, e->d_name);
            errs += ValidateScene(path);
            scenes++;
        }
    }
    closedir(d);
    printf("escenas=%d errores=%d\n", scenes, errs);
    return errs ? 1 : 0;
}
