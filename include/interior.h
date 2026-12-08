#ifndef INTERIOR_H
#define INTERIOR_H

#include "raylib.h"
#include "model.h"

/* E1 (FEEDBACK): interior simple parametrico (volante + salpicadero +
 * asientos, ~100 tris) para los coches cuyo GLB no trae meshes de
 * interior (9/16: evo9, sr_sz, sr_s8, sr_fn, sr_lk4, sr_y7, sr_3S,
 * sr_N1, sr_S1). Con el cristal translucido (fix_glass.py) el hueco se
 * ve atravesado: esto lo rellena sin tocar los GLB. Geometria en espacio
 * GLB (forward = -Z, igual que ModelDrawCarLights) derivada del bbox de
 * las mallas de carroceria; cacheada por dimensiones. */

/* true si el slot no tiene ningun mesh clasificado INTERIOR. */
bool InteriorFalta(const ModelSlot *slot);

/* Dibuja el interior parametrico si falta. LLAMAR DENTRO de la misma
 * transformacion que ModelDrawBody (mismo rlTranslatef): lo invoca
 * ModelDrawBody al final del bucle de mallas. */
void InteriorDrawMissing(const ModelSlot *slot);

#endif
