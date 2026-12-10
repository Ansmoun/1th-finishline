#include "raylib.h"
#include "portrait.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv)
{
    if (argc < 3) { printf("usage: %s <vrm-id> <clip>\n", argv[0]); return 1; }
    SetTraceLogLevel(LOG_NONE);
    InitWindow(64, 64, "vrt_probe");
    RenderTexture pr;
    if (!LoadPortraitVrm(argv[1], &pr)) { printf("fallo carga\n"); return 1; }
    Image a = LoadImageFromTexture(pr.texture);
    ImageFlipVertical(&a);
    ExportImage(a, "build/vrm/rt_bind.png");
    UnloadImage(a);
    PortraitsSetAnimated(true);
    PortraitsSetClip(argv[2]);
    for (int i = 0; i < 60; i++) PortraitsUpdate(0.033f);
    Image b = LoadImageFromTexture(pr.texture);
    ImageFlipVertical(&b);
    ExportImage(b, "build/vrm/rt_anim.png");
    UnloadImage(b);
    PortraitsUnloadAll();
    CloseWindow();
    printf("ok\n");
    return 0;
}
