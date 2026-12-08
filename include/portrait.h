#ifndef PORTRAIT_H
#define PORTRAIT_H

#include "raylib.h"

#include "raylib.h"
#include <stdbool.h>

/* M4: retratos de personajes para el sistema de dialogos. Renderiza un
   .vrm (gzip-aware, sin modificar el asset de main) a una RenderTexture
   y la cachea por archivo. Con PortraitsSetAnimated(true) los retratos
   se re-renderizan por frame con assets/animations/idle.anim (el modelo
   queda retenido solo mientras la animacion esta activa; al desactivar
   se libera y queda el cache de texturas estaticas). */

bool LoadPortraitVrm(const char *vrmName, RenderTexture *out);
/* P5: clip de pose de escena (assets/animations/<nombre>.anim, cargado por
   datos). NULL vuelve al idle; mientras el retrato "habla" prima talking. */
void PortraitsSetClip(const char *name);
void PortraitsSetAnimated(bool animated);
void PortraitsSetTalking(bool talking);
void PortraitsUpdate(float dt);
void PortraitsUnloadAll(void);

/* A6 (#14): presupuesto de personajes 3D en carrera. maxConcurrent limita
   cuantos modelos VRM pueden estar cargados a la vez (0 = ninguno nuevo;
   -1 = sin limite). Al superar el tope se desaloja el retrato menos usado
   recientemente (LRU); el HUD/dialogo lo recarga si lo vuelve a pedir. */
void PortraitsSetBudget(int maxConcurrent);
int  PortraitsBudgetMax(void);
/* Metricas agregadas de la cache viva (para HUD dev y verificacion). */
void PortraitsMetrics(int *outCount, int *outMax, int *outTris, int *outDrawCalls);
const char *PortraitsMetricsLine(void);

#endif
