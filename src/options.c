#include "options.h"
#include "input.h"
#include "ui_core.h"
#include "save.h"
#include "japon.h"
#include "raylib.h"
#include "rlgl.h"
#include "audio_sys.h"
#include "sfx_game.h"
#include "portrait.h"
#include <stddef.h>

typedef struct {
    int width;
    int height;
    const char *name;
} Resolution;

static Resolution resList[] = {
    { 960,  540,  "960x540" },
    { 1280, 720,  "1280x720" },
    { 1920, 1080, "1920x1080" }
};
static int resCount = 3;
static int selectedResIdx = 0;

/* Redistribucion (peticion admin): el orden del enum agrupa por seccion
   (VIDEO / AUDIO / JUEGO / CONTROLES) para el layout de 3 columnas del
   panel; la navegacion lineal recorre columna a columna. */
typedef enum {
    OPT_RESOLUTION,
    OPT_FULLSCREEN,
    OPT_VSYNC,
    OPT_FOV,
    OPT_BRILLO,
    OPT_DRAW_DIST,
    OPT_DECORQ,
    OPT_CLUSTER,
    OPT_VOLUME,
    OPT_VOL_MUSICA,
    OPT_VOL_MOTOR,
    OPT_VOL_SFX,
    OPT_VOL_AMBIENTE,
    OPT_MUSICA_MENU,
    OPT_MUSICA_CARRERA,
    OPT_VRM_SIM,
    OPT_SAVE_SLOT,
    OPT_HUD_BOB,
    OPT_MAP_ACCEL,
    OPT_MAP_BRAKE,
    OPT_MAP_LEFT,
    OPT_MAP_RIGHT,
    OPT_MAP_HANDBRAKE,
    OPT_MAP_NITRO,
    OPT_BACK,
    OPT_TOTAL_COUNT
} OptionLine;

static int currentLine = OPT_RESOLUTION;
static bool isFullscreen = false;
static bool isVsync = true;
static bool isWaitingForKey = false;

/* Queja admin 2026-12-12: "el menu de Opciones debe tener SUS SUB-MENUS;
 * no puede estar todo junto en una sola pantalla". Nivel 0 = raiz con una
 * fila por categoria (con resumen de valores); nivel 1 = subpantalla de
 * UNA categoria. ESC en nivel 1 vuelve a la raiz; en nivel 0 sale. */
static int menuLevel = 0;
static int currentSection = 0;

/* Hito 13 (opciones por secciones): matriz opcion->seccion. Los rangos
   son consecutivos en el enum y la tabla la consume el salto con
   AVPAG/REPGAG/TAB y el resaltado de cabeceras; el test verifica
   cobertura completa. */
typedef struct {
    int         first;   /* primera linea de la seccion (enum OptionLine) */
    const char *name;
} OptSection;
static const OptSection kSections[] = {
    { OPT_RESOLUTION, "VIDEO" },
    { OPT_VOLUME,     "AUDIO" },
    { OPT_VRM_SIM,    "JUEGO" },
    { OPT_MAP_ACCEL,  "CONTROLES" },
    { OPT_BACK,       "SALIR" },
};
#define OPT_SECTION_N ((int)(sizeof(kSections) / sizeof(kSections[0])))

static int SectionOf(int line)
{
    int sec = 0;
    for (int i = 0; i < OPT_SECTION_N; i++)
        if (line >= kSections[i].first) sec = i;
    return sec;
}

static int SectionLast(int sec)
{
    if (sec < 0 || sec >= OPT_SECTION_N) return OPT_TOTAL_COUNT - 1;
    if (sec + 1 < OPT_SECTION_N) return kSections[sec + 1].first - 1;
    return OPT_TOTAL_COUNT - 1;
}

static const int kDrawDistLevels[] = { 800, 1200, 1600, 2000 };
static const char *kDrawDistNames[] = { "800 m", "1200 m", "1600 m", "2000 m" };
#define DRAW_DIST_N ((int)(sizeof(kDrawDistLevels) / sizeof(kDrawDistLevels[0])))
static int selectedDrawDistIdx = 1;

/* U11: calidad de decor (0 baja / 1 media / 2 alta). BRAVO la consume
   con SaveGetOptionInt("decorq", 2) para escalar densidad/LOD. */
static const char *kDecorQNames[] = { "BAJA", "MEDIA", "ALTA" };
#define DECORQ_N 3
static int selectedDecorQIdx = 2;

/* A6 (#14): personajes 3D simultaneos en carrera (presupuesto VRM). */
#define VRM_SIM_N 4
static const char *kVrmSimNames[] = { "0 (OFF)", "1", "2", "3" };
static int selectedVrmSimIdx = 2;

/* D3: estilo de cluster de carrera (0 LFA digital, 1 analogico clasico). */
#define CLUSTER_STYLE_N 3
static const char *kClusterNames[] = { "LFA DIGITAL", "CLASICO", "MINIMAL" };
static int selectedClusterIdx = 0;

