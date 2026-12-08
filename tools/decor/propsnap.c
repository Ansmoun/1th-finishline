/* propsnap: renderiza vistas de un GLB/gltf de decoracion para evaluacion
   visual de candidatos de assets, sin descargar nada al juego.
   Difiere de carsnap en que ademas compensa el intercambio de canales R/B
   del renderer software RLSW (docs/TECNICAS.md §3) para que las capturas
   muestren los colores reales del asset.
   usage: propsnap <model.gltf|model.glb> <outdir> <name> */
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    if (argc < 4) { printf("uso: propsnap <glb|gltf> <outdir> <name>\n"); return 1; }
    SetTraceLogLevel(LOG_ERROR);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(880, 495, "propsnap");
    Model m = LoadModel(argv[1]);
    BoundingBox bb = GetModelBoundingBox(m);
    Vector3 ctr = { (bb.min.x + bb.max.x) * 0.5f, (bb.min.y + bb.max.y) * 0.5f,
                    (bb.min.z + bb.max.z) * 0.5f };
    float len = bb.max.x - bb.min.x;
    if (bb.max.z - bb.min.z > len) len = bb.max.z - bb.min.z;
    if (bb.max.y - bb.min.y > len) len = bb.max.y - bb.min.y;
    float d = len * 1.6f + 0.8f;

    const char *views[3] = { "front34", "front", "side" };
    Vector3 dirs[3] = {
        {  0.75f, 0.62f,  1.0f },
        {  0.0f,  0.45f,  1.0f },
        {  1.0f,  0.35f,  0.0f },
    };
    for (int v = 0; v < 3; v++) {
        Camera3D cam = { 0 };
        cam.fovy = 40.0f;
        cam.projection = CAMERA_PERSPECTIVE;
        cam.up = (Vector3){ 0, 1, 0 };
        cam.target = ctr;
        cam.position = (Vector3){
            ctr.x + dirs[v].x * d,
            bb.min.y + dirs[v].y * d,
            ctr.z + dirs[v].z * d,
        };
        BeginDrawing();
        ClearBackground((Color){ 92, 122, 92, 255 });
        BeginMode3D(cam);
        DrawGrid(32, 1.0f);
        DrawModel(m, (Vector3){ 0, -bb.min.y, 0 }, 1.0f, WHITE);
        EndMode3D();
        EndDrawing();
        char path[1024];
        snprintf(path, sizeof path, "%s/%s_%s.png", argv[2], argv[3], views[v]);
        TakeScreenshot(path);
        Image shot = LoadImage(path);
        if (shot.data != 0) {
            ImageFlipVertical(&shot);
            /* RLSW intercambia R y B: los re-intercambiamos para devolver los
               colores reales (solo afecta a la captura, no al asset). */
            if (shot.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                unsigned char *px = (unsigned char *)shot.data;
                for (int i = 0; i < shot.width * shot.height; i++) {
                    unsigned char t = px[i * 4 + 0];
                    px[i * 4 + 0] = px[i * 4 + 2];
                    px[i * 4 + 2] = t;
                }
            }
            ExportImage(shot, path);
            UnloadImage(shot);
        }
    }
    UnloadModel(m);
    CloseWindow();
    printf("OK %s\n", argv[3]);
    return 0;
}
