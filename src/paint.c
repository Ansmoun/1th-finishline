/* B1: pintura por region. Paleta unica compartida (garage + restore),
 * aplicacion via contrato B6 (ModelSetPaintRegion/ModelClearPaintRegion)
 * y restauracion en la ruta de carga del juego. Patron de referencia:
 * integracion de stub A5 (#25) igual que el fix B3 integro el stub de
 * rines (asignar estado -> API real con chequeo de fallo).
 *
 * Pintura INTELIGENTE (peticion del admin): el tinte global del material
 * tiñe TODA la textura (las lineas negras de contorno del Evo pierden el
 * tono, los interiores de 2 colores se van juntos). Ahora se repinta el
 * ALBEDO en CPU: solo los pixeles cercanos al tono dominante de la zona,
 * conservando el sombreado por pixel (ratio por canal) y protegiendo los
 * pixeles oscuros (contornos, sombras). Dos tonos por zona + rin. La
 * carroceria compone a traves del canvas de vinilos (base -> tono 1 ->
 * tono 2 -> capas -> GPU), asi pintura y pegatinas conviven. */
#include "paint.h"
#include "vinyl.h"
#include "save.h"
#include <stdio.h>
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
    if (idx <= 0 || idx >= PAINT_N) return WHITE;
    return kPaints[idx].c;
}

static unsigned char ChanScale(int to, int pixel, int fromDiv)
{
    int v = to * pixel / fromDiv;
    if (v < 0) v = 0;
    if (v > 255) v = 255;
    return (unsigned char)v;
}

/* Tonos dominantes del albedo: histograma 4x4x4 (RGB) sobre pixeles
   opacos; d1 = bin mayor, d2 = el siguiente suficientemente distinto y
   presente (>= 10% del conteo de d1) para coches de 2 colores. */
