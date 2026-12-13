/* Test: llantas de otro coche (ModelSetWheelFrom) — peticion admin
 * "ponerle las llantas del Evo al Celica". Verifica:
 *  1) montar ruedas del coche fuente cambia la geometria de las 4 esquinas
 *  2) restaurar (src 0 / wheelSet 0) devuelve la geometria original
 *  3) save roundtrip de wheelSrc (0 = originales)
 *  4) al recargar el slot, el save vuelve a montar las llantas del fuente
 */
#include "raylib.h"
#include "model.h"
#include "save.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

extern void SaveResetForTest(void);

static int WheelVerts(const ModelSlot *s)
{
    int v = 0;
    for (int k = 0; k < s->wheelCount && k < CAR_MAX_WHEEL_MESHES; k++)
        if (s->wheelM[k].meshes) v += s->wheelM[k].meshes[0].vertexCount;
    return v;
}

static int SlotVertSig(const ModelSlot *s)
{
    int sig = 0;
    for (int k = 0; k < s->wheelCount && k < CAR_MAX_WHEEL_MESHES; k++) {
        if (!s->wheelM[k].meshes) continue;
        const Mesh *m = &s->wheelM[k].meshes[0];
        for (int i = 0; i < m->vertexCount * 3; i += 3)
            sig += (int)((m->vertices[i] + m->vertices[i+1]
                          + m->vertices[i+2]) * 7.0f);
    }
    return sig;
}

static int Fail(const char *msg) { printf("FAIL %s\n", msg); return 1; }

int main(void)
{
    SetTraceLogLevel(LOG_NONE);
    InitWindow(320, 240, "wheelfrom_test");
    remove("build/save.ini");
    SaveInit();

    ModelSlot slots[MODEL_ARRAY_CAP] = { 0 };
    ModelInitSlots(slots);
    int dst = -1, src = -1;
    for (int i = 0; i < MODEL_COUNT; i++) {
        if (!ModelLoadSlot(slots, i)) continue;
        if (!slots[i].hasWheels) continue;
        if (dst < 0) dst = i;
        else if (src < 0) src = i;
    }
    if (dst < 0 || src < 0) return Fail("no hay 2 coches con ruedas");

    int vOrig = WheelVerts(&slots[dst]);
    int sOrig = SlotVertSig(&slots[dst]);
    int vSrc = WheelVerts(&slots[src]);
    if (vOrig <= 0 || vSrc <= 0) return Fail("sin ruedas");

    if (ModelSetWheelFrom(dst, src, 1) != 0) return Fail("montar llantas");
    if (WheelVerts(&slots[dst]) == vOrig && SlotVertSig(&slots[dst]) == sOrig)
        return Fail("la geometria no cambio al montar");

    if (ModelSetWheelFrom(dst, 0, 0) != 0) return Fail("restaurar originales");
    if (SlotVertSig(&slots[dst]) != sOrig) return Fail("no restaura original");

    const char *id = ModelPathOf(dst);
    SaveSetCarWheelFrom(id, src);
    if (SaveGetCarWheelFrom(id) != src) return Fail("save roundtrip");
    SaveSetCarWheelFrom(id, 0);
    if (SaveGetCarWheelFrom(id) != 0) return Fail("save 0 = originales");

    SaveSetCarWheelFrom(id, src);
    ModelUnloadSlot(slots, dst);
    if (!ModelLoadSlot(slots, dst)) return Fail("recarga");
    if (SlotVertSig(&slots[dst]) == sOrig)
        return Fail("recarga no reaplica llantas del save");

    /* 5) montaje con el coche fuente SIN cargar (queja del admin: en el
       juego solo esta cargado el coche actual; el recargado del juego
       fallaba en silencio). ModelLoadSlot debe cargar la fuente. */
    ModelUnloadSlot(slots, src);
    ModelUnloadSlot(slots, dst);
    if (!ModelLoadSlot(slots, dst)) return Fail("recarga sin fuente");
    if (SlotVertSig(&slots[dst]) == sOrig)
        return Fail("recarga sin fuente cargada no monta");

    printf("OK wheelfrom: dst=%s src=%s vOrig=%d vSrc=%d\n",
           ModelDisplayName(dst), ModelDisplayName(src), vOrig, vSrc);
    return 0;
}
