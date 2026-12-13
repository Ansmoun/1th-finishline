#include "menu.h"
#include "input.h"
#include "track.h"
#include "ui_core.h"
#include "credits.h"
#include "capitulos.h"
#include "eventos.h"
#include "qrsetup.h"
#include "options.h"
#include "codigos.h"
#include "liga.h"
#include "campeonato.h"
#include "save.h"
#include "audio_sys.h"
#include "dialog_ui.h"
#include "model.h"
#include <stdio.h>
#include "raylib.h"
#include "rlgl.h"
#include <math.h>
#include <string.h>

#define FRASES_MAX 40
#define FRASE_LEN 128

static int currentMainLine = MAIN_MENU_QUICK_RACE;
static float logoTimer = 0.0f;

/* ---- Vitrina 3D del menu principal (estilo Gran Turismo / NFS) ----
   Un coche ALEATORIO del catalogo cada vez que se entra al menu, sobre
   podio oscuro, expuesto con una SECUENCIA DE PLANOS de camara (hero 3/4
   frontal, tracking lateral, trasera ascendente, frontal bajo, cenital):
   cada plano es un dolly lento con deriva, cortado en seco con fundido
   corto, como las camaras de GT4. El coche gira lento en plato (turntable).
   El slot queda cacheado entre visitas al menu: volver del race no
   recarga el GLB (queja del admin: tardaba en poner los coches). */
typedef struct {
    float az0, az1;    /* azimuth inicial/fin (rad) */
    float el0, el1;    /* elevacion inicial/fin (rad) */
    float d0, d1;      /* distancia inicial/fin */
    float ty;          /* altura del punto de mira */
    float fov;
    float dur;         /* duracion del plano (s) */
} MenuShot;

#define MENU_SHOT_N 5
static const MenuShot kShots[MENU_SHOT_N] = {
    /* 1. HERO 3/4 frontal (plano de cartel): dolly-in corto, camara baja */
    { -0.62f, -0.38f, 0.14f, 0.21f, 6.4f, 5.7f, 0.55f, 40.0f, 10.0f },
    /* 2. Tracking lateral (perfil): deriva horizontal pura */
    {  1.45f,  1.85f, 0.09f, 0.14f, 6.0f, 5.4f, 0.52f, 40.0f,  9.0f },
    /* 3. Trasera 3/4 con grua ascendente (revela el aleron) */
    {  2.55f,  2.80f, 0.18f, 0.42f, 6.2f, 5.6f, 0.60f, 40.0f, 10.0f },
    /* 4. Frontal bajo estilo NFS (hero shot de faros) */
    { -0.15f,  0.15f, 0.05f, 0.10f, 5.0f, 4.5f, 0.48f, 42.0f,  8.0f },
    /* 5. Cenital suave (plano de contexto) */
    {  3.60f,  4.05f, 0.62f, 0.80f, 7.2f, 6.4f, 0.75f, 38.0f, 10.0f },
};
static ModelSlot s_menuShow[MODEL_ARRAY_CAP];
static bool s_menuShowInit = false;
static int  s_menuShowIdx = -1;
static int  s_menuShot = 0;
static float s_menuShotT = 0.0f;
static float s_menuShowYaw = 0.0f;
static float s_menuCut = 1.0f;   /* fundido de corte: 1 = pantalla limpia */
static char s_menuShowName[96] = "";
static bool s_menuShowHas = false;

static bool MenuShowcaseLoadAt(int idx)
{
    if (s_menuShowIdx >= 0 && s_menuShowIdx != idx)
        ModelUnloadSlot(s_menuShow, s_menuShowIdx);
    if (!ModelLoadSlot(s_menuShow, idx)) {
        s_menuShowIdx = -1;
        s_menuShowHas = false;
        s_menuShowName[0] = '\0';
        return false;
    }
    s_menuShowIdx = idx;
    s_menuShowHas = true;
    const char *disp = ModelDisplayName(idx);
    if (disp) snprintf(s_menuShowName, sizeof(s_menuShowName), "%s", disp);
    else {
        const char *path = ModelPathOf(idx);
        const char *base = path ? strrchr(path, '/') : NULL;
        base = base ? base + 1 : path;
        snprintf(s_menuShowName, sizeof(s_menuShowName), "%s", base ? base : "");
        char *dot = strrchr(s_menuShowName, '.');
        if (dot) *dot = '\0';
    }
    return true;
}

/* Coche aleatorio por entrada al menu (peticion del admin); fallback
   secuencial si el GLB elegido no carga. */
static void MenuShowcaseEnsure(void)
{
    if (s_menuShowInit) return;
    s_menuShowInit = true;
    ModelInitSlots(s_menuShow);
    int start = GetRandomValue(0, MODEL_COUNT - 1);
    for (int k = 0; k < MODEL_COUNT && s_menuShowIdx < 0; k++)
        MenuShowcaseLoadAt((start + k) % MODEL_ARRAY_CAP);
    s_menuShot = GetRandomValue(0, MENU_SHOT_N - 1);
    s_menuShotT = 0.0f;
    s_menuCut = 0.0f;   /* fundido de entrada al entrar al menu */
}

static void MenuShowcaseNextShot(void)
{
    /* Orden de planos aleatorio sin repetir el actual (montaje GT4). */
    int prev = s_menuShot;
    s_menuShot = GetRandomValue(0, MENU_SHOT_N - 1);
    if (s_menuShot == prev) s_menuShot = (s_menuShot + 1) % MENU_SHOT_N;
    s_menuShotT = 0.0f;
    s_menuCut = 0.0f;
}

static void MenuShowcaseUpdate(float dt)
{
    MenuShowcaseEnsure();
    s_menuShowYaw += dt * 0.22f;          /* turntable lento, tipo GT4 */
    if (s_menuCut < 1.0f) s_menuCut = fminf(1.0f, s_menuCut + dt / 0.45f);
    s_menuShotT += dt;
    if (s_menuShotT >= kShots[s_menuShot].dur) {
        /* Ciclo completo de planos -> coche siguiente del catalogo. */
        if (s_menuShot == MENU_SHOT_N - 1) {
            for (int k = 1; k <= MODEL_COUNT; k++) {
                int next = (s_menuShowIdx < 0) ? 0 : (s_menuShowIdx + k) % MODEL_ARRAY_CAP;
                if (next == s_menuShowIdx) break;
                if (MenuShowcaseLoadAt(next)) break;
            }
        }
        MenuShowcaseNextShot();
    }
}

