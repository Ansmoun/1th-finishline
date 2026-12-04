#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/*
 * Genera la miniatura de una pista (vista perseguidor en el punto de
 * salida) y un mapa superior con marcador rojo en la salida, para
 * verificar que el spawn cae sobre el asfalto.
 * Uso: trackthumb <pista.glb> <salida_thumb.png> <mapa.png> <sx> <sz> <yawDeg>
 */
int main(int argc, char **argv)
{
    if (argc < 8) { printf("uso: trackthumb glb thumb.png mapa.png sx sy sz yaw\n"); return 1; }
    float sx = (float)atof(argv[4]);
    float sy = (float)atof(argv[5]);
    float sz = (float)atof(argv[6]);
    float yaw = (float)atof(argv[7]) * DEG2RAD;

    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIDDEN);
    InitWindow(800, 500, "trackthumb");
    Model m = LoadModel(argv[1]);
    BoundingBox bb = GetModelBoundingBox(m);

    float groundY = sy;
    Vector3 spawn = { sx, groundY + 0.5f, sz };

    Vector3 fwd = { -sinf(yaw), 0.0f, -cosf(yaw) };

    BeginDrawing();
    ClearBackground((Color){ 92, 148, 92, 255 });
    Camera3D cam = { 0 };
    cam.up = (Vector3){ 0, 1, 0 };
    cam.fovy = 55.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    cam.position = (Vector3){ spawn.x - fwd.x * 14.0f, spawn.y + 6.0f, spawn.z - fwd.z * 14.0f };
    cam.target = (Vector3){ spawn.x + fwd.x * 20.0f, spawn.y + 1.0f, spawn.z + fwd.z * 20.0f };
    BeginMode3D(cam);
    DrawModel(m, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
    EndMode3D();
    EndDrawing();
    TakeScreenshot(argv[2]);

    BeginDrawing();
    ClearBackground(BLACK);
    float dx = bb.max.x - bb.min.x;
    float dz = bb.max.z - bb.min.z;
    float len = dx > dz ? dx : dz;
    cam.position = (Vector3){ bb.min.x + dx * 0.5f + 0.01f, bb.max.y + len * 1.05f + 5.0f,
                              bb.min.z + dz * 0.5f + 0.01f };
    cam.target = (Vector3){ bb.min.x + dx * 0.5f, groundY, bb.min.z + dz * 0.5f };
    cam.projection = CAMERA_ORTHOGRAPHIC;
    cam.fovy = len * 1.02f;
    BeginMode3D(cam);
    DrawModel(m, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
    DrawCube((Vector3){ spawn.x, spawn.y + 2.0f, spawn.z }, 3.0f, 5.0f, 3.0f, RED);
    EndMode3D();
    EndDrawing();
    TakeScreenshot(argv[3]);

    char zoomPath[1024];
    snprintf(zoomPath, sizeof(zoomPath), "%s", argv[3]);
    char *dot = strrchr(zoomPath, '.');
    if (dot) *dot = 0;
    strcat(zoomPath, "_zoom.png");

    BeginDrawing();
    ClearBackground(BLACK);
    cam.position = (Vector3){ spawn.x + 0.01f, spawn.y + 220.0f, spawn.z + 0.01f };
    cam.target = (Vector3){ spawn.x, spawn.y, spawn.z };
    cam.projection = CAMERA_ORTHOGRAPHIC;
    cam.fovy = 240.0f;
    BeginMode3D(cam);
    DrawModel(m, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
    DrawCube((Vector3){ spawn.x, spawn.y + 3.0f, spawn.z }, 20.0f, 8.0f, 20.0f, RED);
    EndMode3D();
    EndDrawing();
    TakeScreenshot(zoomPath);

    printf("bb min %.1f %.1f %.1f max %.1f %.1f %.1f meshes=%d\n",
           bb.min.x, bb.min.y, bb.min.z, bb.max.x, bb.max.y, bb.max.z, m.meshCount);
    UnloadModel(m);
    CloseWindow();
    return 0;
}
