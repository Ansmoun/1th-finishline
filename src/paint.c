/* B1: pintura por region. Paleta unica compartida (garage + restore),
 * aplicacion via contrato B6 (ModelSetPaintRegion/ModelClearPaintRegion)
 * y restauracion en la ruta de carga del juego. Patron de referencia:
 * integracion de stub A5 (#25) igual que el fix B3 integro el stub de
 * rines (asignar estado -> API real con chequeo de fallo). */
#include "paint.h"
#include "save.h"
#include <string.h>

typedef struct {
    const char *nombre;
    Color c;
} PaintOpt;

static const PaintOpt kPaints[] = {
    { "original",           { 0, 0, 0, 0 } },
    { "rojo carrera",       { 200, 30, 40, 255 } },
    { "naranja atardecer",  { 235, 120, 30, 255 } },
    { "amarillo taxi",      { 240, 200, 40, 255 } },
    { "verde lima",         { 120, 200, 60, 255 } },
    { "cian neon",          { 60, 200, 220, 255 } },
    { "azul medianoche",    { 40, 70, 160, 255 } },
    { "violeta",            { 130, 70, 190, 255 } },
    { "rosa fucsia",        { 220, 70, 150, 255 } },
    { "blanco perla",       { 235, 235, 235, 255 } },
    { "gris nardo",         { 130, 135, 140, 255 } },
    { "negro onix",         { 25, 25, 28, 255 } },
};
#define PAINT_N ((int)(sizeof(kPaints) / sizeof(kPaints[0])))

int PaintCount(void)
{
    return PAINT_N;
}

const char *PaintName(int idx)
{
    if (idx < 0 || idx >= PAINT_N) return "?";
    return kPaints[idx].nombre;
}

Color PaintColor(int idx)
{
    if (idx < 0 || idx >= PAINT_N) return WHITE;
    return kPaints[idx].c;
}

void PaintApply(int carId, int region, int idx)
{
    if (idx <= 0) {
        ModelClearPaintRegion(carId, region);
        return;
    }
    ModelSetPaintRegion(carId, region, kPaints[idx].c);
}

void PaintRestoreSlot(ModelSlot *slot, const char *carId)
{
    if (slot == NULL || !slot->loaded || carId == NULL || carId[0] == '\0')
        return;
    int carIdIdx = -1;
    for (int i = 0; i < MODEL_COUNT; i++) {
        const char *p = ModelPathOf(i);
        if (p != NULL && strcmp(p, carId) == 0) {
            carIdIdx = i;
            break;
        }
    }
    if (carIdIdx < 0) return;
    for (int r = 0; r <= 1; r++) {
        int idx = SaveGetCarPaint(carId, r);
        if (idx > 0) PaintApply(carIdIdx, r, idx);
    }
}
