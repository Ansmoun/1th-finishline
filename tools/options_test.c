/* Test U10/U11/A1: aplicacion de opciones persistidas (OptionsApplyPersisted)
   y getters puros. Sin claves en el save se usan los defaults; los valores
   fuera de rango se ignoran (no corrompen los indices); los validos se
   aplican y los getters los exponen. En RLSW el vsync se fuerza a 0; en
   GL real (PLATFORM_DESKTOP) se respeta el valor persistido.
   Necesita ventana (SetWindowSize/rlGetVersion en OptionsApplyPersisted). */
#include "raylib.h"
#include "rlgl.h"
#include "options.h"
#include "save.h"
#include "audio_sys.h"
#include <stdio.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *name, bool ok) {
    printf("%s: %s\n", ok ? "OK  " : "FAIL", name);
    if (!ok) g_fails++;
}

static void AplicaCon(int fov, int brillo, int volMusica, int volume) {
    SaveSetOptionInt("fov", fov);
    SaveSetOptionInt("brillo", brillo);
    SaveSetOptionInt("vol_musica", volMusica);
    SaveSetOptionInt("volume", volume);
    OptionsApplyPersisted();
}

int main(void) {
    SetTraceLogLevel(LOG_NONE);
    InitWindow(320, 240, "options_test");
    SaveInit();

    /* defaults: sin claves (las ponemos fuera de rango para simular save
       recien creado, donde ApplyPersisted las ignora) */
    AplicaCon(999, 999, 999, 999);
    Check("FOV por defecto 60", OptionsGetFov() == 60);
    Check("brillo por defecto 0", OptionsGetBrillo() == 0);
    Check("volumen de musica por defecto 1.0", OptionsGetMusicVolume() == 1.0f);

    /* fuera de rango: ignorado, no corrompe */
    Check("fov 99 ignorado", OptionsGetFov() == 60);
    Check("vol_musica fuera de rango ignorado", OptionsGetMusicVolume() == 1.0f);

    /* valores validos se aplican */
    AplicaCon(4, 4, 0, 3);
    Check("fov 4 -> 90", OptionsGetFov() == 90);
    Check("brillo 4 -> +2", OptionsGetBrillo() == 2);
    Check("vol_musica 0 -> 0.0", OptionsGetMusicVolume() == 0.0f);

    AplicaCon(0, 0, 4, 0);
    Check("fov 0 -> 50", OptionsGetFov() == 50);
    Check("brillo 0 -> -2", OptionsGetBrillo() == -2);
    Check("volume 0 no toca el bus de musica (claves separadas)",
          OptionsGetMusicVolume() == 1.0f);

    /* en software el vsync se desactiva y persiste la correccion; en GL
       real (CI con Xvfb) se respeta el valor persistido */
    SaveSetOptionInt("vsync", 1);
    AplicaCon(999, 999, 999, 999);
    bool software = (rlGetVersion() == RL_OPENGL_SOFTWARE);
    Check(software ? "vsync forzado a 0 en RLSW"
                   : "vsync respetado en GL real",
          SaveGetOptionInt("vsync", -1) == (software ? 0 : 1));

    /* los setters de volumen de audio no cuelgan en headless */
    AudioSysSetVolumes(0.5f, 0.5f, 0.5f);
    Check("AudioSysSetVolumes tolera audio no iniciado", true);

    CloseWindow();
    printf("options_test: %d fallos\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