static void MenuDrawShowcase(void)
{
    if (!s_menuShowHas) return;
    const ModelSlot *sl = &s_menuShow[s_menuShowIdx];
    if (!sl->loaded) return;
    const MenuShot *sh = &kShots[s_menuShot];
    /* Dolly del plano: progreso suavizado (ease in-out) de inicio a fin. */
    float t = s_menuShotT / sh->dur;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    float e = t * t * (3.0f - 2.0f * t);
    float az = sh->az0 + (sh->az1 - sh->az0) * e + 0.02f * sinf((float)GetTime() * 0.5f);
    float el = sh->el0 + (sh->el1 - sh->el0) * e;
    float dist = sh->d0 + (sh->d1 - sh->d0) * e;
    Vector3 tgt = { -0.55f, sh->ty, 0.0f };
    Camera3D cam = {
        { tgt.x + sinf(az) * cosf(el) * dist,
          tgt.y + sinf(el) * dist,
          tgt.z + cosf(az) * cosf(el) * dist },
        tgt, { 0.0f, 1.0f, 0.0f }, sh->fov, 0
    };
    BeginMode3D(cam);
    DrawPlane((Vector3){ 0, -0.05f, 0 }, (Vector2){ 80, 80 }, (Color){ 11, 11, 15, 255 });
    /* Podio: disco fino con la cara superior a la altura de las ruedas. */
    DrawCylinder((Vector3){ 0, -0.025f, 0 }, 3.6f, 3.6f, 0.05f, 56, (Color){ 22, 22, 29, 255 });
    DrawCylinderWires((Vector3){ 0, -0.025f, 0 }, 3.6f, 3.6f, 0.05f, 56,
                      Fade(UI_ACCENT, 0.08f));
    rlPushMatrix();
    rlTranslatef(0.0f, 0.55f, 0.0f);   /* mismo anclaje que la seleccion de coche */
    rlRotatef(s_menuShowYaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
    rlScalef(sl->scale, sl->scale, sl->scale);
    ModelDrawBody(sl, (Vector3){ sl->ox, sl->oy, sl->oz }, WHITE);
    ModelDrawWheels((ModelSlot *)sl, (Vector3){ sl->ox, sl->oy, sl->oz }, 0.0f, 0.0f, 0.0f, 0.0f);
    TuningDraw(sl);
    rlPopMatrix();
    EndMode3D();
}

/* Fundido de corte entre planos: entra desde negro y queda limpio.
   El triángulo anterior (negro->claro->negro) terminaba en negro y
   saltaba a pantalla limpia al completar: el "parpadeo" reportado. */
static float MenuDrawShowcaseCut(void)
{
    if (s_menuCut >= 1.0f) return 0.0f;
    return 1.0f - s_menuCut;
}
static bool showExitConfirm = false;
static int pauseLine = PAUSE_CONTINUE;

static char frases[FRASES_MAX][FRASE_LEN];
static int fraseCount = 0;
static int fraseIdx = 0;
static bool fraseLoaded = false;

static void LoadFrases(void) {
    if (fraseLoaded) return;
    fraseLoaded = true;
    char *text = LoadFileText("assets/data/frases.txt");
    if (text == NULL) {
        TextCopy(frases[0], "Bienvenido a ShakoTan");
        fraseCount = 1;
        return;
    }
    fraseCount = 0;
    char *line = strtok(text, "\n");
    while (line != NULL && fraseCount < FRASES_MAX) {
        while (*line == ' ' || *line == '\r') line++;
        if (strlen(line) > 2) {
            TextCopy(frases[fraseCount], line);
            fraseCount++;
        }
        line = strtok(NULL, "\n");
    }
    UnloadFileText(text);
    if (fraseCount == 0) {
        TextCopy(frases[0], "Bienvenido a ShakoTan");
        fraseCount = 1;
    }
    fraseIdx = GetRandomValue(0, fraseCount - 1);
}

void UpdateLogoState(GameState *state, float dt) {
    logoTimer += dt;
    if (logoTimer >= 3.0f || IsMenuConfirmPressed()) {
        if (logoTimer < 3.0f) AudioSysUiConfirm();
        *state = GAME_STATE_MENU;
    }
}

static Texture2D s_logoTex = { 0 };
static bool s_logoTexTried = false;

static Texture2D MenuLogoGet(void) {
    if (!s_logoTexTried) {
        s_logoTexTried = true;
        if (FileExists("assets/ui/logo_menu.png"))
            s_logoTex = LoadTexture("assets/ui/logo_menu.png");
    }
    return s_logoTex;
}

/* Logo de imagen (propuesta A). Dibuja centrado en cx con ancho w y
   devuelve true; false si no hay textura (fallback al logo de texto). */
static bool MenuLogoDraw(int cx, int y, float w) {
    Texture2D t = MenuLogoGet();
    if (t.id == 0) return false;
    float h = w * (float)t.height / (float)t.width;
    Rectangle src = { 0.0f, 0.0f, (float)t.width, (float)t.height };
    Rectangle dst = { (float)cx - w / 2.0f, (float)y, w, h };
    DrawTexturePro(t, src, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
    return true;
}

void DrawLogoState(void) {
    UIDrawMenuBackground();
    float s = UIGetScale();
    int sw = GetScreenWidth();
    float pulse = UIGetPulse();
    (void)pulse;
    if (!MenuLogoDraw(sw/2, (int)(160*s), 620.0f*s))
        UIDrawLogo("SHAKOTAN", "JUEGO DE CARRERAS ARCADE", sw/2, (int)(210*s), 64*s, 20*s);
    UIDrawFooter("[ENTER] Continuar");
}

void UpdateMenuState(GameState *state) {
    LoadFrases();
    MenuShowcaseUpdate(GetFrameTime());
    if (showExitConfirm) {
        if (IsMenuConfirmPressed()) { *state = GAME_STATE_QUIT; }
        if (IsKeyPressed(KEY_ESCAPE)) { AudioSysUiBack(); showExitConfirm = false; }
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) { showExitConfirm = true; return; }
    if (IsMenuDownPressed()) { currentMainLine = (currentMainLine+1) % MAIN_MENU_COUNT; AudioSysUiNavigate(); }
    if (IsMenuUpPressed())   { currentMainLine = (currentMainLine-1+MAIN_MENU_COUNT) % MAIN_MENU_COUNT; AudioSysUiNavigate(); }
    if (IsMenuConfirmPressed()) {
        AudioSysUiConfirm();
        fraseIdx = GetRandomValue(0, fraseCount-1);
        switch (currentMainLine) {
            case MAIN_MENU_STORY:      *state = GAME_STATE_STORY; break;
            case MAIN_MENU_QUICK_RACE: *state = GAME_STATE_MODE_SELECT; break;
            case MAIN_MENU_GARAGE:     *state = GAME_STATE_GARAGE; break;
            case MAIN_MENU_EXTRAS:     *state = GAME_STATE_EXTRAS; break;
            case MAIN_MENU_OPTIONS:    *state = GAME_STATE_OPTIONS; break;
            case MAIN_MENU_EXIT:       *state = GAME_STATE_QUIT; break;
            default:                   break;
        }
    }
}

void DrawMenuState(void) {
    /* Vitrina GT: fondo nocturno (citynight.png, OGA CC0) -> 3D ->
       banda de lectura -> UI. Un solo elemento dominante: el coche
       (CONTRATO-UI §1.1); el cielo del PNG queda sobre el horizonte
       del podio y el velo 0.52 mantiene el contraste del menu. */
    MenuShowcaseEnsure();
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    float pulse = UIGetPulse(), time = (float)GetTime();

    UIDrawMenuBackground();
    MenuDrawShowcase();
    {
        float cut = MenuDrawShowcaseCut();
        if (cut > 0.0f) DrawRectangle(0, 0, sw, sh, Fade(BLACK, cut));
    }

    /* Banda de lectura izquierda: el menu vive en el tercio izquierdo,
       el coche respira en los dos tercios derechos (regla de tercios). */
    int bandW = (int)(370 * s);
    for (int x = 0; x < bandW; x += 8) {
        float a = 0.82f * (1.0f - (float)x / (float)bandW);
        DrawRectangle(x, 0, 8, sh, Fade(BLACK, a));
    }
    DrawRectangle(0, 0, (int)(3*s), sh, Fade(UI_ACCENT, 0.55f));

    /* Logo compacto arriba-izquierda (la caratula viva es el coche). */
    if (!MenuLogoDraw((int)(178*s), (int)(26*s), 300.0f*s))
        UIDrawLogo("SHAKOTAN", "ARCADE RACING", (int)(178*s), (int)(26*s), 30*s, 10*s);

    /* Frase rotatoria (frases.txt) bajo el logo, discreta. */
    char frase[FRASE_LEN + 4];
    snprintf(frase, sizeof(frase), "%s", frases[fraseIdx]);
    int fraseFont = (int)(12*s);
    int maxFraseW = bandW - (int)(56*s);
    while (frase[0] && UIMeasureText(frase, fraseFont) > maxFraseW) {
        int len = (int)strlen(frase);
        frase[len - 1] = '\0';
    }
    UIText(frase, (int)(34*s), (int)(104*s), fraseFont, Fade(WHITE, 0.55f));

    /* Menu: items Teko con barra de acento; la descripcion solo del item
       activo (progressive disclosure, CONTRATO-UI §1.6). */
    const char *labels[] = {"MODO HISTORIA","CARRERA RAPIDA","TALLER","EXTRAS","OPCIONES","SALIR"};
    const char *descs[] = {"Campana por capitulos: la noche y sus retos","Elige modo, pista y condiciones","Piezas, pintura y vinilos con tu dinero","Estadisticas, codigos, creditos","Video, audio, controles","Cerrar el juego"};
    int listX = (int)(44*s);
    int startY = (int)(150*s);
    int rowStep = (int)(46*s);
    for (int i = 0; i < MAIN_MENU_COUNT; i++) {
        int y = startY + i * rowStep;
        bool sel = (i == currentMainLine);
        bool isExit = (i == MAIN_MENU_EXIT);
        Color mark = isExit ? UI_DANGER : UI_ACCENT;
        if (sel) {
            DrawRectangle(listX - (int)(14*s), y + (int)(2*s),
                          (int)(4*s), (int)(30*s), mark);
            DrawRectangle(listX - (int)(14*s), y + (int)(2*s),
                          (int)(240*s), (int)(30*s), Fade(mark, 0.10f + pulse * 0.07f));
            int arrowOff = (int)(sinf(time*6.0f)*3.0f*s);
            UITextMenu(">>", listX - (int)(44*s) + arrowOff, y, (int)(30*s), mark);
        }
        Color c = sel ? RAYWHITE : Fade(LIGHTGRAY, 0.72f);
        int fs = (int)(sel ? 30 : 27);
        UITextMenu(labels[i], listX, y, (int)(fs*s), c);
        if (sel)
            UIText(descs[i], listX, y + (int)(30*s), (int)(11*s), Fade(WHITE, 0.60f));
    }

    /* Ficha del coche en vitrina, abajo-derecha (Orbitron). */
    if (s_menuShowHas && s_menuShowName[0]) {
        float cutIn = s_menuCut;
        int alpha = (int)(255.0f * (cutIn < 0.25f ? cutIn / 0.25f : 1.0f));
        int nx = sw - (int)(36*s) - UIMeasureTech(s_menuShowName, (int)(24*s));
        int ny = sh - (int)(92*s);
        UITextTech(s_menuShowName, nx + (int)(2*s), ny + (int)(2*s), (int)(24*s), Fade(BLACK, (float)alpha * 0.8f));
        UITextTech(s_menuShowName, nx, ny, (int)(24*s), Fade(RAYWHITE, (float)alpha));
        char tag[32];
        snprintf(tag, sizeof(tag), "MODELO %02d/16", s_menuShowIdx + 1);
        UIText(tag, sw - (int)(36*s) - UIMeasureText(tag, (int)(11*s)),
               ny + (int)(30*s), (int)(11*s), Fade(UI_ACCENT, (float)alpha * 0.9f));
    }

    if (showExitConfirm) {
        DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.75f));
        int bw = (int)(350*s), bh = (int)(130*s), bx = (sw-bw)/2, by = (sh-bh)/2;
        DrawRectangle(bx, by, bw, bh, UI_BG_PANEL);
        DrawRectangle(bx, by, bw, (int)(4*s), UI_DANGER);
        DrawRectangleLines(bx, by, bw, bh, Fade(UI_DANGER, 0.7f));
        UITextDisplay("SALIR DEL JUEGO", bx+bw/2-(int)(80*s), by+(int)(18*s), (int)(20*s), UI_ACCENT);
        UIText("Se perdera el progreso no guardado.", bx+bw/2-(int)(130*s), by+(int)(50*s), (int)(13*s), LIGHTGRAY);
        UIText("[ENTER] Salir    [ESC] Cancelar", bx+bw/2-(int)(120*s), by+(int)(85*s), (int)(13*s), LIME);
    }

    UIDrawFooter("[FLECHAS] Navegar    [ENTER] Seleccionar    [ESC] Salir");
}

