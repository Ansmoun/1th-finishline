/* carsnap3: test decisivo de orientacion (docs/HALLAZGO_UV_VFLIP.md #2A y #2B).
   Dibuja marcadores en posiciones de mundo conocidas y exporta el PNG crudo
   (SIN flip). El analisis numerico posterior decide:
     A) si el framebuffer guardado esta boca abajo, y
     B) si el muestreo de textura invierte V (gradiente generado por codigo).

   Marcadores (convencion del juego: frente = -Z):
     - esfera ROJA arriba:      ( 0.0, 2.00, 0.0)
     - esfera AZUL en el suelo: ( 0.0, 0.05, 0.0)
     - cilindro ROJO frente:    (-2.0, 0.10, -3.0)
     - cilindro AZUL cola:      (+2.0, 0.10, +3.0)
   Camara en (0, 2.0, 7.0) mirando a (0, 0.6, 0).

   Cuadro de gradiente en (-4, 1.0, 0), girado hacia la camara: textura
   generada por codigo con fila 0 = ROJO y ultima fila = AZUL (ExportImage de
   esa misma textura sale con fila 0 arriba). Si el cuadro renderizado muestra
   rojo arriba, el muestreo V es identidad respecto a la imagen exportada.

   usage: carsnap3 <out.png> <tex.png> */
#include "raylib.h"
#include "raymath.h"
#include <stdio.h>

int main(int argc, char **argv)
{
    if (argc < 3) { printf("uso: carsnap3 <out.png> <tex.png>\n"); return 1; }
    SetTraceLogLevel(LOG_ERROR);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(880, 495, "carsnap3");

    Image grad = GenImageColor(8, 64, (Color){ 205, 45, 45, 255 });
    Color *px = (Color *)grad.data;
    for (int y = 0; y < grad.height; y++) {
        unsigned char b = (unsigned char)((255 * y) / (grad.height - 1));
        unsigned char r = (unsigned char)(255 - b);
        for (int x = 0; x < grad.width; x++) {
            px[y * grad.width + x] = (Color){ r, 45, b, 255 };
        }
    }
    ExportImage(grad, argv[2]);
    Texture2D tex = LoadTextureFromImage(grad);
    UnloadImage(grad);

    Mesh quad = { 0 };
    quad.vertexCount = 4;
    quad.triangleCount = 2;
    quad.vertices = (float *)MemAlloc(4 * 3 * sizeof(float));
    quad.texcoords = (float *)MemAlloc(4 * 2 * sizeof(float));
    quad.indices = (unsigned short *)MemAlloc(6 * sizeof(unsigned short));
    float vs[12] = { -0.75f, -1.0f, 0.0f,  0.75f, -1.0f, 0.0f,
                      0.75f,  1.0f, 0.0f, -0.75f,  1.0f, 0.0f };
    float ts[8] = { 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f };
    unsigned short idx[6] = { 0, 1, 2, 0, 2, 3 };
    for (int i = 0; i < 12; i++) quad.vertices[i] = vs[i];
    for (int i = 0; i < 8; i++) quad.texcoords[i] = ts[i];
    for (int i = 0; i < 6; i++) quad.indices[i] = idx[i];
    UploadMesh(&quad, false);
    Material matQ = LoadMaterialDefault();
    SetMaterialTexture(&matQ, MATERIAL_MAP_ALBEDO, tex);

    Camera3D cam = { 0 };
    cam.fovy = 55.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    cam.position = (Vector3){ 0.0f, 2.0f, 7.0f };
    cam.target = (Vector3){ 0.0f, 0.6f, 0.0f };
    cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };

    BeginDrawing();
    ClearBackground((Color){ 30, 30, 30, 255 });
    BeginMode3D(cam);
    DrawGrid(20, 1.0f);
    DrawSphere((Vector3){ 0.0f, 2.0f, 0.0f }, 0.35f, (Color){ 205, 45, 45, 255 });
    DrawSphere((Vector3){ 0.0f, 0.05f, 0.0f }, 0.30f, (Color){ 45, 45, 205, 255 });
    DrawCylinder((Vector3){ -2.0f, 0.10f, -3.0f }, 0.15f, 0.15f, 0.9f, 12,
                 (Color){ 205, 45, 45, 255 });
    DrawCylinder((Vector3){ 2.0f, 0.10f, 3.0f }, 0.15f, 0.15f, 0.9f, 12,
                 (Color){ 45, 45, 205, 255 });
    DrawMesh(quad, matQ, MatrixTranslate(-4.0f, 1.0f, 0.0f));
    EndMode3D();
    EndDrawing();

    Image img = LoadImageFromScreen();
    if (img.data == 0) { printf("ERROR: LoadImageFromScreen fallo\n"); CloseWindow(); return 2; }
    ExportImage(img, argv[1]);
    UnloadImage(img);

    printf("carsnap3: exportado %s y %s (%dx%d)\n", argv[1], argv[2],
           GetScreenWidth(), GetScreenHeight());
    UnloadMaterial(matQ);
    UnloadMesh(quad);
    UnloadTexture(tex);
    CloseWindow();
    return 0;
}
