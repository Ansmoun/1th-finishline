/* Sonda de flota del sistema de vinilos (queja admin 2026-12-12:
   "el sistema de vinilos esta roto"). Por cada coche de la flota:
   1. VinylEnsureBase encuentra material de carroceria (bodyMeshHint
      primero; fallback heuristico);
   2. hornear 1 capa cambia el canvas respecto al base (>0 px);
   3. la textura del albedo queda distinta a la original (upload real);
   4. multi-capa (2 capas) hornea sin degenerar;
   5. VinylClearLayers + bake restauran el base exacto (memcmp).
   Salida: "RESUMEN: ok=N fallos=M coches=K" + exit 0 si M==0. */
#include "raylib.h"
#include "model.h"
#include "vinyl.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

static int CountDiff(const Image *a, const Image *b)
{
    if (a->data == NULL || b->data == NULL) return -1;
    if (a->width != b->width || a->height != b->height) return -2;
    if (a->format == b->format) {
        int n = GetPixelDataSize(a->width, a->height, a->format);
        unsigned char *pa = (unsigned char *)a->data;
        unsigned char *pb = (unsigned char *)b->data;
        int diff = 0;
        for (int i = 0; i < n; i++)
            if (pa[i] != pb[i]) diff++;
        return diff;
    }
    /* formatos distintos (base solido RGBA vs readback RGB): normalizar */
    Image ca = ImageCopy(*a), cb = ImageCopy(*b);
    ImageFormat(&ca, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    ImageFormat(&cb, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    int n = GetPixelDataSize(ca.width, ca.height, ca.format);
    unsigned char *pa = (unsigned char *)ca.data;
    unsigned char *pb = (unsigned char *)cb.data;
    int diff = 0;
    for (int i = 0; i < n; i++)
        if (pa[i] != pb[i]) diff++;
    UnloadImage(ca);
    UnloadImage(cb);
    return diff;
}

int main(int argc, char **argv)
{
    SetTraceLogLevel(LOG_ERROR);
    /* RLSW (render por software) agota su heap de texturas si se cargan
       todos los GLB en un mismo proceso y el readback devuelve basura
       (fallos falsos de subida/restauracion verificados: el mismo coche
       pasa siempre en proceso propio). Modo sin args: un hijo por bloque
       de BLOQUE coches; el codigo de salida de cada hijo son sus fallos. */
    if (argc == 1) {
        const int BLOQUE = 1;
        int total = 0;
        for (int c0 = 0; c0 < MODEL_COUNT; c0 += BLOQUE) {
            pid_t p = fork();
            if (p == 0) {
                char *hijos[BLOQUE + 2];
                hijos[0] = (char *)"vinyl_fleet_test";
                int n = 1;
                for (int k = c0; k < c0 + BLOQUE && k < MODEL_COUNT; k++) {
                    char *s = malloc(8);
                    snprintf(s, 8, "%d", k);
                    hijos[n++] = s;
                }
                hijos[n] = NULL;
                execv("/proc/self/exe", hijos);
                _exit(127);
            }
            int st = 0;
            waitpid(p, &st, 0);
            if (WIFEXITED(st)) total += WEXITSTATUS(st);
            else total++;
        }
        printf("RESUMEN: ok=%d fallos=%d coches=%d\n",
               MODEL_COUNT - total, total, MODEL_COUNT);
        return total != 0;
    }
    InitWindow(320, 240, "vinyl_fleet_test");
    if (!VinylScan()) {
        printf("RESUMEN: ok=0 fallos=1 coches=0 (sin catalogo de vinilos)\n");
        return 1;
    }
    ModelSlot *slots = calloc(MODEL_COUNT, sizeof(ModelSlot));
    ModelInitSlots(slots);

    /* Sin args: toda la flota en un proceso. Con args: indices concretos
       (un coche por proceso evita el agotamiento de texturas de RLSW con
       los 40 modelos cargados a la vez). */
    bool solo[MODEL_COUNT] = { false };
    bool filtrado = argc > 1;
    for (int a = 1; a < argc; a++) {
        int k = atoi(argv[a]);
        if (k >= 0 && k < MODEL_COUNT) solo[k] = true;
    }

    int ok = 0, fallos = 0, coches = 0;
    for (int i = 0; i < MODEL_COUNT; i++) {
        if (filtrado && !solo[i]) continue;
        ModelSlot *sl = &slots[i];
        if (!ModelTryLoadRel(ModelPathOf(i), &sl->model)) {
            printf("%s: FAIL carga\n", ModelPathOf(i));
            fallos++;
            continue;
        }
        snprintf(sl->path, sizeof(sl->path), "%s", ModelPathOf(i));
        sl->loaded = true;
        ModelSplitWheels(sl);
        coches++;

        VinylState *v = &sl->vinyl;
        VinylInit(v);
        v->bodyMeshHint = ModelBodyMeshNamed(ModelPathOf(i), &sl->model);
        if (!VinylEnsureBase(v, &sl->model)) {
            printf("%s: FAIL sin material base para vinilo\n", ModelPathOf(i));
            fallos++;
            continue;
        }
        Image baseRef = ImageCopy(v->base);

        VinylAddLayer(v, 0);
        VinylBake(v, &sl->model);
        int d1 = CountDiff(&v->canvas, &baseRef);
        if (d1 <= 0) {
            printf("%s: FAIL capa 1 sin cambio (diff=%d)\n", ModelPathOf(i), d1);
            fallos++;
        }
        Texture2D *tex = &sl->model.materials[v->bodyMat]
                              .maps[MATERIAL_MAP_ALBEDO].texture;
        Image rb = LoadImageFromTexture(*tex);
        int d2 = CountDiff(&rb, &baseRef);
        if (rb.data != NULL) UnloadImage(rb);
        if (d2 <= 0) {
            printf("%s: FAIL textura sin subir (diff=%d)\n", ModelPathOf(i), d2);
            fallos++;
        }

        VinylAddLayer(v, 1 % VinylCount());
        VinylBake(v, &sl->model);
        int d3 = CountDiff(&v->canvas, &baseRef);
        if (d3 <= 0) {
            printf("%s: FAIL capa 2 sin cambio (diff=%d)\n", ModelPathOf(i), d3);
            fallos++;
        }

        VinylClearLayers(v);
        VinylBake(v, &sl->model);
        /* restauracion: lo visible es la textura del albedo; el canvas se
           descarga con 0 capas (leerlo seria leer memoria liberada) */
        Texture2D *tex2 = &sl->model.materials[v->bodyMat]
                              .maps[MATERIAL_MAP_ALBEDO].texture;
        Image rrb = LoadImageFromTexture(*tex2);
        int d4 = CountDiff(&rrb, &baseRef);
        if (rrb.data != NULL) UnloadImage(rrb);
        if (d4 != 0) {
            printf("%s: FAIL restauracion (diff=%d)\n", ModelPathOf(i), d4);
            fallos++;
        }
        if (d1 > 0 && d2 > 0 && d3 > 0 && d4 == 0) ok++;
        VinylUnload(v);
        UnloadImage(baseRef);
        /* liberar el modelo: con 120 GLB cargados a la vez RLSW agota las
           texturas y el readback devuelve basura (fallos falsos) */
        ModelUnloadSlot(slots, i);
        printf("%s: capas diff 1=%d tex=%d 2=%d restore=%d\n",
               ModelPathOf(i), d1, d2, d3, d4);
    }
    printf("RESUMEN: ok=%d fallos=%d coches=%d\n", ok, fallos, coches);
    return fallos != 0;
}
