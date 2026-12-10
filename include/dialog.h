#ifndef DIALOG_H
#define DIALOG_H

#include "raylib.h"
#include <stdbool.h>

/* M4: motor de dialogos data-driven (formato propio simple en
   assets/dialogos/<escena>.txt). Ramas por opciones y condiciones de flag
   minima; los retratos se resuelven por hablante con el campo "retrato".
   Formato:
     # comentario
     [retrato rio]
     vrm = 1017081504982463872

     [nodo inicio]
     hablante = rio
     texto = Hola!
     siguiente = pregunta

     [nodo pregunta]
     hablante = rio
     texto = Te apetece correr?
     opcion = Claro, vamos -> carrera
     opcion = Ahora no -> fin
     cond = bandera_x          (solo se entra si la bandera esta activa)
     set = bandera_x           (activa la bandera al entrar al nodo)
     fondo = citynight         (fondo 2D del nodo; vacio = el de la escena)
     anim = thinking           (clip de pose del nodo; vacio = el de la escena)
   Un nodo con "fin" como objetivo (o sin siguiente/opciones) cierra. */

#define DIALOG_MAX_NODES 64
#define DIALOG_MAX_OPTIONS 4
#define DIALOG_MAX_TEXT 512
#define DIALOG_MAX_ID 48
#define DIALOG_MAX_PORTRAITS 8
#define DIALOG_MAX_FLAGS 16

typedef struct {
    char label[96];
    char target[DIALOG_MAX_ID];
    char cond[DIALOG_MAX_ID];
} DialogOption;

typedef struct {
    char id[DIALOG_MAX_ID];
    char speaker[DIALOG_MAX_ID];
    char text[DIALOG_MAX_TEXT];
    char next[DIALOG_MAX_ID];
    char set[DIALOG_MAX_ID];
    /* Novela visual (prototipo): fondo 2D y clip de animacion del nodo.
       Vacios = heredan el de la escena / el clip por defecto. */
    char fondo[64];
    char anim[32];
    DialogOption options[DIALOG_MAX_OPTIONS];
    int optionCount;
} DialogNode;

typedef struct {
    char speaker[DIALOG_MAX_ID];
    char vrm[96];
} DialogPortrait;

typedef struct {
    char name[96];
    char anim[32];                /* P5: clip de pose de escena (opcional) */
    char fondo[64];               /* novela visual: assets/backgrounds/<fondo>.png */
    DialogNode nodes[DIALOG_MAX_NODES];
    int nodeCount;
    DialogPortrait portraits[DIALOG_MAX_PORTRAITS];
    int portraitCount;
} DialogScene;

typedef struct {
    DialogScene scene;
    int cur;                      /* indice del nodo actual, -1 = fin */
    int selected;                 /* opcion seleccionada */
    bool finished;
    char flags[DIALOG_MAX_FLAGS][DIALOG_MAX_ID];
    int flagCount;
} DialogState;

bool DialogSceneLoad(const char *path, DialogState *d);
void DialogUnload(DialogState *d);
void DialogAdvance(DialogState *d);          /* ENTER/ESPACIO: avanza o confirma */
void DialogJump(DialogState *d, const char *id);   /* salta a un nodo por id */
void DialogMoveSelection(DialogState *d, int delta);
const DialogNode *DialogCurrent(const DialogState *d);
const char *DialogPortraitVrm(const DialogState *d, const char *speaker);
bool DialogFlagActive(const DialogState *d, const char *flag);

#endif
