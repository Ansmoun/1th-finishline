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

/* catalogo A2 ampliado: 17 entradas en kMusicPieceNames (options.c);
   ROTACION es la ultima (indice 16) */
#define MUSIC_PIECE_N 17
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

static void AplicaMusica(int menu, int race) {
    SaveSetOptionInt("mus_menu", menu);
    SaveSetOptionInt("mus_race", race);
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

    /* A1(b): pieza musical de menu/carrera persistida y validada.
       T2 (2026-12-13): catalogo renovado, 17 entradas (0..15 ficheros,
       16 ROTACION). Defaults: menu 13 FUNKI-HOUSE, carrera 16 ROTACION. */
    AplicaMusica(999, 999);
    Check("pieza musical por defecto FUNKI-HOUSE (menu)",
          OptionsGetMusicMenu() == 13);
    Check("pieza musical por defecto ROTACION (carrera)",
          OptionsGetMusicRace() == MUSIC_PIECE_N - 1);
    AplicaMusica(1, 2);
    Check("mus_menu 1 -> JODOU-KATHARSIS", OptionsGetMusicMenu() == 1);
    Check("mus_race 2 -> RIDE-OUT", OptionsGetMusicRace() == 2);
    Check("menu y carrera admiten piezas distintas",
          OptionsGetMusicMenu() != OptionsGetMusicRace());
    /* T2 (v4, catalogo renovado sin OpenGameArt): con mus_v2/v3 marcados y
       mus_v4=0, los indices del catalogo A2 son literales y se mapean:
       viejo 9 FUNKY-HOUSE -> 13, viejo 10 JROCK-BATTLE -> 7,
       viejo 11 POP-FIELD -> 8, viejo 12 FUNK-TRICK -> 9,
       viejo 13 COSMIC-ACC -> 10, viejo 14 NEON -> 14, viejo 15 LATE-NIGHT
       -> 15, viejo 16 ROTACION -> 16; las piezas borradas (0-8) van a
       FUNKI-HOUSE en menu y a ROTACION en carrera. */
    SaveSetOptionInt("mus_v2", 1);
    SaveSetOptionInt("mus_v3", 1);
    SaveSetOptionInt("mus_v4", 0);
    AplicaMusica(9, 10);
    Check("mus_menu 9 (FUNKY-HOUSE viejo) se migra a FUNKI-HOUSE (13)",
          OptionsGetMusicMenu() == 13);
    Check("mus_race 10 (JROCK-BATTLE viejo) se migra a JROCK-BATTLE (7)",
          OptionsGetMusicRace() == 7);
    Check("migracion marca mus_v4", SaveGetOptionInt("mus_v4", -1) == 1);
    SaveSetOptionInt("mus_v4", 1);
    SaveSetOptionInt("mus_menu", 15);
    SaveSetOptionInt("mus_race", 16);
    OptionsApplyPersisted();
    Check("mus_menu 15 -> LATE-NIGHT (literal, v4)",
          OptionsGetMusicMenu() == 15);
    Check("mus_race 16 -> ROTACION (literal, v4)",
          OptionsGetMusicRace() == MUSIC_PIECE_N - 1);
    AplicaMusica(-5, 7);
    Check("mus_menu fuera de rango no corrompe", OptionsGetMusicMenu() == 15);
    Check("mus_race fuera de rango no corrompe", OptionsGetMusicRace() == 7);
    /* T2: nombres de pieza para el aviso "suena X" (queja del admin). */
    Check("nombre de pieza 16 = ROTACION",
          strcmp(OptionsMusicPieceName(16), "ROTACION") == 0);
    Check("nombre de pieza 7 = JROCK-BATTLE",
          strcmp(OptionsMusicPieceName(7), "JROCK-BATTLE") == 0);
    Check("nombre de pieza fuera de rango = -",
          strcmp(OptionsMusicPieceName(99), "-") == 0);

    /* A6: personajes 3D simultaneos en carrera (presupuesto VRM) */
    SaveSetOptionInt("vrm_sim", 999);
    OptionsApplyPersisted();
    Check("vrm_sim por defecto 2", OptionsGetVrmSim() == 2);
    SaveSetOptionInt("vrm_sim", 3);
    OptionsApplyPersisted();
    Check("vrm_sim 3 -> 3", OptionsGetVrmSim() == 3);
    SaveSetOptionInt("vrm_sim", -1);
    OptionsApplyPersisted();
    Check("vrm_sim fuera de rango no corrompe", OptionsGetVrmSim() == 3);
    SaveSetOptionInt("vrm_sim", 0);
    OptionsApplyPersisted();
    Check("vrm_sim 0 = OFF", OptionsGetVrmSim() == 0);
    SaveSetOptionInt("vrm_sim", 2);
    OptionsApplyPersisted();
    Check("vrm_sim vuelve a default 2", OptionsGetVrmSim() == 2);

    /* D3: selector de cluster (0 LFA digital, 1 clasico) persistido */
    SaveSetOptionInt("cluster_style", 999);
    OptionsApplyPersisted();
    Check("cluster fuera de rango no corrompe", OptionsGetClusterStyle() == 0);
    SaveSetOptionInt("cluster_style", 1);
    OptionsApplyPersisted();
    Check("cluster_style 1 -> CLASICO", OptionsGetClusterStyle() == 1);
    SaveSetOptionInt("cluster_style", 0);
    OptionsApplyPersisted();
    Check("cluster_style 0 -> LFA DIGITAL", OptionsGetClusterStyle() == 0);

    /* G-B: intensidad del bamboleo del HUD persistida (0 fijo .. 100) */
    SaveSetOptionInt("hud_bob", 999);
    OptionsApplyPersisted();
    Check("hud_bob fuera de rango no corrompe (default 1.0)",
          OptionsGetHudBob() > 0.99f && OptionsGetHudBob() < 1.01f);
    SaveSetOptionInt("hud_bob", 0);
    OptionsApplyPersisted();
    Check("hud_bob 0 -> HUD fijo (0.0)", OptionsGetHudBob() == 0.0f);
    SaveSetOptionInt("hud_bob", 2);
    OptionsApplyPersisted();
    Check("hud_bob 2 -> 50%", OptionsGetHudBob() > 0.49f && OptionsGetHudBob() < 0.51f);
    SaveSetOptionInt("hud_bob", 4);
    OptionsApplyPersisted();
    Check("hud_bob 4 -> 100% (default)", OptionsGetHudBob() > 0.99f);

    CloseWindow();
    printf("options_test: %d fallos\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