/* G-B: intensidad del bamboleo del HUD (0 = fijo, 100 = maximo sutil). */
static const int kHudBobLevels[] = { 0, 25, 50, 75, 100 };
static const char *kHudBobNames[] = { "FIJO", "25%", "50%", "75%", "100%" };
#define HUD_BOB_OPT_N ((int)(sizeof(kHudBobLevels) / sizeof(kHudBobLevels[0])))
static int selectedHudBobIdx = 4;

static const float kVolumeLevels[] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };
static const char *kVolumeNames[] = { "0%", "25%", "50%", "75%", "100%" };
#define VOLUME_N ((int)(sizeof(kVolumeLevels) / sizeof(kVolumeLevels[0])))
static int selectedVolumeIdx = 4;
static int selectedMotorIdx = 4;
static int selectedSfxIdx = 4;
static int selectedAmbIdx = 3;   /* A5: volumen ambiente 75% por defecto */
static int selectedMusicaIdx = 4;

/* A1(c) 2026-12-09: pieza musical de menu y de carrera. 0 original,
   1..9 piezas OpenGameArt (ver assets/audio/LICENSES.md), 10 rotacion por
   carrera. Piezas distintas posibles para menu/carrera. */
/* T2 2026-12-13: catalogo renovado (ver src/main.c). 0..15 ficheros,
   16 ROTACION. Defaults: menu FUNKI-HOUSE, carrera ROTACION. */
static const char *kMusicPieceNames[] = {
    "TSUISEKISHA", "JODOU-KATHARSIS", "RIDE-OUT", "NOESIS",
    "SUMMER-TRIANGLE", "TELECASTER", "OVERTAKE", "JROCK-BATTLE",
    "POP-FIELD", "FUN-TRICK", "COSMIC-ACC", "KABUKI", "OTOKOMATSURI",
    "FUNKI-HOUSE", "NEON", "LATE-NIGHT", "ROTACION"
};
#define MUSIC_PIECE_N ((int)(sizeof(kMusicPieceNames) / sizeof(kMusicPieceNames[0])))
static int selectedMusicMenuIdx = 13;
static int selectedMusicRaceIdx = 16;

static const int kFovLevels[] = { 50, 60, 70, 80, 90 };
static const char *kFovNames[] = { "50 (cerrado)", "60", "70", "80", "90 (abierto)" };
#define FOV_N ((int)(sizeof(kFovLevels) / sizeof(kFovLevels[0])))
static int selectedFovIdx = 1;

static const char *kBrilloNames[] = { "-2 oscuro", "-1", "0", "+1", "+2 claro" };
#define BRILLO_N 5
static int selectedBrilloIdx = 2;

/* U11: aplica los buses de volumen con el master existente */
static void ApplyVolumes(void)
{
    if (selectedMusicaIdx < 0) selectedMusicaIdx = 0;
    if (selectedMusicaIdx >= VOLUME_N) selectedMusicaIdx = VOLUME_N - 1;
    AudioSysSetVolumes(kVolumeLevels[selectedVolumeIdx],
                       kVolumeLevels[selectedMotorIdx],
                       kVolumeLevels[selectedSfxIdx]);
    /* A5: la capa ambiente propia tiene volumen separado */
    SfxGameSetVolume(kVolumeLevels[selectedAmbIdx]);
}

static void ApplyVolume(void)
{
    ApplyVolumes();
}

static void ApplyDrawDistance(void)
{
    JaponSetDrawDistance((float)kDrawDistLevels[selectedDrawDistIdx]);
}

