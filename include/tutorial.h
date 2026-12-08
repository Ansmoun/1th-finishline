#ifndef TUTORIAL_H
#define TUTORIAL_H

#include "common.h"
#include <stdbool.h>

struct Car;

/* U9: onboarding en la primera carrera. Pasos guiados por condicion
   (acelerar, frenar, derrapar, nitro, pausa). Se marca como hecho en
   el save (opcion "tutorial_done"); T lo salta. */

bool TutorialActive(void);
void TutorialReset(void);
void TutorialUpdate(struct Car *car, float dt);
void TutorialDraw(void);

#endif
