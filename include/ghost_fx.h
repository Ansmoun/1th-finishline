#ifndef GHOST_FX_H
#define GHOST_FX_H

#include "raylib.h"
#include "model.h"

/* Hito 4: ghost del record como SILUETA del coche que hizo la marca,
 * A COLOR, con alpha por PROXIMIDAD: cuanto mas cerca esta el jugador,
 * mas transparente (nunca estorba la conduccion). Modulo de ALFA.
 *
 * Cableado sin tocar territorio de BRAVO:
 *   - main.c (ALFA) llama GhostFxSetSlot al elegir coche y
 *     GhostFxSetPlayer cada frame de carrera.
 *   - track.c (BRAVO, parche sugerido de 3 lineas en ia-read/ENTREGA):
 *     en GhostDraw, sustituir el cuerpo generico de cubos por
 *     GhostFxDraw(pos, yaw). Sin el parche no hay doble ghost: el
 *     modulo no dibuja por su cuenta.
 * La curva de alpha esta en tools/ghost_fx_test.c (A/B medido). */

/* ModelSlot del coche jugador: la silueta usa su cuerpo y ruedas
 * (silueta del coche CORRECTO). NULL = fallback de cubos generico. */
void GhostFxSetSlot(const ModelSlot *s);
/* Posicion del jugador cada frame (para el alpha por proximidad). */
void GhostFxSetPlayer(Vector3 playerPos);
/* Color base de la silueta (el alpha lo pone la proximidad). */
void GhostFxSetColor(Color c);

/* Curva de alpha por distancia (m, solo XZ): 0 a menos de
 * GHOST_FX_NEAR, sube lineal hasta GHOST_FX_MAX en GHOST_FX_FAR y se
 * queda ahi. Cerca = invisible (no estorba), lejos = guia visible. */
float GhostFxAlpha(float dist);

/* Dibuja la silueta en pos/yaw con el alpha de proximidad aplicado.
 * No dibuja nada si el alpha da 0 (jugador encima del ghost). */
void GhostFxDraw(Vector3 pos, float yaw);

#define GHOST_FX_NEAR  6.0f     /* m: a menos de esto, invisible      */
#define GHOST_FX_FAR   40.0f    /* m: a partir de esto, alpha maximo  */
#define GHOST_FX_MAX   160.0f   /* alpha maximo (de 255)              */

#endif