void OptionsApplyPersisted(void) {
    int res = SaveGetOptionInt("resolution", 0);
    if (res >= 0 && res < resCount) {
        selectedResIdx = res;
        SetWindowSize(resList[res].width, resList[res].height);
    }
    int dd = SaveGetOptionInt("drawdist", 1);
    if (dd >= 0 && dd < DRAW_DIST_N) {
        selectedDrawDistIdx = dd;
    }
    ApplyDrawDistance();
    isVsync = SaveGetOptionInt("vsync", 1) != 0;
    if (rlGetVersion() != RL_OPENGL_SOFTWARE) {
        if (isVsync) SetWindowState(FLAG_VSYNC_HINT);
        else ClearWindowState(FLAG_VSYNC_HINT);
    } else {
        isVsync = false;
        SaveSetOptionInt("vsync", 0);
    }
    int vol = SaveGetOptionInt("volume", VOLUME_N - 1);
    if (vol >= 0 && vol < VOLUME_N) {
        selectedVolumeIdx = vol;
    }
    int vm = SaveGetOptionInt("vol_motor", VOLUME_N - 1);
    if (vm >= 0 && vm < VOLUME_N) selectedMotorIdx = vm;
    int vs = SaveGetOptionInt("vol_sfx", VOLUME_N - 1);
    if (vs >= 0 && vs < VOLUME_N) selectedSfxIdx = vs;
    int va = SaveGetOptionInt("vol_ambiente", 3);
    if (va >= 0 && va < VOLUME_N) selectedAmbIdx = va;
    int vmus = SaveGetOptionInt("vol_musica", 4);
    if (vmus >= 0 && vmus < VOLUME_N) selectedMusicaIdx = vmus;
    /* A2: migracion de saves previos al catalogo ampliado - el valor 4
       significaba ROTACION, ahora es EUROBEAT (solo si el save es viejo). */
    /* T2 (v4): catalogo renovado sin ORIGINAL ni piezas de OpenGameArt.
       Mapa del indice viejo (0 ORIGINAL, 1-8 OGA, 9 FUNKY-HOUSE,
       10 JROCK-BATTLE, 11 POP-FIELD, 12 FUNK-TRICK, 13 COSMIC-ACC,
       14 NEON, 15 LATE-NIGHT, 16 ROTACION) al nuevo (13 FUNKI-HOUSE,
       7 JROCK-BATTLE, 8 POP-FIELD, 9 FUN-TRICK, 10 COSMIC-ACC, 14 NEON,
       15 LATE-NIGHT, 16 ROTACION); las piezas borradas van a FUNKI-HOUSE
       en menu y a ROTACION en carrera. Solo migra saves que ya traian
       claves musicales (los saves nuevos nacen con el catalogo nuevo).
       Va ANTES de las lecturas de mus_menu/mus_race. */
    if (SaveGetOptionInt("mus_v4", 0) == 0) {
        static const int kV4Menu[17] = { 13, 13, 13, 13, 13, 13, 13, 13, 13,
                                         13, 7, 8, 9, 10, 14, 15, 16 };
        static const int kV4Race[17] = { 16, 16, 16, 16, 16, 16, 16, 16, 16,
                                         13, 7, 8, 9, 10, 14, 15, 16 };
        int mm = SaveGetOptionInt("mus_menu", -999999);
        int mr = SaveGetOptionInt("mus_race", -999999);
        if (mm != -999999 && mm >= 0 && mm < 17)
            SaveSetOptionInt("mus_menu", kV4Menu[mm]);
        if (mr != -999999 && mr >= 0 && mr < 17)
            SaveSetOptionInt("mus_race", kV4Race[mr]);
        SaveSetOptionInt("mus_v4", 1);
    }
    int mMenu = SaveGetOptionInt("mus_menu", 13);
    if (mMenu >= 0 && mMenu < MUSIC_PIECE_N) selectedMusicMenuIdx = mMenu;
    int mRace = SaveGetOptionInt("mus_race", MUSIC_PIECE_N - 1);
    if (mRace >= 0 && mRace < MUSIC_PIECE_N) selectedMusicRaceIdx = mRace;
    if (SaveGetOptionInt("mus_v2", 0) == 0) {
        if (selectedMusicMenuIdx == 4) selectedMusicMenuIdx = MUSIC_PIECE_N - 1;
        if (selectedMusicRaceIdx == 4) selectedMusicRaceIdx = MUSIC_PIECE_N - 1;
        SaveSetOptionInt("mus_v2", 1);
    }
    /* A2 (catalogo ampliado, v3): con 11 nombres ROTACION era el 10;
       ahora es el 16. Migrar los saves que ya estaban en v2. */
    if (SaveGetOptionInt("mus_v3", 0) == 0) {
        if (selectedMusicMenuIdx == 10) selectedMusicMenuIdx = MUSIC_PIECE_N - 1;
        if (selectedMusicRaceIdx == 10) selectedMusicRaceIdx = MUSIC_PIECE_N - 1;
        SaveSetOptionInt("mus_v3", 1);
    }
    int fov = SaveGetOptionInt("fov", 1);
    if (fov >= 0 && fov < FOV_N) selectedFovIdx = fov;
    int dq = SaveGetOptionInt("decorq", 2);
    if (dq >= 0 && dq < DECORQ_N) selectedDecorQIdx = dq;
    int vsim = SaveGetOptionInt("vrm_sim", 2);
    int clu = SaveGetOptionInt("cluster_style", 0);
    if (clu >= 0 && clu < CLUSTER_STYLE_N) selectedClusterIdx = clu;
    int hbob = SaveGetOptionInt("hud_bob", 4);
    if (hbob >= 0 && hbob < HUD_BOB_OPT_N) selectedHudBobIdx = hbob;
    if (vsim >= 0 && vsim < VRM_SIM_N) selectedVrmSimIdx = vsim;
    /* el presupuesto lo aplica main al entrar en carrera: en menus y
       dialogos los retratos van sin limite (las escenas los necesitan) */
    int br = SaveGetOptionInt("brillo", 2);
    if (br >= 0 && br < BRILLO_N) selectedBrilloIdx = br;
    ApplyVolume();
    isFullscreen = SaveGetOptionInt("fullscreen", 0) != 0;
    if (isFullscreen) ToggleFullscreen();
}

static GameState s_returnState = GAME_STATE_MENU;

void OptionsSetReturnState(GameState st) { s_returnState = st; }

