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
void PortraitsSetAnimated(bool animated);
void PortraitsSetTalking(bool talking);
void PortraitsUpdate(float dt);
void PortraitsUnloadAll(void);

#endif
