#ifndef PORTRAIT_H
#define PORTRAIT_H

#include "raylib.h"
#include <stdbool.h>

/* M4: retratos de personajes para el sistema de dialogos. Renderiza un
   .vrm (gzip-aware, sin modificar el asset de main) a una RenderTexture
   una vez y la cachea por archivo. Pose de bind del modelo (A-pose de
   VRoid); la version animada con idle queda como deuda documentada. */

bool LoadPortraitVrm(const char *vrmName, RenderTexture *out);
void PortraitsUnloadAll(void);

#endif