void UpdateOptionsMenu(GameState *state) {
    if (!isWaitingForKey && IsGameplayExitPressed()) {
        AudioSysUiBack();
        if (menuLevel == 1) { menuLevel = 0; return; }
        menuLevel = 0;
        *state = s_returnState;
        return;
    }

    if (isWaitingForKey) {
        int pressedKey = GetKeyPressed();
        if (pressedKey != 0) {
            if (pressedKey != KEY_ENTER && pressedKey != KEY_ESCAPE) {
                GameAction targetAction = (GameAction)(currentLine - OPT_MAP_ACCEL);
                SetActionKey(targetAction, pressedKey);
                SaveSetActionKey((int)targetAction, pressedKey);
                SavePersist();
            }
            isWaitingForKey = false;
        }
        return;
    }

    /* Nivel 0 (raiz): una fila por categoria + SALIR. ENTER entra. */
    if (menuLevel == 0) {
        if (IsMenuDownPressed())
            { currentSection = (currentSection + 1) % OPT_SECTION_N; AudioSysUiNavigate(); }
        if (IsMenuUpPressed())
            { currentSection = (currentSection - 1 + OPT_SECTION_N) % OPT_SECTION_N; AudioSysUiNavigate(); }
        if (IsKeyPressed(KEY_PAGE_DOWN) || IsKeyPressed(KEY_TAB) ||
            IsKeyPressed(KEY_PAGE_UP))
            { currentSection = (currentSection + 1) % OPT_SECTION_N; AudioSysUiNavigate(); }
        if (IsMenuConfirmPressed()) {
            if (currentSection == OPT_SECTION_N - 1) {
                AudioSysUiBack();
                menuLevel = 0;
                *state = s_returnState;
                return;
            }
            menuLevel = 1;
            currentLine = kSections[currentSection].first;
            AudioSysUiConfirm();
        }
        return;
    }

    /* Nivel 1 (subpantalla): navegacion acotada a la seccion activa. */
    int sec = SectionOf(currentLine);
    currentSection = sec;
    {
        int first = kSections[sec].first, last = SectionLast(sec);
        if (IsMenuDownPressed())
            { currentLine = (currentLine >= last) ? first : currentLine + 1; AudioSysUiNavigate(); }
        if (IsMenuUpPressed())
            { currentLine = (currentLine <= first) ? last : currentLine - 1; AudioSysUiNavigate(); }
        /* Hito 13: salto por secciones con AVPAG/REPGAG (y TAB = siguiente) */
        if (IsKeyPressed(KEY_PAGE_DOWN) || IsKeyPressed(KEY_TAB)) {
            currentSection = (sec + 1) % OPT_SECTION_N;
            currentLine = kSections[currentSection].first;
            AudioSysUiNavigate();
        }
        if (IsKeyPressed(KEY_PAGE_UP)) {
            currentSection = (sec - 1 + OPT_SECTION_N) % OPT_SECTION_N;
            currentLine = kSections[currentSection].first;
            AudioSysUiNavigate();
        }
    }

    switch (currentLine) {
        case OPT_RESOLUTION:
            if (IsMenuRightPressed()) {
                selectedResIdx = (selectedResIdx + 1) % resCount;
                SetWindowSize(resList[selectedResIdx].width, resList[selectedResIdx].height);
                SaveSetOptionInt("resolution", selectedResIdx);
            }
            if (IsMenuLeftPressed()) {
                selectedResIdx = (selectedResIdx - 1 + resCount) % resCount;
                SetWindowSize(resList[selectedResIdx].width, resList[selectedResIdx].height);
                SaveSetOptionInt("resolution", selectedResIdx);
            }
            break;

        case OPT_FULLSCREEN:
            if (IsMenuLeftPressed() || IsMenuRightPressed() || IsMenuConfirmPressed()) {
                isFullscreen = !isFullscreen;
                ToggleFullscreen();
                SaveSetOptionInt("fullscreen", isFullscreen ? 1 : 0);
            }
            break;

        case OPT_VSYNC:
            if (IsMenuLeftPressed() || IsMenuRightPressed() || IsMenuConfirmPressed()) {
                isVsync = !isVsync;
                if (isVsync) SetWindowState(FLAG_VSYNC_HINT);
                else ClearWindowState(FLAG_VSYNC_HINT);
                SaveSetOptionInt("vsync", isVsync ? 1 : 0);
            }
            break;

        case OPT_VOLUME:
            if (IsMenuRightPressed()) {
                selectedVolumeIdx = (selectedVolumeIdx + 1) % VOLUME_N;
                ApplyVolume();
                SaveSetOptionInt("volume", selectedVolumeIdx);
            }
            if (IsMenuLeftPressed()) {
                selectedVolumeIdx = (selectedVolumeIdx - 1 + VOLUME_N) % VOLUME_N;
                ApplyVolume();
                SaveSetOptionInt("volume", selectedVolumeIdx);
            }
            break;

        case OPT_VOL_MUSICA:
            if (IsMenuRightPressed()) {
                selectedMusicaIdx = (selectedMusicaIdx + 1) % VOLUME_N;
                SaveSetOptionInt("vol_musica", selectedMusicaIdx);
                AudioSysUiNavigate();
            }
            if (IsMenuLeftPressed()) {
                selectedMusicaIdx = (selectedMusicaIdx - 1 + VOLUME_N) % VOLUME_N;
                SaveSetOptionInt("vol_musica", selectedMusicaIdx);
                AudioSysUiNavigate();
            }
            break;

        case OPT_VOL_MOTOR:
            if (IsMenuRightPressed()) {
                selectedMotorIdx = (selectedMotorIdx + 1) % VOLUME_N;
                ApplyVolume();
                SaveSetOptionInt("vol_motor", selectedMotorIdx);
            }
            if (IsMenuLeftPressed()) {
                selectedMotorIdx = (selectedMotorIdx - 1 + VOLUME_N) % VOLUME_N;
                ApplyVolume();
                SaveSetOptionInt("vol_motor", selectedMotorIdx);
            }
            break;

        case OPT_VOL_SFX:
            if (IsMenuRightPressed()) {
                selectedSfxIdx = (selectedSfxIdx + 1) % VOLUME_N;
                ApplyVolume();
                SaveSetOptionInt("vol_sfx", selectedSfxIdx);
            }
            if (IsMenuLeftPressed()) {
                selectedSfxIdx = (selectedSfxIdx - 1 + VOLUME_N) % VOLUME_N;
                ApplyVolume();
                SaveSetOptionInt("vol_sfx", selectedSfxIdx);
            }
            break;

        case OPT_VOL_AMBIENTE:
            if (IsMenuRightPressed()) {
                selectedAmbIdx = (selectedAmbIdx + 1) % VOLUME_N;
                ApplyVolume();
                SaveSetOptionInt("vol_ambiente", selectedAmbIdx);
            }
            if (IsMenuLeftPressed()) {
                selectedAmbIdx = (selectedAmbIdx - 1 + VOLUME_N) % VOLUME_N;
                ApplyVolume();
                SaveSetOptionInt("vol_ambiente", selectedAmbIdx);
            }
            break;

        case OPT_MUSICA_MENU:
            if (IsMenuRightPressed()) {
                selectedMusicMenuIdx = (selectedMusicMenuIdx + 1) % MUSIC_PIECE_N;
                SaveSetOptionInt("mus_menu", selectedMusicMenuIdx);
                SaveSetOptionInt("mus_v2", 1);
                AudioSysUiNavigate();
            }
            if (IsMenuLeftPressed()) {
                selectedMusicMenuIdx = (selectedMusicMenuIdx - 1 + MUSIC_PIECE_N) % MUSIC_PIECE_N;
                SaveSetOptionInt("mus_menu", selectedMusicMenuIdx);
                SaveSetOptionInt("mus_v2", 1);
                AudioSysUiNavigate();
            }
            break;

        case OPT_MUSICA_CARRERA:
            if (IsMenuRightPressed()) {
                selectedMusicRaceIdx = (selectedMusicRaceIdx + 1) % MUSIC_PIECE_N;
                SaveSetOptionInt("mus_race", selectedMusicRaceIdx);
                SaveSetOptionInt("mus_v2", 1);
                AudioSysUiNavigate();
            }
            if (IsMenuLeftPressed()) {
                selectedMusicRaceIdx = (selectedMusicRaceIdx - 1 + MUSIC_PIECE_N) % MUSIC_PIECE_N;
                SaveSetOptionInt("mus_race", selectedMusicRaceIdx);
                SaveSetOptionInt("mus_v2", 1);
                AudioSysUiNavigate();
            }
            break;

        case OPT_FOV:
            if (IsMenuRightPressed()) {
                selectedFovIdx = (selectedFovIdx + 1) % FOV_N;
                SaveSetOptionInt("fov", selectedFovIdx);
            }
            if (IsMenuLeftPressed()) {
                selectedFovIdx = (selectedFovIdx - 1 + FOV_N) % FOV_N;
                SaveSetOptionInt("fov", selectedFovIdx);
            }
            break;

        case OPT_BRILLO:
            if (IsMenuRightPressed()) {
                selectedBrilloIdx = (selectedBrilloIdx + 1) % BRILLO_N;
                SaveSetOptionInt("brillo", selectedBrilloIdx);
            }
            if (IsMenuLeftPressed()) {
                selectedBrilloIdx = (selectedBrilloIdx - 1 + BRILLO_N) % BRILLO_N;
                SaveSetOptionInt("brillo", selectedBrilloIdx);
            }
            break;

        case OPT_DECORQ:
            if (IsMenuRightPressed()) {
                selectedDecorQIdx = (selectedDecorQIdx + 1) % DECORQ_N;
                SaveSetOptionInt("decorq", selectedDecorQIdx);
            }
            if (IsMenuLeftPressed()) {
                selectedDecorQIdx = (selectedDecorQIdx - 1 + DECORQ_N) % DECORQ_N;
                SaveSetOptionInt("decorq", selectedDecorQIdx);
            }
            break;

        case OPT_VRM_SIM:
            if (IsMenuRightPressed()) {
                selectedVrmSimIdx = (selectedVrmSimIdx + 1) % VRM_SIM_N;
                SaveSetOptionInt("vrm_sim", selectedVrmSimIdx);
                AudioSysUiNavigate();
            }
            if (IsMenuLeftPressed()) {
                selectedVrmSimIdx = (selectedVrmSimIdx - 1 + VRM_SIM_N) % VRM_SIM_N;
                SaveSetOptionInt("vrm_sim", selectedVrmSimIdx);
                AudioSysUiNavigate();
            }
            break;

        case OPT_CLUSTER:
            if (IsMenuRightPressed()) {
                selectedClusterIdx = (selectedClusterIdx + 1) % CLUSTER_STYLE_N;
                SaveSetOptionInt("cluster_style", selectedClusterIdx);
                AudioSysUiNavigate();
            }
            if (IsMenuLeftPressed()) {
                selectedClusterIdx = (selectedClusterIdx - 1 + CLUSTER_STYLE_N) % CLUSTER_STYLE_N;
                SaveSetOptionInt("cluster_style", selectedClusterIdx);
                AudioSysUiNavigate();
            }
            break;

        case OPT_SAVE_SLOT:
            if (IsMenuRightPressed()) {
                int ns = SaveGetSlot() + 1;
                if (ns >= SaveSlotCount()) ns = 0;
                SaveSwitchSlot(ns);
                AudioSysUiNavigate();
            }
            if (IsMenuLeftPressed()) {
                int ns = SaveGetSlot() - 1;
                if (ns < 0) ns = SaveSlotCount() - 1;
                SaveSwitchSlot(ns);
                AudioSysUiNavigate();
            }
            break;

        case OPT_HUD_BOB:
            if (IsMenuRightPressed()) {
                selectedHudBobIdx = (selectedHudBobIdx + 1) % HUD_BOB_OPT_N;
                SaveSetOptionInt("hud_bob", selectedHudBobIdx);
                AudioSysUiNavigate();
            }
            if (IsMenuLeftPressed()) {
                selectedHudBobIdx = (selectedHudBobIdx - 1 + HUD_BOB_OPT_N) % HUD_BOB_OPT_N;
                SaveSetOptionInt("hud_bob", selectedHudBobIdx);
                AudioSysUiNavigate();
            }
            break;

        case OPT_DRAW_DIST:
            if (IsMenuRightPressed()) {
                selectedDrawDistIdx = (selectedDrawDistIdx + 1) % DRAW_DIST_N;
                ApplyDrawDistance();
                SaveSetOptionInt("drawdist", selectedDrawDistIdx);
            }
            if (IsMenuLeftPressed()) {
                selectedDrawDistIdx = (selectedDrawDistIdx - 1 + DRAW_DIST_N) % DRAW_DIST_N;
                ApplyDrawDistance();
                SaveSetOptionInt("drawdist", selectedDrawDistIdx);
            }
            break;

        case OPT_MAP_ACCEL:
        case OPT_MAP_BRAKE:
        case OPT_MAP_LEFT:
        case OPT_MAP_RIGHT:
        case OPT_MAP_HANDBRAKE:
        case OPT_MAP_NITRO:
            if (IsMenuConfirmPressed()) {
                isWaitingForKey = true;
            }
            break;

        case OPT_BACK:
            if (IsMenuConfirmPressed()) {
                AudioSysUiBack();
                if (menuLevel == 1) { menuLevel = 0; break; }
                menuLevel = 0;
                *state = s_returnState;
            }
            break;

        default:
            break;
    }
}