void UpdatePauseState(GameState *state, bool *restart) {
    if (IsGameplayExitPressed()) {
        AudioSysUiConfirm();
        *state = GAME_STATE_GAMEPLAY;
        return;
    }
    if (IsMenuDownPressed()) { pauseLine = (pauseLine + 1) % PAUSE_MENU_COUNT; AudioSysUiNavigate(); }
    if (IsMenuUpPressed())   { pauseLine = (pauseLine - 1 + PAUSE_MENU_COUNT) % PAUSE_MENU_COUNT; AudioSysUiNavigate(); }
    if (IsMenuConfirmPressed()) {
        AudioSysUiConfirm();
        switch (pauseLine) {
            case PAUSE_CONTINUE:
                *state = GAME_STATE_GAMEPLAY;
                break;
            case PAUSE_RESTART:
                *restart = true;
                *state = GAME_STATE_GAMEPLAY;
                break;
            case PAUSE_OPTIONS:
                /* peticion admin: opciones alcanzable desde pausa, y al
                   salir vuelve aqui (no al menu principal) */
                OptionsSetReturnState(GAME_STATE_PAUSE);
                *state = GAME_STATE_OPTIONS;
                break;
            case PAUSE_MENU:
                *state = GAME_STATE_MENU;
                break;
            default:
                break;
        }
    }
}

