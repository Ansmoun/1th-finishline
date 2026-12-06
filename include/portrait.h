#ifndef PORTRAIT_H
#define PORTRAIT_H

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
/* #14: la UI marca el retrato que dibuja este frame; PortraitsUpdate solo
   re-renderiza los marcados (el resto queda congelado en su textura). */
void PortraitsMarkVisible(const char *vrmName);
/* #14: encola VRMs de la escena; PortraitsUpdate carga uno por frame para
   repartir el coste (~0.6 s por VRM) en vez de clavar el juego al cambiar
   de hablante. */
void PortraitsPreload(const char *const *vrmNames, int count);
void PortraitsUpdate(float dt);
void PortraitsUnloadAll(void);

#endif