static const char *kOptionLabels[OPT_TOTAL_COUNT] = {
    "Resolucion:",
    "Pantalla Completa:",
    "V-Sync:",
    "FOV de camara:",
    "Brillo:",
    "Distancia de dibujo:",
    "Calidad de decorado:",
    "Cluster:",
    "Volumen:",
    "Volumen musica:",
    "Volumen motor:",
    "Volumen efectos:",
    "Volumen ambiente:",
    "Musica del menu:",
    "Musica de carrera:",
    "Personajes en carrera:",
    "Partida (slot):",
    "Balanceo del HUD:",
    "Acelerar:",
    "Frenar / Reversa:",
    "Girar Izquierda:",
    "Girar Derecha:",
    "Freno de Mano:",
    "Nitro:",
    "VOLVER"
};

/* Valor actual de la opcion i, formateado (compartido por el sub-menu). */
static void FormatOptionLine(int i, char *buf, size_t cap)
{
    (void)cap;
    switch (i) {
        case OPT_RESOLUTION:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i], resList[selectedResIdx].name));
            break;
        case OPT_FULLSCREEN:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i], isFullscreen ? "SI" : "NO"));
            break;
        case OPT_VSYNC:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i], isVsync ? "ACTIVO" : "DESACTIVO"));
            break;
        case OPT_VOLUME:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kVolumeNames[selectedVolumeIdx]));
            break;
        case OPT_VOL_MUSICA:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kVolumeNames[selectedMusicaIdx]));
            break;
        case OPT_VOL_MOTOR:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kVolumeNames[selectedMotorIdx]));
            break;
        case OPT_VOL_SFX:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kVolumeNames[selectedSfxIdx]));
            break;
        case OPT_VOL_AMBIENTE:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kVolumeNames[selectedAmbIdx]));
            break;
        case OPT_MUSICA_MENU:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kMusicPieceNames[selectedMusicMenuIdx]));
            break;
        case OPT_MUSICA_CARRERA:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kMusicPieceNames[selectedMusicRaceIdx]));
            break;
        case OPT_FOV:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kFovNames[selectedFovIdx]));
            break;
        case OPT_BRILLO:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kBrilloNames[selectedBrilloIdx]));
            break;
        case OPT_DRAW_DIST:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kDrawDistNames[selectedDrawDistIdx]));
            break;
        case OPT_DECORQ:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kDecorQNames[selectedDecorQIdx]));
            break;
        case OPT_VRM_SIM:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kVrmSimNames[selectedVrmSimIdx]));
            break;
        case OPT_CLUSTER:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kClusterNames[selectedClusterIdx]));
            break;
        case OPT_SAVE_SLOT:
            TextCopy(buf, TextFormat("%s  < %d / %d >", kOptionLabels[i],
                                     SaveGetSlot() + 1, SaveSlotCount()));
            break;
        case OPT_HUD_BOB:
            TextCopy(buf, TextFormat("%s  < %s >", kOptionLabels[i],
                                     kHudBobNames[selectedHudBobIdx]));
            break;
        case OPT_MAP_ACCEL:
        case OPT_MAP_BRAKE:
        case OPT_MAP_LEFT:
        case OPT_MAP_RIGHT:
        case OPT_MAP_HANDBRAKE:
        case OPT_MAP_NITRO: {
            GameAction act = (GameAction)(i - OPT_MAP_ACCEL);
            const char *keyName = GetKeyNameStr(GetActionKey(act));
            if (i == currentLine && isWaitingForKey) {
                TextCopy(buf, TextFormat("%s  [ PULSA UNA TECLA... ]", kOptionLabels[i]));
            } else {
                TextCopy(buf, TextFormat("%s  [ %s ]", kOptionLabels[i], keyName));
            }
            break;
        }
        default:
            TextCopy(buf, kOptionLabels[i]);
            break;
    }
}