void DrawPauseState(void) {
    int sw = GetScreenWidth();
    /* U13: pausa escalada (antes fija: el cheat-sheet se cortaba en
       ventanas pequenas) */
    float ps = UIGetScale();
    /* Renovacion (peticion admin): tarjeta lateral izquierda con banda de
       acento, items Teko alineados a la izquierda y contexto a la derecha;
       la hoja de controles pasa a la banda inferior a dos columnas. */
    int cardW = (int)(300 * ps), cardH = (int)(296 * ps);
    int cardX = (int)(70 * ps), cardY = (int)(96 * ps);
    UITextDisplay("PAUSA", cardX, (int)(34 * ps), (int)(44 * ps), UI_ACCENT);
    DrawRectangle(cardX, (int)(84 * ps), cardW, (int)(3 * ps), UI_ACCENT);
    Rectangle card = { (float)cardX, (float)cardY,
                       (float)cardW, (float)cardH };
    DrawRectangleRec(card, (Color){ 8, 9, 13, 215 });
    DrawRectangle(cardX, cardY, (int)(4 * ps), cardH, UI_ACCENT);
    DrawRectangleLinesEx(card, 1.0f, Fade(UI_ACCENT_DIM, 0.8f));

    const char *labels[] = { "CONTINUAR", "REINICIAR PISTA", "OPCIONES",
                             "MENU PRINCIPAL" };
    const char *hints[] = { "volver a la carrera", "misma pista, misma condicion",
                            "pantalla, audio, controles", "abandonar la carrera" };
    int startY = cardY + (int)(22 * ps);
    int rowH = (int)(62 * ps);
    for (int i = 0; i < PAUSE_MENU_COUNT; i++) {
        int y = startY + i * rowH;
        bool isSel = (i == pauseLine);
        if (isSel) {
            DrawRectangle(cardX + (int)(8 * ps), y - (int)(8 * ps),
                          cardW - (int)(16 * ps), rowH - (int)(4 * ps),
                          Fade(UI_ACCENT, 0.14f));
            UIText(">", cardX + (int)(14 * ps), y + (int)(8 * ps),
                   (int)(22 * ps), UI_ACCENT);
        }
        UITextMenu(labels[i], cardX + (int)(44 * ps), y, (int)(24 * ps),
                   isSel ? UI_ACCENT : LIGHTGRAY);
        if (isSel)
            UIText(hints[i], cardX + (int)(44 * ps), y + (int)(28 * ps),
                   (int)(12 * ps), Fade(UI_ACCENT_SOFT, 0.95f));
    }

    /* contexto: objetivo de campana y reto armado, a la derecha de la tarjeta */
    {
        int ox = cardX + cardW + (int)(26 * ps);
        int oy = cardY + (int)(6 * ps);
        const CapituloDef *cur = CapitulosCurrent();
        if (cur != NULL)
            UIText(TextFormat("OBJETIVO: %.44s", cur->titulo),
                   ox, oy, (int)(14 * ps), SKYBLUE);
        else
            UIText("CAMPANA COMPLETADA - la montana es tuya",
                   ox, oy, (int)(14 * ps), LIME);
        /* Pulido del bucle: el sprint armado tambien se recuerda en pausa */
        const EventoDef *aev = EventosArmada();
        if (aev != NULL && strcmp(aev->pista, TrackName(TrackCurrent())) == 0) {
            int mn = (int)(aev->objetivo / 60.0f);
            float sc = aev->objetivo - 60.0f * mn;
            UIText(TextFormat("RETO ARMADO: %.32s - objetivo %d:%05.2f",
                              aev->desc[0] ? aev->desc : aev->id, mn, sc),
                   ox, oy + (int)(22 * ps), (int)(14 * ps), UI_ACCENT);
        }
        /* Hito 9: clasificacion del campeonato en pausa (fechas puntuadas) */
        if (ChampFechaCount() > 0 && ChampDoneCount() > 0) {
            int cy2 = oy + (int)(44 * ps);
            UIText(TextFormat("CAMPEONATO: %d pts (%d/%d fechas)",
                              ChampTotal(), ChampDoneCount(),
                              ChampFechaCount()),
                   ox, cy2, (int)(14 * ps), GOLD);
            for (int i = 0; i < ChampFechaCount(); i++) {
                const LigaEntry *le = LigaGet(i);
                UIText(TextFormat("Fecha %d - %.30s: %s %d pts", i + 1,
                                  le ? le->pista : "?",
                                  ChampFechaDone(i) ? "OK " : "-- ",
                                  ChampFechaPoints(i)),
                       ox + (int)(10 * ps), cy2 + (int)(20 * ps) + i * (int)(18 * ps),
                       (int)(12 * ps),
                       ChampFechaDone(i) ? Fade(GOLD, 0.95f) : GRAY);
            }
        }
    }
    /* cheat-sheet de controles (U2): banda inferior a dos columnas.
       Tanda 0.2 (peticion admin): UN solo pie de pagina. Antes esta banda
       y UIDrawFooter (H-50) se solapaban: la navegacion vive aqui dentro. */
    {
        int cy = GetScreenHeight() - (int)(120 * ps);
        int bandH = (int)(96 * ps);
        DrawRectangle(0, cy, sw, bandH, (Color){ 8, 9, 13, 190 });
        DrawRectangle(0, cy, sw, 1, (Color){ 90, 90, 110, 255 });
        int x1 = (int)(70 * ps);
        int x2 = x1 + sw / 2 - (int)(40 * ps);
        int fs = (int)(14 * ps);
        int lh = (int)(22 * ps);
        UIText("[ENTER] Seleccionar      [ESC] Continuar",
               x2, cy + (int)(14 * ps) + lh, fs, Fade(UI_ACCENT_SOFT, 0.95f));
        UIText("W/S A/D conducir      ESPACIO freno de mano      SHIFT nitro",
               x1, cy + (int)(14 * ps), fs, LIGHTGRAY);
        UIText("R reset      C color      TAB modelo      M pasar cancion",
               x1, cy + (int)(14 * ps) + lh, fs, LIGHTGRAY);
        UIText("F1 telemetria      F9 marcar bug      F10 volcar bugs      F7 uv-flip",
               x1, cy + (int)(14 * ps) + 2 * lh, fs, LIGHTGRAY);
        UIText("1-9/0 pista      PG-UP/DN escala      HOME/END altura      INS/DEL giro",
               x2, cy + (int)(14 * ps), fs, LIGHTGRAY);
    }
}

static bool s_creditsOpen = false;
static bool s_eventosOpen = false;
static int s_eventosSel = 0;
static float s_eventosScroll = 0.0f;
static bool s_statsOpen = false;
static bool s_codeOpen = false;
static char s_codeBuf[CODIGO_INPUT_MAX + 1];
static char s_codeMsg[96];
static bool s_codeMsgOk = false;
static bool s_ligaOpen = false;
static int s_ligaSel = 0;
/* Scroll de la liga: con LIGA_MAX=16 rivales la lista desbordaria 540 px
   (106 + 16*28 + 40 = 594); la ventana sigue a la seleccion. */
static float s_ligaScroll = 0.0f;
static int s_creditsTop = 0;
static float s_creditsRepeat = 0.0f;

/* A8: tutoriales de sistemas (escenas del motor de dialogos). */
static bool s_tutOpen = false;
static int s_tutSel = 0;
static const char *kTutNames[3] = {
    "EL TALLER: pestanas y compras",
    "TUNING: ajustes por coche",
    "LIGA NOCTURNA: duelos y SP",
};
static const char *kTutScenes[3] = {
    "assets/dialogos/tutorial_garage.txt",
    "assets/dialogos/tutorial_tuning.txt",
    "assets/dialogos/tutorial_liga.txt",
};

#define CREDITS_VISIBLE 18

/* Segundos -> "m:ss.hh" para objetivos de eventos y records. */
static const char *FormatoReloj(float t)
{
    static char buf[16];
    if (t <= 0.0f) return "--:--";
    int min = (int)(t / 60.0f);
    snprintf(buf, sizeof(buf), "%d:%05.2f", min, t - 60.0f * min);
    return buf;
}

/* Hook de verificacion (tools/uisnap_extras): abre una subpantalla de
   EXTRAS sin input; para la pantalla de codigos permite prefijar texto
   y mensaje de feedback. screen: 0 menu, 1 eventos, 2 stats, 3 liga,
   4 codigo, 5 creditos. */
void MenuExtrasSnapOpen(int screen, const char *codePrefill, bool codeOk)
{
    s_creditsOpen = s_eventosOpen = s_statsOpen = s_codeOpen = s_ligaOpen = false;
    s_tutOpen = false;
    s_eventosSel = 0;
    s_eventosScroll = 0.0f;
    s_ligaSel = 0;
    switch (screen) {
    case 1: s_eventosOpen = true; break;
    case 2: s_statsOpen = true; break;
    case 3: s_ligaOpen = true; s_ligaSel = 0; break;
    case 4:
        s_codeOpen = true;
        s_codeBuf[0] = '\0';
        s_codeMsg[0] = '\0';
        s_codeMsgOk = false;
        if (codePrefill) {
            snprintf(s_codeBuf, sizeof(s_codeBuf), "%s", codePrefill);
            snprintf(s_codeMsg, sizeof(s_codeMsg), codeOk ?
                     "CODIGO ACEPTADO: +$500" : "CODIGO NO VALIDO");
            s_codeMsgOk = codeOk;
        }
        break;
    case 5: s_creditsOpen = true; break;
    case 6: s_tutOpen = true; s_tutSel = 0; break;
    default: break;
    }
}