void PaintDominant(const Image *base, Color *d1, Color *d2)
{
    *d1 = (Color){ 0, 0, 0, 0 };
    *d2 = (Color){ 0, 0, 0, 0 };
    if (base == NULL || base->data == NULL) return;
    Image tmp = ImageCopy(*base);
    if (tmp.data == NULL) return;
    ImageFormat(&tmp, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    int bins[4096] = { 0 };
    int n = tmp.width * tmp.height;
    const unsigned char *p = (const unsigned char *)tmp.data;
    for (int i = 0; i < n; i++, p += 4) {
        if (p[3] < 100) continue;
        bins[((p[0] >> 4) << 8) | ((p[1] >> 4) << 4) | (p[2] >> 4)]++;
    }
    UnloadImage(tmp);
    int b1 = -1, c1 = 0, b2 = -1, c2 = 0;
    for (int i = 0; i < 4096; i++) {
        if (bins[i] > c1) { c2 = c1; b2 = b1; c1 = bins[i]; b1 = i; }
        else if (bins[i] > c2) { c2 = bins[i]; b2 = i; }
    }
    if (b1 < 0) return;
    *d1 = (Color){ (unsigned char)(((b1 >> 8) & 15) * 16 + 8),
                   (unsigned char)(((b1 >> 4) & 15) * 16 + 8),
                   (unsigned char)((b1 & 15) * 16 + 8), 255 };
    if (b2 < 0 || c2 * 10 < c1) return;
    Color cand = { (unsigned char)(((b2 >> 8) & 15) * 16 + 8),
                   (unsigned char)(((b2 >> 4) & 15) * 16 + 8),
                   (unsigned char)((b2 & 15) * 16 + 8), 255 };
    int dist = 0, d;
    d = cand.r - d1->r; if (d < 0) d = -d; if (d > dist) dist = d;
    d = cand.g - d1->g; if (d < 0) d = -d; if (d > dist) dist = d;
    d = cand.b - d1->b; if (d < 0) d = -d; if (d > dist) dist = d;
    if (dist > 60) *d2 = cand;
}

/* Repinta en canvas SOLO los pixeles de base cercanos a 'from' (distancia
   de canal maximo < thresh) y con brillo no muy por debajo del tono base
   (protege contornos oscuros y sombras). Sombreado: ratio por canal
   out = to * pixel/from. from.a == 0 significa "sin tono detectado". */
void PaintRecolorImage(Image *canvas, const Image *base, Color from,
                       Color to, float thresh)
{
    if (canvas == NULL || canvas->data == NULL) return;
    if (base == NULL || base->data == NULL || from.a == 0) return;
    if (canvas->format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8)
        ImageFormat(canvas, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    if (base->width != canvas->width || base->height != canvas->height) return;
    Image btmp = ImageCopy(*base);
    if (btmp.data == NULL) return;
    ImageFormat(&btmp, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);

    int n = canvas->width * canvas->height;
    unsigned char *cd = (unsigned char *)canvas->data;
    const unsigned char *bd = (const unsigned char *)btmp.data;
    int fromMax = from.r;
    if (from.g > fromMax) fromMax = from.g;
    if (from.b > fromMax) fromMax = from.b;
    int darkCut = (int)(0.34f * (float)fromMax);
    for (int i = 0; i < n; i++) {
        const unsigned char *b = bd + i * 4;
        if (b[3] < 100) continue;
        int mx = b[0];
        if (b[1] > mx) mx = b[1];
        if (b[2] > mx) mx = b[2];
        if (mx < darkCut) continue;
        int dr = b[0] - from.r; if (dr < 0) dr = -dr;
        int dg = b[1] - from.g; if (dg < 0) dg = -dg;
        int db = b[2] - from.b; if (db < 0) db = -db;
        int dist = dr;
        if (dg > dist) dist = dg;
        if (db > dist) dist = db;
        if (dist > (int)thresh) continue;
        unsigned char *c = cd + i * 4;
        c[0] = ChanScale(to.r, b[0], from.r < 24 ? 24 : from.r);
        c[1] = ChanScale(to.g, b[1], from.g < 24 ? 24 : from.g);
        c[2] = ChanScale(to.b, b[2], from.b < 24 ? 24 : from.b);
    }
    UnloadImage(btmp);
}

void PaintApply(int carId, int region, int idx)
{
    if (idx <= 0) {
        ModelClearPaintRegion(carId, region);
        return;
    }
    ModelSetPaintRegion(carId, region, kPaints[idx].c);
}

/* ---- API de 2 tonos + rin (persistida en SaveSetCarPaint2) ----------- */

static void BodyApplyLoaded(int carId, int i1, int i2)
{
    ModelSlot *s = ModelSlotAt(carId);
    VinylState *v = ModelVinyl(carId);
    if (s == NULL || v == NULL || !s->loaded) return;
    v->paintIdx[0] = i1;
    v->paintIdx[1] = i2;
    if (i1 > 0 || i2 > 0) {
        /* La pintura inteligente vive en el albedo: el tinte global del
           material debe quedar neutro para no volver a teñirlo. */
        s->tint = WHITE;
        snprintf(s->tintName, sizeof(s->tintName), "pintura");
    } else {
        ModelApplySavedTint(s, ModelPathOf(carId));
    }
    VinylBake(v, &s->model);
}

void PaintBodySet(int carId, int which, int idx)
{
    if (carId < 0 || carId >= MODEL_COUNT || which < 0 || which > 1) return;
    if (idx < 0 || idx >= PAINT_N) idx = 0;
    const char *carIdStr = ModelPathOf(carId);
    SaveSetCarPaint(carIdStr, 0, which == 0 ? idx : SaveGetCarPaint(carIdStr, 0));
    SaveSetCarPaint2(carIdStr, 0, which == 1 ? idx : SaveGetCarPaint2(carIdStr, 0));
    BodyApplyLoaded(carId, SaveGetCarPaint(carIdStr, 0),
                    SaveGetCarPaint2(carIdStr, 0));
}

void PaintInteriorSet(int carId, int which, int idx)
{
    if (carId < 0 || carId >= MODEL_COUNT || which < 0 || which > 1) return;
    if (idx < 0 || idx >= PAINT_N) idx = 0;
    const char *carIdStr = ModelPathOf(carId);
    SaveSetCarPaint(carIdStr, 1, which == 0 ? idx : SaveGetCarPaint(carIdStr, 1));
    SaveSetCarPaint2(carIdStr, 1, which == 1 ? idx : SaveGetCarPaint2(carIdStr, 1));
    ModelSlot *s = ModelSlotAt(carId);
    if (s == NULL || !s->loaded) return;
    s->paintIntIdx[0] = SaveGetCarPaint(carIdStr, 1);
    s->paintIntIdx[1] = SaveGetCarPaint2(carIdStr, 1);
    ModelBakeInteriorRepaint(s, s->paintIntIdx[0], s->paintIntIdx[1]);
}

void PaintWheelsSet(int carId, int idx)
{
    if (carId < 0 || carId >= MODEL_COUNT) return;
    if (idx < 0 || idx >= PAINT_N) idx = 0;
    const char *carIdStr = ModelPathOf(carId);
    SaveSetCarPaint2(carIdStr, 2, idx);
    ModelSlot *s = ModelSlotAt(carId);
    if (s == NULL || !s->loaded) return;
    s->paintWhIdx = idx;
    ModelBakeWheelRepaint(s, idx);
}

int PaintBodyGet(int carId, int which)
{
    if (carId < 0 || carId >= MODEL_COUNT) return 0;
    const char *id = ModelPathOf(carId);
    return which == 0 ? SaveGetCarPaint(id, 0) : SaveGetCarPaint2(id, 0);
}

int PaintInteriorGet(int carId, int which)
{
    if (carId < 0 || carId >= MODEL_COUNT) return 0;
    const char *id = ModelPathOf(carId);
    return which == 0 ? SaveGetCarPaint(id, 1) : SaveGetCarPaint2(id, 1);
}

int PaintWheelsGet(int carId)
{
    if (carId < 0 || carId >= MODEL_COUNT) return 0;
    return SaveGetCarPaint2(ModelPathOf(carId), 2);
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
    /* Carroceria: tono 1 del save (compatibilidad con el tinte global
       antiguo, ahora interpretado como repintado inteligente) + tono 2. */
    slot->vinyl.paintIdx[0] = SaveGetCarPaint(carId, 0);
    slot->vinyl.paintIdx[1] = SaveGetCarPaint2(carId, 0);
    if (slot->vinyl.paintIdx[0] > 0 || slot->vinyl.paintIdx[1] > 0) {
        slot->tint = WHITE;
        snprintf(slot->tintName, sizeof(slot->tintName), "pintura");
    }
    slot->paintIntIdx[0] = SaveGetCarPaint(carId, 1);
    slot->paintIntIdx[1] = SaveGetCarPaint2(carId, 1);
    if (slot->paintIntIdx[0] > 0 || slot->paintIntIdx[1] > 0)
        ModelBakeInteriorRepaint(slot, slot->paintIntIdx[0], slot->paintIntIdx[1]);
    else {
        slot->regionTouched[MODEL_REGION_INTERIOR] = false;
        slot->regionCol[MODEL_REGION_INTERIOR] = WHITE;
    }
    slot->paintWhIdx = SaveGetCarPaint2(carId, 2);
    if (slot->paintWhIdx > 0)
        ModelBakeWheelRepaint(slot, slot->paintWhIdx);
}