void DrawOptionsMenu(void) {
    UIDrawOptionsBackground();
    float s = UIGetScale();

    /* Nivel 0: raiz con una fila por categoria, estilo GT, con resumen
     * de los valores clave de cada una (referencia: sub-menus de opciones
     * de juegos de carreras; queja admin 2026-12-12). */
    if (menuLevel == 0) {
        UIDrawTitle("OPCIONES", "Elige una categoria", 28, 14);
        UIPanel panel = { (Rectangle){ 190.0f * s, 110.0f * s, 580.0f * s,
                                       (float)(OPT_SECTION_N * 58 + 16) * s },
                          Fade(BLACK, 0.45f), UI_ACCENT_DIM, 1.0f };
        UIDrawPanel(panel);

        const char *sums[OPT_SECTION_N];
        sums[0] = TextFormat("%s  ·  VSync %s  ·  FOV %d",
                             resList[selectedResIdx].name,
                             isVsync ? "SI" : "NO", kFovLevels[selectedFovIdx]);
        sums[1] = TextFormat("Musica %s  ·  Motor %s  ·  Efectos %s",
                             kVolumeNames[selectedMusicaIdx],
                             kVolumeNames[selectedMotorIdx],
                             kVolumeNames[selectedSfxIdx]);
        sums[2] = TextFormat("Cluster %s  ·  HUD %s  ·  Slot %d/%d",
                             kClusterNames[selectedClusterIdx],
                             kHudBobNames[selectedHudBobIdx],
                             SaveGetSlot() + 1, SaveSlotCount());
        sums[3] = TextFormat("6 acciones  ·  acelerar = [ %s ]",
                             GetKeyNameStr(GetActionKey(INPUT_ACCELERATE)));
        sums[4] = "Salir de opciones";

        for (int i = 0; i < OPT_SECTION_N; i++) {
            int ly = (int)(130 * s) + i * (int)(58 * s);
            bool sel = (i == currentSection);
            if (sel)
                DrawRectangle((int)(206 * s), ly - (int)(6 * s),
                              (int)(548 * s), (int)(50 * s),
                              Fade(UI_ACCENT, 0.15f));
            if (sel)
                UIText(">", (int)(212 * s), ly + (int)(8 * s), (int)(20 * s), UI_ACCENT);
            Color nameCol = sel ? UI_ACCENT : RAYWHITE;
            UITextTech(kSections[i].name, (int)(238 * s), ly, (int)(19 * s), nameCol);
            UIText(sums[i], (int)(238 * s), ly + (int)(24 * s), (int)(13 * s),
                   sel ? LIGHTGRAY : Fade(LIGHTGRAY, 0.6f));
        }
        UIDrawFooter("[Flechas/WASD] Navegar  |  [ENTER] Entrar  |  [ESC] Volver");
        return;
    }

    /* Nivel 1: subpantalla de UNA categoria con breadcrumb. */
    int sec = SectionOf(currentLine);
    currentSection = sec;
    int first = kSections[sec].first, last = SectionLast(sec);
    UIDrawTitle("OPCIONES", TextFormat("> %s", kSections[sec].name), 28, 14);
    UITextTech(TextFormat("OPCIONES  >  %s", kSections[sec].name),
               (int)(36 * s), (int)(64 * s), (int)(13 * s), UI_ACCENT_SOFT);

    UIPanel panel = { (Rectangle){ 190.0f * s, 110.0f * s, 580.0f * s,
                                   (float)(last - first + 1) * 30.0f * s + 26.0f * s },
                      Fade(BLACK, 0.45f), UI_ACCENT_DIM, 1.0f };
    UIDrawPanel(panel);

    for (int i = first; i <= last; i++) {
        int row = i - first;
        int lx = (int)(226 * s), ly = (int)(130 * s) + row * (int)(30 * s);
        Color textColor = (i == currentLine) ? UI_ACCENT : LIGHTGRAY;
        if (i == currentLine && isWaitingForKey) textColor = RED;
        char buffer[128];
        FormatOptionLine(i, buffer, sizeof(buffer));
        if (i == currentLine) {
            DrawRectangle(lx - (int)(10 * s), ly - (int)(4 * s),
                          (int)(520 * s), (int)(24 * s), Fade(UI_ACCENT, 0.13f));
            UIText(">", lx - (int)(22 * s), ly, (int)(15 * s), UI_ACCENT);
        }
        UIText(buffer, lx, ly, (int)(15 * s), textColor);
    }

    UIDrawFooter("[Flechas/WASD] Navegar  [AVPAG/REPGAG] Categoria  |  [ENTER] Modificar  |  [ESC] Categorias");
}

