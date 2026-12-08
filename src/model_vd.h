#ifndef MODEL_VD_H
#define MODEL_VD_H

#include "raylib.h"

/* Carga nativa de coches VDrift (plan A, backlog B3): si junto al GLB
   existe assets/cars/vd/<id>/manifest.txt, construye el Modelo desde los
   .joe byte-exactos + texturas del manifest en vez del GLB. Devuelve false
   para que el llamador use el camino GLB habitual. */
bool ModelVdTryLoad(const char *glbPath, Model *out);

#endif