void UpdateExtrasState(GameState *state) {
    EventosDisarm();
    if (s_tutOpen) {
        if (IsMenuDownPressed()) { s_tutSel = (s_tutSel + 1) % 3; AudioSysUiNavigate(); }
        if (IsMenuUpPressed())   { s_tutSel = (s_tutSel + 2) % 3; AudioSysUiNavigate(); }
        if (IsMenuConfirmPressed()) {
            AudioSysUiConfirm();
            DialogUiSetReturnState(GAME_STATE_EXTRAS);
            DialogUiLoad(kTutScenes[s_tutSel]);
            s_tutOpen = false;
            *state = GAME_STATE_DIALOG;
        }
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_T)) {
            AudioSysUiBack();
            s_tutOpen = false;
        }
        return;
    }
    if (s_ligaOpen) {
        int n = LigaCount();
        if (IsMenuDownPressed() && n > 0) { s_ligaSel = (s_ligaSel + 1) % n; AudioSysUiNavigate(); }
        if (IsMenuUpPressed() && n > 0)   { s_ligaSel = (s_ligaSel - 1 + n) % n; AudioSysUiNavigate(); }
        if (IsMenuConfirmPressed() && n > 0 && s_ligaSel < n) {
            const LigaEntry *e = LigaGet(s_ligaSel);
            for (int i = 0; i < TrackCount(); i++) {
                if (strcmp(TrackName(i), e->pista) == 0) {
                    AudioSysUiConfirm();
                    TrackSelect(i);
                    *state = GAME_STATE_CAR_SELECT;
                    return;
                }
            }
        }
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_L)) {
            AudioSysUiBack();
            s_ligaOpen = false;
        }
        return;
    }
    if (s_statsOpen) {
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_S)) {
            AudioSysUiBack();
            s_statsOpen = false;
        }
        return;
    }
    if (s_eventosOpen) {
        int nev = EventosCount();
        if (nev > 0) {
            if (IsMenuDownPressed()) { s_eventosSel = (s_eventosSel + 1) % nev; AudioSysUiNavigate(); }
            if (IsMenuUpPressed())   { s_eventosSel = (s_eventosSel - 1 + nev) % nev; AudioSysUiNavigate(); }
            if (IsMenuConfirmPressed()) {
                const EventoDef *ev = EventosGet(s_eventosSel);
                for (int i = 0; i < TrackCount(); i++) {
                    if (strcmp(TrackName(i), ev->pista) == 0) {
                        AudioSysUiConfirm();
                        QrSetStoryRun(false);
                        EventosArm(ev->id);
                        TrackSelect(i);
                        s_eventosOpen = false;
                        *state = GAME_STATE_CAR_SELECT;
                        return;
                    }
                }
            }
        }
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_E)) {
            AudioSysUiBack();
            s_eventosOpen = false;
        }
        return;
    }
    if (s_codeOpen) {
        int ch = GetCharPressed();
        while (ch > 0) {
            if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) {
                int n = (int)strlen(s_codeBuf);
                if (n < CODIGO_INPUT_MAX) {
                    s_codeBuf[n] = (char)ch;
                    s_codeBuf[n + 1] = '\0';
                    s_codeMsg[0] = '\0';
                }
            }
            ch = GetCharPressed();
        }
        if (IsKeyPressed(KEY_BACKSPACE) && s_codeBuf[0])
            s_codeBuf[strlen(s_codeBuf) - 1] = '\0';
        if (IsMenuConfirmPressed()) {
            s_codeMsgOk = CodigosRedeem(s_codeBuf, s_codeMsg, (int)sizeof(s_codeMsg));
            if (s_codeMsgOk) s_codeBuf[0] = '\0';
        }
        /* BACKSPACE solo borra; G es una letra mas del codigo: se sale con
           ESC (o con G solo si el buffer esta vacio) */
        if (IsKeyPressed(KEY_ESCAPE) || (IsKeyPressed(KEY_G) && s_codeBuf[0] == '\0')) {
            AudioSysUiBack();
            s_codeOpen = false;
        }
        return;
    }
    if (!s_creditsOpen) {
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
            AudioSysUiBack();
            *state = GAME_STATE_MENU;
        }
        if (IsKeyPressed(KEY_C)) {
            if (CreditsCount() <= 0) CreditsLoad("assets/data/creditos.txt");
            s_creditsOpen = true;
            s_creditsTop = 0;
        }
        if (IsKeyPressed(KEY_E)) {
            s_eventosOpen = true;
            s_eventosSel = 0;
        }
        if (IsKeyPressed(KEY_S))
            s_statsOpen = true;
        if (IsKeyPressed(KEY_T)) {
            s_tutOpen = true;
            s_tutSel = 0;
        }
        if (IsKeyPressed(KEY_L)) {
            s_ligaOpen = true;
            s_ligaSel = 0;
        }
        if (IsKeyPressed(KEY_G)) {
            s_codeOpen = true;
            s_codeBuf[0] = '\0';
            s_codeMsg[0] = '\0';
        }
        if (IsMenuConfirmPressed()) {
            /* H6: repite la intro del ultimo capitulo completado (recap);
               si no hay ninguno, la intro general. */
            char escena[160] = "assets/dialogos/intro.txt";
            const CapituloDef *cur = CapitulosCurrent();
            if (cur != NULL) {
                int idx = (int)(cur - CapitulosGet(0));
                if (idx > 0 && CapitulosGet(idx - 1)->intro[0] != '\0')
                    snprintf(escena, sizeof(escena), "%s",
                             CapitulosGet(idx - 1)->intro);
            } else if (CapitulosCount() > 0) {
                snprintf(escena, sizeof(escena), "%s",
                         CapitulosGet(CapitulosCount() - 1)->intro);
            }
            DialogUiSetReturnState(GAME_STATE_EXTRAS);
            DialogUiLoad(escena);
            *state = GAME_STATE_DIALOG;
        }
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE) || IsKeyPressed(KEY_C)) {
        AudioSysUiBack();
        s_creditsOpen = false;
        return;
    }
    int max = CreditsCount() - CREDITS_VISIBLE;
    if (max < 0) max = 0;
    float dt = GetFrameTime();
    s_creditsRepeat -= dt;
    int dir = 0;
    if (IsMenuDownPressed() || IsKeyPressed(KEY_PAGE_DOWN)) dir = 1;
    else if (IsMenuUpPressed() || IsKeyPressed(KEY_PAGE_UP)) dir = -1;
    else if (IsKeyDown(KEY_DOWN) && s_creditsRepeat <= 0.0f) { dir = 1; s_creditsRepeat = 0.06f; }
    else if (IsKeyDown(KEY_UP) && s_creditsRepeat <= 0.0f) { dir = -1; s_creditsRepeat = 0.06f; }
    if (dir != 0) {
        s_creditsTop += dir * (IsKeyDown(KEY_LEFT_SHIFT) ? 8 : 1);
        if (s_creditsTop < 0) s_creditsTop = 0;
        if (s_creditsTop > max) s_creditsTop = max;
    }
}