int OptionsGetFov(void)
{
    return kFovLevels[selectedFovIdx];
}

int OptionsGetBrillo(void)
{
    return selectedBrilloIdx - 2;
}

float OptionsGetMusicVolume(void)
{
    if (selectedMusicaIdx < 0) selectedMusicaIdx = SaveGetOptionInt("vol_musica", 4);
    if (selectedMusicaIdx < 0) selectedMusicaIdx = 0;
    if (selectedMusicaIdx >= VOLUME_N) selectedMusicaIdx = VOLUME_N - 1;
    return kVolumeLevels[selectedMusicaIdx];
}

/* A6: personajes 3D simultaneos en carrera (0..3, default 2). */
int OptionsGetVrmSim(void)
{
    return selectedVrmSimIdx;
}

/* D3: estilo de cluster (0 LFA digital, 1 analogico clasico). */
int OptionsGetClusterStyle(void)
{
    return selectedClusterIdx;
}

/* G-B: intensidad del bamboleo del HUD (0 = fijo, 1.0 = default). */
float OptionsGetHudBob(void)
{
    int idx = selectedHudBobIdx;
    if (idx < 0 || idx >= HUD_BOB_OPT_N)
        idx = SaveGetOptionInt("hud_bob", 4);
    if (idx < 0 || idx >= HUD_BOB_OPT_N) idx = 4;
    return kHudBobLevels[idx] / 100.0f;
}

