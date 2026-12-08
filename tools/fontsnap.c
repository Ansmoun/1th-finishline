/* fontsnap: lamina de la jerarquia tipografica propuesta (U1).
   usage: fontsnap <out.png> */
#include "raylib.h"
#include "ui_core.h"
#include <stdio.h>

typedef struct {
    const char *rol;
    const char *ejemplo;
    int size;
    Color col;
} Row;

int main(int argc, char **argv)
{
    const char *out = (argc > 1) ? argv[1] : "fontsnap.png";
    InitWindow(960, 540, "fontsnap");
    BeginDrawing();
    ClearBackground((Color){ 12, 12, 18, 255 });
    UIDrawMenuBackground();

    DrawRectangle(30, 30, 900, 480, Fade(BLACK, 0.65f));
    DrawRectangleLines(30, 30, 900, 480, RED);

    static const Row rows[] = {
        { "DISPLAY (titulos de pantalla)", "TOUGE NOCTURNO", 44, RED },
        { "SUBTITULO (estado/capitulo)",   "CAPITULO 2 - EL ASCENSO", 22, GOLD },
        { "MENU (opciones de lista)",      "CARRERA RAPIDA", 26, RAYWHITE },
        { "HUD NUMEROS (velocimetro)",     "187 km/h", 34, RAYWHITE },
        { "HUD ETIQUETAS (magnitudes)",    "km/h  RPM  G-G", 18, LIGHTGRAY },
        { "CUERPO (dialogos/fichas)",      "El motor respira frio bajo la lluvia.", 20, RAYWHITE },
        { "MICRO (moneda/record)",         "$ 12,400   1'23\"456", 16, GREEN },
    };
    int y = 60;
    for (int i = 0; i < 7; i++) {
        UIText(rows[i].rol, 60, y, 14, GRAY);
        UIText(rows[i].ejemplo, 60, y + 18, rows[i].size, rows[i].col);
        y += 18 + rows[i].size + 14;
    }
    UIText("Jerarquia U1 (fuente actual Rajdhani-Bold; candidatos en docs/U1-TIPOGRAFIA-PROPUESTA.md)",
           60, 540 - 34, 14, GRAY);
    EndDrawing();
    TakeScreenshot(out);
    Image shot = LoadImage(out);
    ImageFlipVertical(&shot);
    ExportImage(shot, out);
    UnloadImage(shot);
    CloseWindow();
    printf("ok %s\n", out);
    return 0;
}
