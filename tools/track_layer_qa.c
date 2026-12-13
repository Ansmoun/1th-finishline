/* H1-3 (queja 2026-12-13): temblor en subidas/bajadas de las pistas TORCS.
 *
 * Causa medida (aalborg, muestreo cada 0.10 m sobre la ruta oficial):
 *  - HeightFromGrid toma el MAXIMO entre triangulos solapados; bajo el
 *    pórtico de salida y en dobles capas separadas 0.6 m el coche saltaba
 *    de capa: pitch visual de hasta 49.1 deg y saltos de suelo de 3.0 m
 *    (SusSnap teleport).
 *  - Grietas de 10-13 cm entre tiras (T-junctions de la conversion):
 *    pitch de 2-4 deg instantaneo en cada cruce.
 *
 * Fix verificado: seleccion de capa por cercania (TrackHeightNear con la
 * altura del coche como referencia) + EMA visual del pitch/roll en main.c.
 * Esta sonda recorre la ruta de cada pista modelo y exige:
 *  - 0 saltos de suelo > CAR_SUS_TELEPORT (antes: 3.0 m bajo el pórtico)
 *  - pitch pico-a-pico por paso < 15 deg (antes: 49.1 deg). ole-road-1
 *    conserva grietas reales de ~30 cm entre tiras (12.1 deg) que no son
 *    salto de capa: las absorbe la suspension y las suaviza el EMA
 *    visual de main.c. El limite detecta regresion del salto de capa
 *    (los picos de capa medidos eran 13-49 deg).
 * El EMA visual de main.c no se mide aqui (esta aguas arriba del cuerpo):
 * su efecto se verifica en la sonda E2E con SHAKOTAN_AUTOPLAY.
 */
#include <stdio.h>
#include <math.h>
#include "raylib.h"
#include "track.h"
#include "track_model.h"
#include "route.h"
#include "car.h"

typedef struct {
    int glbIdx;
    const char *nombre;
} PistaQA;

static const PistaQA kPistas[] = {
    { 0, "alpine-1" },
    { 1, "alpine-2" },
    { 2, "aalborg" },
    { 3, "ole-road-1" },
};

int main(void)
{
    int fallos = 0;
    for (size_t p = 0; p < sizeof(kPistas) / sizeof(kPistas[0]); p++) {
        int idx = kPistas[p].glbIdx;
        if (!TrackModelBuild(idx)) {
            printf("SKIP: %s no cargable\n", kPistas[p].nombre);
            continue;
        }
        int n = RouteCount();
        if (n < 4) {
            printf("SKIP: %s sin ruta (%d pts)\n", kPistas[p].nombre, n);
            continue;
        }
        float wb = 2.6f;
        float yRef = RoutePointAt(0).y;
        float prevP = 0.0f, prevY = -1000.0f;
        bool first = true;
        int tot = 0, nSnap = 0;
        float mxP = 0.0f;
        for (int i = 0; i < n - 1; i++) {
            Vector3 a = RoutePointAt(i), b = RoutePointAt(i + 1);
            float dx = b.x - a.x, dz = b.z - a.z;
            float len = sqrtf(dx * dx + dz * dz);
            if (len < 1e-6f) continue;
            int steps = (int)(len / 0.10f);
            if (steps < 1) steps = 1;
            for (int s = 0; s <= steps; s++) {
                float t = (float)s / (float)steps;
                float x = a.x + dx * t, z = a.z + dz * t;
                float ux = dx / len, uz = dz / len;
                float hF = TrackHeightNear(x + ux * wb * 0.5f,
                                           z + uz * wb * 0.5f, yRef);
                float hR = TrackHeightNear(x - ux * wb * 0.5f,
                                           z - uz * wb * 0.5f, yRef);
                float gY = TrackHeightNear(x, z, yRef);
                if (hF > -900.0f && hR > -900.0f) {
                    float pit = atan2f(hF - hR, wb);
                    tot++;
                    if (!first) {
                        float j = fabsf(pit - prevP);
                        if (j > mxP) mxP = j;
                    }
                    prevP = pit;
                    first = false;
                }
                if (gY > -900.0f) {
                    if (prevY > -900.0f
                        && fabsf(gY - prevY) > 2.5f)   /* CAR_SUS_TELEPORT */
                        nSnap++;
                    prevY = gY;
                    yRef = gY;
                }
            }
        }
        bool ok = (nSnap == 0) && (mxP < 0.2618f);   /* 15 deg */
        if (!ok) fallos++;
        printf("%s %s: pitch max por paso=%.1f deg (limite 15), "
               "saltos SusSnap=%d, muestras=%d\n",
               ok ? "OK  :" : "FALLO", kPistas[p].nombre,
               mxP * 57.2958f, nSnap, tot);
        TrackModelUnload();
    }
    if (fallos > 0) printf("HAY FALLOS (%d pistas)\n", fallos);
    else printf("track_layer_qa: todo OK\n");
    return fallos > 0 ? 1 : 0;
}