void DrawExtrasState(void) {
    float s = UIGetScale();
    if (s_tutOpen) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){ 8, 8, 12, 245 });
        UIText("TUTORIALES DE SISTEMAS",
               sw/2 - UIMeasureText("TUTORIALES DE SISTEMAS", (int)(26*s))/2,
               (int)(20*s), (int)(26*s), UI_ACCENT);
        int y = (int)(90*s);
        for (int i = 0; i < 3; i++) {
            bool sel = (i == s_tutSel);
            if (sel)
                UIText(">", (int)(90*s), y, (int)(18*s), UI_ACCENT);
            UIText(kTutNames[i], (int)(120*s), y, (int)(18*s),
                   sel ? UI_ACCENT : RAYWHITE);
            y += (int)(44*s);
        }
        y += (int)(20*s);
        UIText("Cada tutorial es una escena de dialogo del motor de historia.",
               (int)(90*s), y, (int)(14*s), SKYBLUE);
        UIDrawFooter("[ARRIBA/ABAJO] elegir   [ENTER] ver   [T/ESC] Volver");
        return;
    }
    if (s_ligaOpen) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){ 8, 8, 12, 245 });
        UIText("LIGA NOCTURNA",
               sw/2 - UIMeasureText("LIGA NOCTURNA", (int)(26*s))/2,
               (int)(20*s), (int)(26*s), UI_ACCENT);
        int y = (int)(70*s);
        char buf[160];
        int n = LigaCount(), done = LigaDoneCount();
        snprintf(buf, sizeof(buf), "TEMPORADA: %d/%d rivales vencidos", done, n);
        UIText(buf, (int)(24*s), y, (int)(18*s), done >= n && n > 0 ? LIME : UI_ACCENT);
        y += (int)(36*s);
        float viewTop = (70.0f + 36.0f) * s;
        float viewBot = (float)sh - 40.0f * s;
        float rowH = 28.0f * s;
        int sel = (s_ligaSel >= 0 && s_ligaSel < n) ? s_ligaSel : 0;
        float selTop = viewTop + (float)sel * rowH - s_ligaScroll;
        if (selTop < viewTop) s_ligaScroll -= viewTop - selTop;
        if (selTop + rowH > viewBot) s_ligaScroll += selTop + rowH - viewBot;
        float maxScroll = ((float)n * rowH + 56.0f * s) - (viewBot - viewTop);
        if (maxScroll < 0.0f) maxScroll = 0.0f;
        if (s_ligaScroll < 0.0f) s_ligaScroll = 0.0f;
        if (s_ligaScroll > maxScroll) s_ligaScroll = maxScroll;
        for (int i = 0; i < n; i++) {
            const LigaEntry *e = LigaGet(i);
            float ty = viewTop + (float)i * rowH - s_ligaScroll;
            if (ty > viewBot || ty + rowH < viewTop) continue;
            y = (int)ty;
            if (i == s_ligaSel)
                UIText(">", (int)(24*s), y, (int)(16*s), UI_ACCENT);
            snprintf(buf, sizeof(buf), "%d. %s", i + 1, e->nombre);
            UIText(buf, (int)(40*s), y, (int)(16*s),
                   e->done ? LIME : (i == s_ligaSel ? UI_ACCENT : RAYWHITE));
            snprintf(buf, sizeof(buf), "%s", e->pista);
            UIText(buf, (int)(260*s), y, (int)(14*s), GRAY);
            float best = SaveGetBestRecordForTrack(e->pista);
            if (best > 0.0f) {
                int min = (int)(best / 60.0f);
                snprintf(buf, sizeof(buf), "%d:%05.2f", min, best - 60.0f * min);
                UIText(buf, (int)(430*s), y, (int)(14*s), LIGHTGRAY);
            }
            UIText(e->done ? "[VENCIDO]" : "[PENDIENTE]", (int)(530*s), y,
                   (int)(14*s), e->done ? LIME : (Color){ 255, 90, 90, 255 });
        }
        y += (int)(16*s);
        if (n > 0 && done >= n)
            UIText("CAMPEON DE LA TEMPORADA. La montana es tuya.",
                   (int)(24*s), y, (int)(15*s), LIME);
        else
            UIText("Vence el duelo de cada pista para subir en la liga.",
                   (int)(24*s), y, (int)(14*s), SKYBLUE);
        UIDrawFooter("[ARRIBA/ABAJO] elegir   [ENTER] correr   [L/ESC] Volver");
        return;
    }
    if (s_statsOpen) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){ 8, 8, 12, 245 });
        UIText("ESTADISTICAS",
               sw/2 - UIMeasureText("ESTADISTICAS", (int)(26*s))/2,
               (int)(20*s), (int)(26*s), UI_ACCENT);
        int y = (int)(70*s);
        char buf[160];
        int nev = EventosCount();
        int hev = 0;
        for (int i = 0; i < nev; i++)
            if (EventosGet(i)->done) hev++;
        snprintf(buf, sizeof(buf), "Dinero: $%d    Slot: %d/%d",
                 SaveGetMoney(), SaveGetSlot() + 1, SaveSlotCount());
        UIText(buf, (int)(24*s), y, (int)(18*s), UI_ACCENT);
        y += (int)(30*s);
        snprintf(buf, sizeof(buf), "Vueltas totales: %d", CapitulosTotalLaps());
        UIText(buf, (int)(24*s), y, (int)(16*s), RAYWHITE);
        y += (int)(24*s);
        snprintf(buf, sizeof(buf), "Campana: %d/%d capitulos    Eventos: %d/%d",
                 CapitulosDoneCount(), CapitulosCount(), hev, nev);
        UIText(buf, (int)(24*s), y, (int)(16*s), RAYWHITE);
        y += (int)(24*s);
        snprintf(buf, sizeof(buf), "Liga nocturna: %d/%d rivales    Codigos: %d/%d canjeados",
                 LigaDoneCount(), LigaCount(), CodigosDoneCount(), CodigosCount());
        UIText(buf, (int)(24*s), y, (int)(16*s), RAYWHITE);
        y += (int)(36*s);
        UIText("RECORDS POR PISTA", (int)(24*s), y, (int)(16*s), SKYBLUE);
        y += (int)(26*s);
        for (int i = 0; i < TrackCount(); i++) {
            float best = SaveGetBestRecordForTrack(TrackName(i));
            char tbuf[16];
            if (best > 0.0f) {
                int min = (int)(best / 60.0f);
                snprintf(tbuf, sizeof(tbuf), "%d:%05.2f", min, best - 60.0f * min);
            } else {
                snprintf(tbuf, sizeof(tbuf), "--:--");
            }
            snprintf(buf, sizeof(buf), "%-24s %s", TrackName(i), tbuf);
            UIText(buf, (int)(24*s), y, (int)(15*s), best > 0.0f ? LIGHTGRAY : GRAY);
            y += (int)(22*s);
        }
        UIDrawFooter("[S/ESC] Volver");
        return;
    }
    if (s_eventosOpen) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){ 8, 8, 12, 245 });
        UIText("EVENTOS SANDBOX",
               sw/2 - UIMeasureText("EVENTOS SANDBOX", (int)(26*s))/2,
               (int)(20*s), (int)(26*s), UI_ACCENT);
        int nev = EventosCount();
        if (nev <= 0) {
            UIText("no hay eventos (assets/data/eventos.txt)",
                   (int)(24*s), (int)(70*s), (int)(14*s), GRAY);
        }
        /* F1: scroll auto-siguiente; con 16+ eventos la lista desborda la
           pantalla y sin scroll los ultimos eslabones eran inalcanzables. */
        float viewTop = 70.0f * s;
        float viewBot = (float)sh - 40.0f * s;
        float top[EVENTO_MAX];
        float cy = 70.0f * s;
        for (int i = 0; i < nev && i < EVENTO_MAX; i++) {
            top[i] = cy;
            cy += (44.0f + (!EventosReqCumplido(EventosGet(i)) ? 20.0f : 0.0f)) * s;
        }
        float hintY = cy + 10.0f * s;
        float contentBot = hintY + 18.0f * s;
        int sel = (s_eventosSel >= 0 && s_eventosSel < nev) ? s_eventosSel : 0;
        if (top[sel] - s_eventosScroll < viewTop)
            s_eventosScroll = top[sel] - viewTop;
        if (top[sel] + 48.0f * s - s_eventosScroll > viewBot)
            s_eventosScroll = top[sel] + 48.0f * s - viewBot;
        float maxScroll = contentBot - viewBot;
        if (maxScroll < 0.0f) maxScroll = 0.0f;
        if (s_eventosScroll < 0.0f) s_eventosScroll = 0.0f;
        if (s_eventosScroll > maxScroll) s_eventosScroll = maxScroll;
        for (int i = 0; i < nev && i < EVENTO_MAX; i++) {
            const EventoDef *ev = EventosGet(i);
            float ty = top[i] - s_eventosScroll;
            if (ty > viewBot || ty + 64.0f * s < viewTop) continue;
            int y = (int)ty;
            Color tagCol = LIGHTGRAY;
            const char *tag = ev->tipo;
            if (!strcmp(ev->tipo, "duelo")) { tag = "DUELO"; tagCol = (Color){ 255, 120, 90, 255 }; }
            else if (!strcmp(ev->tipo, "tiempo")) { tag = "CRONO"; tagCol = SKYBLUE; }
            else if (!strcmp(ev->tipo, "entrega")) { tag = "ENTREGA"; tagCol = ORANGE; }
            else if (!strcmp(ev->tipo, "sprint")) { tag = "SPRINT"; tagCol = UI_ACCENT; }
            /* F1: los eventos bloqueados por requisito se muestran sin
               acento ni resaltado, con su cadena indicada. */
            bool locked = !EventosReqCumplido(ev);
            Color col = locked ? GRAY : (ev->done ? GRAY : (i == s_eventosSel ? RAYWHITE : tagCol));
            char buf[192];
            if (i == s_eventosSel && !locked) UIText(">", (int)(14*s), y, (int)(15*s), UI_ACCENT);
            snprintf(buf, sizeof(buf), "%s[%s]  %s  ($%d)",
                     locked ? "[BLOQUEADO] " : (ev->done ? "[HECHO] " : ""), tag,
                     ev->desc[0] ? ev->desc : ev->id, ev->recompensa);
            UIText(buf, (int)(24*s), y, (int)(15*s), col);
            y += (int)(20*s);
            if (!strcmp(ev->tipo, "sprint")) {
                int pct = (int)(ev->meta * 100.0f + 0.5f);
                snprintf(buf, sizeof(buf), "    %s   meta al %d%% de la ruta   objetivo %s",
                         ev->pista, pct, FormatoReloj(ev->objetivo));
            } else if (!strcmp(ev->tipo, "duelo")) {
                snprintf(buf, sizeof(buf), "    %s   rival: %s   objetivo %s",
                         ev->pista, ev->rivalName[0] ? ev->rivalName : "?",
                         FormatoReloj(ev->objetivo));
            } else {
                snprintf(buf, sizeof(buf), "    %s   objetivo %s",
                         ev->pista, FormatoReloj(ev->objetivo));
            }
            UIText(buf, (int)(24*s), y, (int)(13*s), ev->done ? GRAY : GRAY);
            y += (int)(20*s);
            if (locked) {
                snprintf(buf, sizeof(buf), "    requiere: %s",
                         ev->req[0] ? ev->req : "?");
                UIText(buf, (int)(24*s), y, (int)(13*s), GRAY);
            }
            y += (int)(24*s);
        }
        UIText("ENTER corre el evento en su pista (pasando por el garaje)",
               (int)(24*s), (int)(hintY - s_eventosScroll), (int)(13*s), SKYBLUE);
        UIDrawFooter("[ARRIBA/ABAJO] elegir   [ENTER] correr   [E/ESC] Volver");
        return;
    }
    if (s_creditsOpen) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){ 8, 8, 12, 245 });
        UIText("CREDITOS DE ASSETS",
               sw/2 - UIMeasureText("CREDITOS DE ASSETS", (int)(26*s))/2,
               (int)(20*s), (int)(26*s), UI_ACCENT);
        int y = (int)(66*s);
        int lineH = (int)(21*s);
        int n = CreditsCount();
        if (n <= 0) {
            UIText("creditos no disponibles (assets/data/creditos.txt)",
                   sw/2 - UIMeasureText("creditos no disponibles", (int)(14*s))/2,
                   sh/2, (int)(14*s), GRAY);
        } else {
            for (int k = 0; k < CREDITS_VISIBLE; k++) {
                int idx = s_creditsTop + k;
                if (idx >= n) break;
                const char *txt = CreditsLine(idx);
                if (!txt) break;
                bool hdr = CreditsLineIsHeader(idx);
                int fs = (int)((hdr ? 16.0f : 14.0f) * s);
                UIText(txt, (int)(24*s), y, fs, hdr ? UI_ACCENT : LIGHTGRAY);
                y += lineH + (hdr ? (int)(8*s) : 0);
            }
        }
        UIDrawFooter("[ARRIBA/ABAJO] scroll   [SHIFT] rapido   [C/ESC] Volver");
        return;
    }
    UIDrawOptionsBackground();
    UIDrawTitle("EXTRAS", "Estadisticas, codigos y mas", 28, 14);
    UIText("HISTORIA / CAMPANA - [ENTER] (repite la ultima intro)", 100, (int)(180*s), (int)(22*s), UI_ACCENT);
    UIText("EVENTOS SANDBOX - [E]", 100, (int)(240*s), (int)(22*s), UI_ACCENT);
    UIText("ESTADISTICAS - [S]", 100, (int)(270*s), (int)(22*s), UI_ACCENT);
    UIText("LIGA NOCTURNA - [L]", 100, (int)(300*s), (int)(22*s), UI_ACCENT);
    UIText("INGRESAR CODIGO - [G]", 100, (int)(330*s), (int)(22*s), UI_ACCENT);
    UIText("TUTORIALES DE SISTEMAS - [T]", 100, (int)(360*s), (int)(22*s), UI_ACCENT);
    UIText("CREDITOS DE ASSETS - [C]", 100, (int)(390*s), (int)(22*s), LIGHTGRAY);
    if (s_codeOpen) {
        int sw = GetScreenWidth();
        int sh = GetScreenHeight();
        DrawRectangle(0, 0, sw, sh, (Color){ 8, 8, 12, 245 });
        UIText("INGRESAR CODIGO",
               sw/2 - UIMeasureText("INGRESAR CODIGO", (int)(26*s))/2,
               (int)(20*s), (int)(26*s), UI_ACCENT);
        int y = (int)(110*s);
        UIText("Escribe el codigo (A-Z, 0-9):", (int)(24*s), y, (int)(16*s), LIGHTGRAY);
        y += (int)(34*s);
        DrawRectangleLines((int)(24*s), y, (int)(420*s), (int)(40*s), UI_ACCENT);
        float t = GetTime();
        char cursor[4];
        snprintf(cursor, sizeof(cursor), ((int)(t * 2.0f) % 2) ? "_" : " ");
        char shown[CODIGO_INPUT_MAX + 4];
        snprintf(shown, sizeof(shown), "%s%s", s_codeBuf, cursor);
        UIText(shown, (int)(34*s), y + (int)(9*s), (int)(20*s), RAYWHITE);
        y += (int)(70*s);
        if (s_codeMsg[0])
            UIText(s_codeMsg, (int)(24*s), y, (int)(16*s), s_codeMsgOk ? LIME : (Color){ 255, 90, 90, 255 });
        y += (int)(40*s);
        UIText("ENTER canjear   [BACKSPACE] borrar   [ESC] Volver", (int)(24*s), y, (int)(14*s), SKYBLUE);
        return;
    }

    /* H1/H6: progreso de la campana por capitulos */
    {
        CapitulosLoad();
        const CapituloDef *cur = CapitulosCurrent();
        char buf[160];
        snprintf(buf, sizeof(buf), "CAMPANA: %d/%d capitulos",
                 CapitulosDoneCount(), CapitulosCount());
        UIText(buf, 100, (int)(410*s), (int)(18*s), UI_ACCENT);
        if (cur) {
            snprintf(buf, sizeof(buf), "OBJETIVO ACTUAL: %s", cur->titulo);
            UIText(buf, 100, (int)(436*s), (int)(14*s), RAYWHITE);
            snprintf(buf, sizeof(buf), "vueltas totales: %d", CapitulosTotalLaps());
            UIText(buf, 100, (int)(456*s), (int)(13*s), LIGHTGRAY);
        } else {
            UIText("CAMPANA COMPLETADA. La montana es tuya.", 100,
                   (int)(436*s), (int)(14*s), LIME);
        }

        int nev = EventosCount();
        int hev = 0;
        for (int i = 0; i < nev; i++)
            if (EventosGet(i)->done) hev++;
        snprintf(buf, sizeof(buf), "EVENTOS: %d/%d completados", hev, nev);
        UIText(buf, 100, (int)(480*s), (int)(15*s), SKYBLUE);
        const EventoDef *ev = NULL;
        for (int i = 0; i < nev && !ev; i++)
            if (!EventosGet(i)->done) ev = EventosGet(i);
        if (ev) {
            snprintf(buf, sizeof(buf), "disponible: %s ($%d)",
                     ev->desc[0] ? ev->desc : ev->id, ev->recompensa);
            UIText(buf, 100, (int)(500*s), (int)(12*s), LIGHTGRAY);
        }
    }

    UIDrawFooter("[ESC] Volver");
}
/* ---- MODO HISTORIA (campana por capitulos, separada de carrera rapida) ---- */

