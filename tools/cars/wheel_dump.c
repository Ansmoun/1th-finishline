/* wheel_dump - vuelca los centros de rueda que calcula el motor
 * (ModelSplitWheels, misma heuristica que usa para los rines) de un GLB,
 * para generar anclajes.json coherentes con lo que el juego dibuja.
 * Uso: gcc (ver wheeltest.c) -o build/wheel_dump; ./build/wheel_dump <glb>
 * Salida: una linea por rueda "W cx cy cz front" en frame del motor
 * (x=ancho, y=arriba, z=largo morro -Z) + "END count=<n>". */
#include "raylib.h"
#include "model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    if (argc < 2) { printf("uso: wheel_dump <glb>\n"); return 1; }
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(64, 64, "wheel_dump");
    ModelSlot *slots = calloc(MODEL_COUNT, sizeof(ModelSlot));
    ModelInitSlots(slots);
    ModelSlot *sl = &slots[0];
    if (!ModelTryLoadRel(argv[1], &sl->model)) {
        printf("FAIL carga %s\n", argv[1]);
        return 1;
    }
    sl->loaded = true;
    if (!ModelSplitWheels(sl) || sl->wheelCount == 0) {
        printf("END count=0\n");
        return 0;
    }
    for (int k = 0; k < sl->wheelCount; k++) {
        Vector3 c = sl->wheelCtr[k];
        printf("W %.4f %.4f %.4f %d\n", c.x, c.y, c.z, sl->wheelFront[k] ? 1 : 0);
    }
    printf("END count=%d\n", sl->wheelCount);
    return 0;
}
