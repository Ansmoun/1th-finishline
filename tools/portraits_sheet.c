/* portraits_sheet: captura UN retrato VRM a PNG para la hoja de contactos
   del elenco (P4). Un proceso por VRM: el renderer software (PLATFORM_MEMORY)
   agota el pool de 128 slots de textura tras ~2 modelos (RLSW no recicla los
   slots de UnloadModel), y a partir del 3er VRM los retratos salen sin
   textura. En escritorio (GL real) no aplica.
   usage: portraits_sheet <id-vrm> <out.png> */
#include "raylib.h"
#include "portrait.h"
#include <stdio.h>

int main(int argc, char **argv)
{
    if (argc < 3) {
        printf("usage: portraits_sheet <id-vrm> <out.png>\n");
        return 1;
    }
    InitWindow(480, 480, "portraits_sheet");
    RenderTexture pr;
    if (!LoadPortraitVrm(argv[1], &pr)) {
        printf("FALLO %s\n", argv[1]);
        CloseWindow();
        return 1;
    }
    BeginDrawing();
    ClearBackground((Color){ 24, 24, 34, 255 });
    DrawTextureRec(pr.texture,
                   (Rectangle){ 0, 0, (float)pr.texture.width,
                                -(float)pr.texture.height },
                   (Vector2){ 0, 0 }, WHITE);
    EndDrawing();
    TakeScreenshot(argv[2]);
    Image shot = LoadImage(argv[2]);
    ImageFlipVertical(&shot);
    ExportImage(shot, argv[2]);
    UnloadImage(shot);
    PortraitsUnloadAll();
    CloseWindow();
    printf("ok %s\n", argv[2]);
    return 0;
}
