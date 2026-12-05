#include "options.h"
#include "input.h"
#include "ui_core.h"
#include "save.h"
#include "japon.h"
#include "raylib.h"
#include "rlgl.h"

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

typedef enum {
    OPT_RESOLUTION,
    OPT_FULLSCREEN,
    OPT_VSYNC,
    OPT_VOLUME,
    OPT_DRAW_DIST,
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

static const int kDrawDistLevels[] = { 800, 1200, 1600, 2000 };
static const char *kDrawDistNames[] = { "800 m", "1200 m", "1600 m", "2000 m" };
#define DRAW_DIST_N ((int)(sizeof(kDrawDistLevels) / sizeof(kDrawDistLevels[0])))
static int selectedDrawDistIdx = 1;

static const float kVolumeLevels[] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };
static const char *kVolumeNames[] = { "0%", "25%", "50%", "75%", "100%" };
#define VOLUME_N ((int)(sizeof(kVolumeLevels) / sizeof(kVolumeLevels[0])))
static int selectedVolumeIdx = 4;

static void ApplyVolume(void)
{
    SetMasterVolume(kVolumeLevels[selectedVolumeIdx]);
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
    ApplyVolume();
    isFullscreen = SaveGetOptionInt("fullscreen", 0) != 0;
    if (isFullscreen) ToggleFullscreen();
}

void UpdateOptionsMenu(GameState *state) {
    if (!isWaitingForKey && IsGameplayExitPressed()) {
        *state = GAME_STATE_MENU;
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

    if (IsMenuDownPressed()) currentLine = (currentLine + 1) % OPT_TOTAL_COUNT;
    if (IsMenuUpPressed())   currentLine = (currentLine - 1 + OPT_TOTAL_COUNT) % OPT_TOTAL_COUNT;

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
                *state = GAME_STATE_MENU;
            }
            break;

        default:
            break;
    }
}

void DrawOptionsMenu(void) {
    UIDrawOptionsBackground();
    UIDrawTitle("OPCIONES", "Configuracion general del juego", 28, 14);

    const char *labels[] = {
        "Resolucion:",
        "Pantalla Completa:",
        "V-Sync:",
        "Volumen:",
        "Distancia de dibujo:",
        "Acelerar:",
        "Frenar / Reversa:",
        "Girar Izquierda:",
        "Girar Derecha:",
        "Freno de Mano:",
        "Nitro:",
        "VOLVER AL MENU PRINCIPAL"
    };

    UIPanel panel = { (Rectangle){ 60.0f, 85.0f, 500.0f, 400.0f }, Fade(BLACK, 0.45f), RED, 1.0f };
    UIDrawPanel(panel);

    int startY = 100;
    int spacing = 36;

    for (int i = 0; i < OPT_TOTAL_COUNT; i++) {
        Color textColor = (i == currentLine) ? GOLD : LIGHTGRAY;
        char buffer[128];

        if (i == currentLine && isWaitingForKey) {
            textColor = RED;
        }

        switch (i) {
            case OPT_RESOLUTION:
                TextCopy(buffer, TextFormat("%s  < %s >", labels[i], resList[selectedResIdx].name));
                break;
            case OPT_FULLSCREEN:
                TextCopy(buffer, TextFormat("%s  < %s >", labels[i], isFullscreen ? "SI" : "NO"));
                break;
            case OPT_VSYNC:
                TextCopy(buffer, TextFormat("%s  < %s >", labels[i], isVsync ? "ACTIVO" : "DESACTIVO"));
                break;
            case OPT_VOLUME:
                TextCopy(buffer, TextFormat("%s  < %s >", labels[i],
                                            kVolumeNames[selectedVolumeIdx]));
                break;
            case OPT_DRAW_DIST:
                TextCopy(buffer, TextFormat("%s  < %s >", labels[i],
                                            kDrawDistNames[selectedDrawDistIdx]));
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
                    TextCopy(buffer, TextFormat("%s  [ PULSA UNA TECLA... ]", labels[i]));
                } else {
                    TextCopy(buffer, TextFormat("%s  [ %s ]", labels[i], keyName));
                }
                break;
            }
            default:
                TextCopy(buffer, labels[i]);
                break;
        }

        if (i == currentLine) {
            UIText(">", 70, startY + (i * spacing), 20, GOLD);
        }
        UIText(buffer, 100, startY + (i * spacing), 20, textColor);
    }

    UIDrawFooter("[Flechas/WASD] Navegar  |  [ENTER] Modificar Tecla / Opcion  |  [ESC] Volver");
}