int OptionsGetMusicMenu(void)
{
    if (selectedMusicMenuIdx < 0 || selectedMusicMenuIdx >= MUSIC_PIECE_N)
        selectedMusicMenuIdx = SaveGetOptionInt("mus_menu", 13);
    if (selectedMusicMenuIdx < 0 || selectedMusicMenuIdx >= MUSIC_PIECE_N)
        selectedMusicMenuIdx = 13;
    return selectedMusicMenuIdx;
}

int OptionsGetMusicRace(void)
{
    /* A1(c): default ROTACION - el veredicto del admin rechazo la pieza
     * original para carrera; sin clave en el save se rota el catalogo. */
    if (selectedMusicRaceIdx < 0 || selectedMusicRaceIdx >= MUSIC_PIECE_N)
        selectedMusicRaceIdx = SaveGetOptionInt("mus_race", MUSIC_PIECE_N - 1);
    if (selectedMusicRaceIdx < 0 || selectedMusicRaceIdx >= MUSIC_PIECE_N)
        selectedMusicRaceIdx = MUSIC_PIECE_N - 1;
    return selectedMusicRaceIdx;
}

/* T2: nombre de pieza por indice (aviso "suena X" del HUD/menu). */
const char *OptionsMusicPieceName(int idx)
{
    if (idx < 0 || idx >= MUSIC_PIECE_N) return "-";
    return kMusicPieceNames[idx];
}

/* Hito 13: matriz opcion->seccion para tests (cobertura completa). */
void OptionsMenuForce(int level, int section)
{
    menuLevel = (level == 1) ? 1 : 0;
    if (section >= 0 && section < OPT_SECTION_N) {
        currentSection = section;
        if (menuLevel == 1) currentLine = kSections[section].first;
    }
}

int OptionsSectionCount(void) { return OPT_SECTION_N; }
int OptionsSectionFirst(int sec)
{
    return (sec >= 0 && sec < OPT_SECTION_N) ? kSections[sec].first : -1;
}
const char *OptionsSectionName(int sec)
{
    return (sec >= 0 && sec < OPT_SECTION_N) ? kSections[sec].name : "?";
}
int OptionsSectionOf(int line) { return SectionOf(line); }
int OptionsLineCount(void) { return OPT_TOTAL_COUNT; }