static int s_storySel = 0;

void UpdateStoryState(GameState *state)
{
    int n = CapitulosCount();
    if (n > 0) {
        if (IsMenuDownPressed()) { s_storySel = (s_storySel + 1) % n; AudioSysUiNavigate(); }
        if (IsMenuUpPressed())   { s_storySel = (s_storySel - 1 + n) % n; AudioSysUiNavigate(); }
    }
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        AudioSysUiBack();
        *state = GAME_STATE_MENU;
        return;
    }
    if (IsMenuConfirmPressed() && n > 0) {
        AudioSysUiConfirm();
        /* Lanza la escena de intro del capitulo seleccionado (o la intro
           general si no tiene escena propia). Al cerrar entra a la
           carrera del capitulo: run de historia (capitulos/liga/dinero
           activos) sobre la pista de su trigger "record" si la tiene. */
        const CapituloDef *cap = CapitulosGet(s_storySel);
        char escena[160] = "assets/dialogos/intro.txt";
        if (cap != NULL && cap->intro[0] != '\0')
            snprintf(escena, sizeof(escena), "%s", cap->intro);
        QrSetStoryRun(true);
        if (cap != NULL && strcmp(cap->triggerTipo, "record") == 0) {
            for (int i = 0; i < TrackCount(); i++) {
                if (strcmp(TrackName(i), cap->triggerClave) == 0) {
                    TrackSelect(i);
                    break;
                }
            }
        }
        DialogUiSetReturnState(GAME_STATE_CAR_SELECT);
        DialogUiLoad(escena);
        *state = GAME_STATE_DIALOG;
    }
}

