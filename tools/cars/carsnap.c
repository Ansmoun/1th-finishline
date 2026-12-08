/* carsnap: renders GLB car views in game convention (forward = -Z) with a
   green ground arrow pointing to -Z, for visual orientation verification.
   usage: carsnap <model.glb> <outdir> <name> */
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>

static void Snap(Model m, BoundingBox bb, Vector3 ctr, float len,
                 Vector3 campos, const char *out, int label)
{
    Camera3D cam = { 0 };
    cam.fovy = 38.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    cam.position = campos;
    cam.target = ctr;
    cam.up = (Vector3){ 0, 1, 0 };
    BeginDrawing();
    ClearBackground((Color){ 68, 100, 68, 255 });
    BeginMode3D(cam);
    /* rejilla a la altura del suelo del modelo: se dibuja el modelo desplazado
       -bb.min.y para que las ruedas se apoyen en la rejilla (y=0) y no flote */
    DrawGrid(24, 1.0f);
    Vector3 az = { ctr.x, 0.02f, ctr.z - len * 0.85f };
    DrawCylinder((Vector3){ az.x, az.y + 0.03f, az.z + 0.6f }, 0.05f, 0.05f, 1.2f, 10, GREEN);
    DrawCylinderEx((Vector3){ az.x, az.y + 0.03f, az.z + 0.75f },
                   (Vector3){ az.x, az.y + 0.03f, az.z + 0.15f }, 0.22f, 0.0f, 12, GREEN);
    DrawModel(m, (Vector3){ 0, -bb.min.y, 0 }, 1.0f, WHITE);
    EndMode3D();
    const char *names[3] = {
        "VISTA FRONTAL (camara en -Z, flecha = frente)",
        "VISTA TRASERA (camara en +Z)",
        "VISTA 3/4",
    };
    DrawText(names[label], 12, 10, 20, RAYWHITE);
    EndDrawing();
    TakeScreenshot(out);
    /* RLSW (renderer software del sandbox) guarda el framebuffer invertido
       verticalmente; en GPU real esto no ocurre. Corregimos al vuelo para que
       las verificaciones visuales del sandbox no salgan boca abajo. */
    Image shot = LoadImage(out);
    if (shot.data != 0) {
        ImageFlipVertical(&shot);
        ExportImage(shot, out);
        UnloadImage(shot);
    }
}

int main(int argc, char **argv)
{
    if (argc < 4) { printf("uso: carsnap <glb> <outdir> <name>\n"); return 1; }
    SetTraceLogLevel(LOG_ERROR);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(880, 495, "carsnap");
    Model m = LoadModel(argv[1]);
    BoundingBox bb = GetModelBoundingBox(m);
    Vector3 ctr = { (bb.min.x + bb.max.x) * 0.5f, (bb.min.y + bb.max.y) * 0.5f, (bb.min.z + bb.max.z) * 0.5f };
    float len = bb.max.x - bb.min.x;
    if (bb.max.z - bb.min.z > len) len = bb.max.z - bb.min.z;
    float d = len * 1.75f + 1.5f;
    char path[1024];
    const char *dir = argv[2], *name = argv[3];

    snprintf(path, sizeof(path), "%s/%s_front.png", dir, name);
    Snap(m, bb, ctr, len, (Vector3){ ctr.x, ctr.y + d * 0.35f, ctr.z - d }, path, 0);

    snprintf(path, sizeof(path), "%s/%s_rear.png", dir, name);
    Snap(m, bb, ctr, len, (Vector3){ ctr.x, ctr.y + d * 0.35f, ctr.z + d }, path, 1);

    snprintf(path, sizeof(path), "%s/%s_34.png", dir, name);
    Snap(m, bb, ctr, len, (Vector3){ ctr.x - d * 0.75f, ctr.y + d * 0.4f, ctr.z - d * 0.75f }, path, 2);

    printf("%s: bb=[%.2f %.2f %.2f][%.2f %.2f %.2f] meshes=%d\n",
           name, bb.min.x, bb.min.y, bb.min.z, bb.max.x, bb.max.y, bb.max.z, m.meshCount);
    UnloadModel(m);
    CloseWindow();
    return 0;
}
