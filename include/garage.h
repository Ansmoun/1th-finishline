#ifndef GARAGE_H
#define GARAGE_H

#include "common.h"
#include "model.h"
#include "car.h"

/*
 * U5: TALLER (garaje). Pestañas de rendimiento / carroceria / vinilos /
 * rines con compra usando el dinero del save. Las etapas de rendimiento
 * se aplican a la fisica via GarageApplyPerf cuando se compone el spec
 * del coche (ResetRace y el arranque de main).
 */

void UpdateGarageState(GameState *state, ModelSlot *slots, int *curSlot, float dt);
void DrawGarageScene(const ModelSlot *slots, int curSlot);
void DrawGarageOverlay(int curSlot, const ModelSlot *slots);
/* Verificacion headless: pestana/item iniciales desde el entorno. */
void GarageApplyDebugEnv(void);
/* Estado del preview 3D del rin (verificacion): estilo actual o -1 si no hay;
   gen = numero de cargas del modelo desde el arranque. */
int  GarageRimPreviewStyle(void);
int  GarageRimPreviewGen(void);
/* Pestana/item actuales (verificacion). */
int  GarageDebugTab(void);
int  GarageDebugItem(void);

/* Aplica al spec las etapas de rendimiento compradas para ese coche. */
void GarageApplyPerf(int carIndex, CarSpec *sp);
/* Etapa instalada de una categoria (0 = original). */
int  GaragePerfStage(int carIndex, int cat);
/* Accesores puros para tests: -1 si fuera de rango. */
int   GaragePerfPrecio(int cat, int etapa);
float GaragePerfMult(int cat, int etapa);
int   GarageWsetPrecio(int idx);
/* true si el jugador compro ese juego/rin para ese coche (save). */
bool  GarageWsetOwned(int carIndex, int idx);

/* Categorias de rendimiento (indices estables para save). */
enum {
    GAR_PERF_MOTOR = 0,
    GAR_PERF_NEUMATICOS,
    GAR_PERF_FRENOS,
    GAR_PERF_COUNT
};

#endif