static void StoryTriggerDesc(const CapituloDef *cap, char *buf, int bufN)
{
    if (strcmp(cap->triggerTipo, "record") == 0)
        snprintf(buf, bufN, "Objetivo: record en %.60s <= %d.%02d s",
                 cap->triggerClave, cap->triggerValor / 100,
                 cap->triggerValor % 100);
    else if (strcmp(cap->triggerTipo, "dinero") == 0)
        snprintf(buf, bufN, "Objetivo: acumular $%d", cap->triggerValor);
    else if (strcmp(cap->triggerTipo, "vueltas") == 0)
        snprintf(buf, bufN, "Objetivo: completar %d vueltas", cap->triggerValor);
    else if (strcmp(cap->triggerTipo, "liga") == 0)
        snprintf(buf, bufN, "Objetivo: vencer %d rivales de la liga", cap->triggerValor);
    else
        snprintf(buf, bufN, "Objetivo: %s %d", cap->triggerTipo, cap->triggerValor);
}

void DrawStoryState(void)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    UIDrawMenuBackground();

    UIText("SHAKOTAN", sw/2 - UIMeasureText("SHAKOTAN", (int)(15*s))/2,
           (int)(26*s), (int)(15*s), LIGHTGRAY);
    UIText("MODO HISTORIA", sw/2 - UIMeasureText("MODO HISTORIA", (int)(40*s))/2,
           (int)(48*s), (int)(40*s), UI_ACCENT);

    int n = CapitulosCount();
    float pulse = UIGetPulse();
    int listX = (int)(70*s), listY = (int)(126*s), rowStep = (int)(46*s);
    int visible = 7;
    if (s_storySel < 0) s_storySel = 0;
    if (n > 0 && s_storySel >= n) s_storySel = n - 1;
    int scroll = 0;
    if (n > visible) {
        scroll = s_storySel - visible / 2;
        if (scroll < 0) scroll = 0;
        if (scroll > n - visible) scroll = n - visible;
    }
    int shown = n - scroll;
    if (shown > visible) shown = visible;
    const CapituloDef *cur = CapitulosCurrent();
    for (int row = 0; row < shown; row++) {
        int i = scroll + row;
        int y = listY + row * rowStep;
        const CapituloDef *cap = CapitulosGet(i);
        bool done = CapitulosIsDone(cap->id);
        bool isCur = (cur != NULL && strcmp(cur->id, cap->id) == 0);
        bool isSel = (i == s_storySel);
        Color marca = done ? LIME : (isCur ? UI_ACCENT : Fade(GRAY, 0.5f));
        if (isSel) {
            DrawRectangle(listX - (int)(12*s), y - (int)(9*s), (int)(560*s), (int)(40*s),
                          Fade(UI_ACCENT, 0.18f + pulse * 0.10f));
            DrawRectangle(listX - (int)(12*s), y - (int)(9*s), (int)(4*s), (int)(40*s), marca);
            DrawRectangleLines(listX - (int)(12*s), y - (int)(9*s), (int)(560*s), (int)(40*s),
                               Fade(marca, 0.55f));
            UIText(">>", listX - (int)(46*s), y, (int)(20*s), marca);
        }
        UIText(cap->titulo, listX, y, (int)(19*s),
               isSel ? RAYWHITE : (done ? Fade(LIME, 0.75f) : Fade(LIGHTGRAY, 0.75f)));
        if (done)
            UIText("COMPLETADO", listX + (int)(470*s), y + (int)(2*s), (int)(12*s), Fade(LIME, 0.9f));
        else if (isCur)
            UIText("EN CURSO", listX + (int)(470*s), y + (int)(2*s), (int)(12*s), UI_ACCENT);
        else
            UIText("PENDIENTE", listX + (int)(470*s), y + (int)(2*s), (int)(12*s), Fade(GRAY, 0.7f));
        if (isSel) {
            char tbuf[128];
            StoryTriggerDesc(cap, tbuf, sizeof(tbuf));
            UIText(tbuf, listX + (int)(14*s), y + (int)(19*s), (int)(12*s), Fade(UI_ACCENT_SOFT, 0.95f));
        }
    }

    const CapituloDef *capSel = (n > 0) ? CapitulosGet(s_storySel) : NULL;
    if (capSel != NULL) {
        const char *foot = TextFormat("[ENTER] Ver intro del capitulo   -   [ESC] Volver");
        UIText(foot, sw/2 - UIMeasureText(foot, (int)(15*s))/2, sh - (int)(36*s),
               (int)(15*s), Fade(WHITE, 0.8f));
    } else {
        UIText("Campana vacia", sw/2, sh - (int)(36*s), (int)(15*s), GRAY);
    }
}
