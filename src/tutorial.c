#include "tutorial.h"
#include "car.h"
#include "input.h"
#include "ui_core.h"
#include "save.h"
#include "pois.h"
#include "track.h"
#include "audio_sys.h"
#include "raylib.h"
#include <string.h>
#include <stdio.h>

#define TUTORIAL_STEP_N 6

typedef struct {
    const char *text;
    const char *hint;
} TutorialStep;

static const TutorialStep kSteps[TUTORIAL_STEP_N] = {
    { "ACELERA", "MANTEN W o FLECHA ARRIBA hasta llegar a 60 km/h" },
    { "FRENA", "PISA S o FLECHA ABAJO con velocidad" },
    { "DERRAPA", "TOCA EL FRENO DE MANO (ESPACIO) en una curva" },
    { "NITRO", "PULSA SHIFT CON LA BARRA CARGADA" },
    { "TALLER", "ACERCATE A LA BALIZA DEL TALLER Y PULSA ENTER: ahi compras mejoras" },
    { "LISTO", "EXTRAS en el menu [G]: eventos, liga nocturna y codigos - ESC pausa" },
};

static int s_step = 0;
static float s_stepClock = 0.0f;
static bool s_done = false;
static bool s_hbWas = false;

/* U9: el paso del taller no debe dibujar nada (main.c ya llama a
   PoisDrawOverlay); solo mira distancia a los POIs tipo taller. */
static bool NearPoiTaller(const Car *c)
{
    if (!c) return false;
    Vector3 st = TrackStartPos();
    for (int i = 0; i < PoisCount(); i++) {
        const PoiDef *p = PoisGet(i);
        if (strcmp(p->tipo, "taller") != 0) continue;
        if (p->pista[0] != '\0'
            && strcmp(p->pista, TrackName(TrackCurrent())) != 0) continue;
        float dx = c->position.x - (st.x + p->dx);
        float dz = c->position.z - (st.z + p->dz);
        if (dx * dx + dz * dz <= p->radio * p->radio) return true;
    }
    return false;
}

bool TutorialActive(void)
{
    return !s_done && SaveGetOptionInt("tutorial_done", 0) == 0;
}

void TutorialReset(void)
{
    s_step = 0;
    s_stepClock = 0.0f;
    s_hbWas = false;
    s_done = SaveGetOptionInt("tutorial_done", 0) != 0;
}

static void TutorialFinish(void)
{
    s_done = true;
    SaveSetOptionInt("tutorial_done", 1);
    /* #32: el flag no debe depender del autosave de 10 s: si el jugador
       cierra el juego justo tras completar el tutorial, queda guardado. */
    SavePersist();
    AudioSysUiCash();
}

/* A5: cada paso completado del tutorial suena como confirmacion */
static void StepTo(int step)
{
    s_step = step;
    s_stepClock = 0.0f;
    AudioSysUiConfirm();
}

void TutorialUpdate(struct Car *car, float dt)
{
    if (!TutorialActive()) return;
    if (IsKeyPressed(KEY_T)) { TutorialFinish(); return; }

    s_stepClock += dt;
    Car *c = (Car *)car;
    float kmh = c ? c->absVel * 3.6f : 0.0f;
    bool hb = IsActionDown(INPUT_HANDBRAKE);

    switch (s_step) {
    case 0:
        if (kmh >= 60.0f) StepTo(1);
        break;
    case 1:
        if (kmh >= 40.0f && IsActionDown(INPUT_BRAKE)) {
            StepTo(2);
        }
        break;
    case 2:
        if (hb && !s_hbWas && kmh > 20.0f) StepTo(3);
        break;
    case 3:
        if (c && c->nitroActive) StepTo(4);
        break;
    case 4:
        if (c && NearPoiTaller(c)) StepTo(5);
        break;
    case 5:
        if (s_stepClock > 7.0f) TutorialFinish();
        break;
    default:
        TutorialFinish();
        break;
    }
    s_hbWas = hb;
}

void TutorialDraw(void)
{
    if (!TutorialActive()) return;
    if (s_step >= TUTORIAL_STEP_N) return;
    float s = UIHudS();
    int sw = GetScreenWidth(), sh = GetScreenHeight();

    int w = (int)(430 * s), h = (int)(64 * s);
    int x = sw / 2 - w / 2, y = sh - h - (int)(110 * s);
    float pulse = UIGetPulse();
    DrawRectangle(x, y, w, h, Fade(BLACK, 0.72f));
    DrawRectangleLinesEx((Rectangle){ (float)x, (float)y, (float)w, (float)h },
                         1.5f, Fade(RED, 0.5f + pulse * 0.3f));

    char title[64];
    snprintf(title, sizeof(title), "TUTORIAL %d/%d: %s",
             s_step + 1, TUTORIAL_STEP_N, kSteps[s_step].text);
    UIText(title, sw / 2 - UIMeasureText(title, (int)(17 * s)) / 2,
           y + (int)(10 * s), (int)(17 * s), UI_ACCENT);
    UIText(kSteps[s_step].hint,
           sw / 2 - UIMeasureText(kSteps[s_step].hint, (int)(13 * s)) / 2,
           y + (int)(36 * s), (int)(13 * s), RAYWHITE);

    for (int i = 0; i < TUTORIAL_STEP_N; i++) {
        Color c = (i < s_step) ? LIME : (i == s_step ? RED : Fade(GRAY, 0.6f));
        DrawCircle(sw / 2 + (i - TUTORIAL_STEP_N / 2) * (int)(16 * s),
                   y + h + (int)(10 * s), 3.0f * s, c);
    }

    const char *skip = "T: saltar tutorial";
    UIText(skip, sw / 2 - UIMeasureText(skip, (int)(11 * s)) / 2,
           y + h + (int)(20 * s), (int)(11 * s), Fade(GRAY, 0.85f));
}
