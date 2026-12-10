/* dialog_ui.c - pantalla de dialogo estilo visual-novel (M4). Panel inferior
   con retrato VRM, texto con wrap y opciones seleccionables. */
#define _POSIX_C_SOURCE 200809L
#include "dialog_ui.h"
#include "dialog.h"
#include "portrait.h"
#include "ui_core.h"
#include "input.h"
#include "audio_sys.h"
#include "raylib.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static DialogState s_dlg;
static bool s_loaded = false;
static char s_sceneRel[160] = "";
static GameState s_returnState = GAME_STATE_EXTRAS;
/* P5: maquina de escribir — el texto se revela caracter a caracter mientras
   el retrato "habla" (clip talking); el primer confirm lo completa. */
static float s_reveal = 0.0f;
static char s_revealNode[DIALOG_MAX_ID] = "";
static bool s_talking = false;
/* Novela visual: hablante ANTERIOR (se dibuja atenuado a la derecha mientras
   el actual habla a la izquierda) y cache de fondos 2D de la escena. */
static char s_prevSpeaker[DIALOG_MAX_ID] = "";
static char s_clipName[32] = "";
#define VN_BG_MAX 4
static struct { char name[64]; Texture2D tex; } s_bg[VN_BG_MAX];
static int s_bgCount = 0;

static Texture2D VnBackground(const char *name)
{
    for (int i = 0; i < s_bgCount; i++)
        if (strcmp(s_bg[i].name, name) == 0) return s_bg[i].tex;
    Texture2D t = { 0 };
    if (s_bgCount >= VN_BG_MAX) return t;
    if (name[0] != '\0'
        && strchr(name, '/') == NULL && strstr(name, "..") == NULL) {
        char rel[128];
        snprintf(rel, sizeof(rel), "assets/backgrounds/%s.png", name);
        t = LoadTexture(rel);
    }
    snprintf(s_bg[s_bgCount].name, sizeof(s_bg[0].name), "%s", name);
    s_bg[s_bgCount].tex = t;
    return s_bg[s_bgCount++].tex;
}

static void VnDrawCover(Texture2D bg, float veil)
{
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    if (bg.id != 0) {
        float k = (float)sw / bg.width;
        float ky = (float)sh / bg.height;
        if (ky > k) k = ky;
        float w = bg.width * k, h = bg.height * k;
        DrawTexturePro(bg,
                       (Rectangle){ 0, 0, (float)bg.width, (float)bg.height },
                       (Rectangle){ (sw - w) * 0.5f, (sh - h) * 0.5f, w, h },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
    }
    DrawRectangle(0, 0, sw, sh, Fade(BLACK, veil));
}

static float DialogRevealTarget(const DialogNode *n)
{
    return n ? (float)strlen(n->text) : 0.0f;
}

void DialogUiSetReturnState(GameState st)
{
    s_returnState = st;
}

static const char *ResolveScene(const char *rel)
{
    static char full[PATH_MAX + 192];
    char exeDir[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exeDir, sizeof(exeDir) - 1);
    if (n > 0) {
        exeDir[n] = '\0';
        char *slash = strrchr(exeDir, '/');
        if (slash) *slash = '\0';
        snprintf(full, sizeof(full), "%s/%s", exeDir, rel);
        if (FileExists(full)) return full;
        snprintf(full, sizeof(full), "%s/../%s", exeDir, rel);
        if (FileExists(full)) return full;
    }
    if (FileExists(rel)) return rel;
    return NULL;
}

void DialogUiLoad(const char *sceneRel)
{
    if (sceneRel != NULL && sceneRel[0] != '\0')
        snprintf(s_sceneRel, sizeof(s_sceneRel), "%s", sceneRel);
    const char *path = ResolveScene(s_sceneRel);
    s_loaded = false;
    if (path != NULL && DialogSceneLoad(path, &s_dlg)) {
        s_dlg.flagCount = 0;
        s_dlg.finished = false;
        s_dlg.selected = 0;
        if (s_dlg.scene.nodeCount > 0)
            DialogJump(&s_dlg, s_dlg.scene.nodes[0].id);
        s_loaded = !s_dlg.finished;
        PortraitsSetClip(s_dlg.scene.anim);
        snprintf(s_clipName, sizeof(s_clipName), "%s", s_dlg.scene.anim);
        s_prevSpeaker[0] = '\0';
        s_bgCount = 0;
        /* fondos 2D de la escena ANTES de precargar VRM: los modelos
           consumen muchos slots de textura del renderer por software y el
           fondo cargado despues falla en silencio. */
        if (s_dlg.scene.fondo[0] != '\0')
            VnBackground(s_dlg.scene.fondo);
        for (int i = 0; i < s_dlg.scene.nodeCount; i++)
            if (s_dlg.scene.nodes[i].fondo[0] != '\0')
                VnBackground(s_dlg.scene.nodes[i].fondo);
        /* A6 (#14): precarga de todos los retratos de la escena fuera del
           primer frame de dialogo (la carga sincrona de un VRM traba). */
        for (int i = 0; i < s_dlg.scene.portraitCount; i++) {
            if (s_dlg.scene.portraits[i].vrm[0] == '\0') continue;
            RenderTexture ptDummy;
            LoadPortraitVrm(s_dlg.scene.portraits[i].vrm, &ptDummy);
        }
    }
}

bool DialogUiActive(void)
{
    return s_loaded;
}

DialogState *DialogUiState(void)
{
    return s_loaded ? &s_dlg : (DialogState *)0;
}

void UpdateDialogState(GameState *state, float dt)
{
    (void)dt;
    if (!s_loaded) DialogUiLoad("assets/dialogos/intro.txt");
    if (!s_loaded) {
        if (IsKeyPressed(KEY_ESCAPE) || IsMenuConfirmPressed())
            *state = s_returnState;
        PortraitsSetTalking(false);
        PortraitsSetClip(NULL);
        return;
    }
    const DialogNode *n = DialogCurrent(&s_dlg);
    /* nuevo nodo -> reiniciar revelado, recordar el hablante anterior
       (se dibuja atenuado a la derecha) y aplicar su clip de animacion */
    if (n != NULL && strcmp(s_revealNode, n->id) != 0) {
        for (int i = 0; i < s_dlg.scene.nodeCount; i++) {
            if (strcmp(s_dlg.scene.nodes[i].id, s_revealNode) == 0) {
                snprintf(s_prevSpeaker, sizeof(s_prevSpeaker), "%s",
                         s_dlg.scene.nodes[i].speaker);
                break;
            }
        }
        snprintf(s_revealNode, sizeof(s_revealNode), "%s", n->id);
        s_reveal = 0.0f;
        const char *clip = (n->anim[0] != '\0') ? n->anim : s_dlg.scene.anim;
        if (strcmp(s_clipName, clip) != 0) {
            PortraitsSetClip(clip);
            snprintf(s_clipName, sizeof(s_clipName), "%s", clip);
        }
    }
    if (n != NULL) {
        float target = DialogRevealTarget(n);
        if (s_reveal < target) {
            s_reveal += dt * 45.0f;
            if (s_reveal > target) s_reveal = target;
        }
        s_talking = (s_reveal < target) && (n->speaker[0] != '\0');
    } else {
        s_talking = false;
    }
    PortraitsSetTalking(s_talking);
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_BACKSPACE)) {
        AudioSysUiBack();
        *state = s_returnState;
        PortraitsSetTalking(false);
        PortraitsSetClip(NULL);
        return;
    }
    if (IsMenuUpPressed()) { DialogMoveSelection(&s_dlg, -1); AudioSysUiNavigate(); }
    if (IsMenuDownPressed()) { DialogMoveSelection(&s_dlg, 1); AudioSysUiNavigate(); }
    if (IsKeyPressed(KEY_ONE) && n && n->optionCount > 0) {
        s_dlg.selected = 0;
        DialogAdvance(&s_dlg);
    }
    if (IsKeyPressed(KEY_TWO) && n && n->optionCount > 1) {
        int visible = 0;
        for (int i = 0; i <= 1 && i < n->optionCount; i++)
            if (DialogFlagActive(&s_dlg, n->options[i].cond)) visible++;
        if (visible > 1) {
            s_dlg.selected = 1;
            DialogAdvance(&s_dlg);
        }
    }
    if (IsMenuConfirmPressed()) {
        if (n != NULL && s_reveal < DialogRevealTarget(n)) {
            s_reveal = DialogRevealTarget(n);
        } else {
            AudioSysUiConfirm();
            DialogAdvance(&s_dlg);
            if (s_dlg.finished) {
                s_loaded = false;
                PortraitsSetTalking(false);
                PortraitsSetClip(NULL);
                *state = s_returnState;
            }
        }
    }
}

static int WrapTextLines(const char *text, int fontSize, int maxW,
                         char lines[][256], int maxLines)
{
    char buf[512];
    snprintf(buf, sizeof(buf), "%s", text);
    int line = 0;
    char *cur = buf;
    while (*cur != '\0' && line < maxLines) {
        int len = (int)strlen(cur);
        int fit = len;
        /* busco el mayor prefijo que quepa */
        fit = len;
        while (fit > 0 && UIMeasureText(cur, fontSize) > maxW) {
            /* recorto por la ultima palabra parcial: reduzco de a 1 char
               hasta que quepa, luego busco el ultimo espacio */
            fit--;
            char save = cur[fit];
            cur[fit] = '\0';
            int w = UIMeasureText(cur, fontSize);
            cur[fit] = save;
            (void)w;
        }
        cur[fit] = '\0';
        char *lastSpace = strrchr(cur, ' ');
        if (lastSpace != NULL && lastSpace != cur && fit < len) {
            *lastSpace = '\0';
            fit = (int)(lastSpace - cur);
        }
        snprintf(lines[line], 256, "%.255s", cur);
        line++;
        cur += fit;
        while (*cur == ' ') cur++;
    }
    return line;
}

/* Novela visual (prototipo, peticion del admin): fondo 2D a pantalla
   completa, personajes 3D ANIMADOS en primer plano (hablante grande a la
   izquierda, hablante anterior atenuado a la derecha) y caja de texto
   con placa de nombre. Los retratos VRM salen del cache de portrait.c
   (busto, clip idle/talking/pose del nodo). */
static void VnDrawChar(const char *speaker, int baseX, int sh, int drawH,
                       float alpha, bool flip)
{
    const char *vrm = DialogPortraitVrm(&s_dlg, speaker);
    if (vrm == NULL) return;
    RenderTexture pr;
    if (!LoadPortraitVrm(vrm, &pr)) return;
    float aspect = (float)pr.texture.width / (float)pr.texture.height;
    int w = (int)(drawH * aspect);
    int x = flip ? baseX - w : baseX;
    DrawTexturePro(pr.texture,
                   (Rectangle){ 0.0f, 0.0f, (float)pr.texture.width,
                                -(float)pr.texture.height },
                   (Rectangle){ (float)x, (float)(sh - drawH),
                                (float)w, (float)drawH },
                   (Vector2){ 0, 0 }, 0.0f,
                   Fade(WHITE, alpha));
}

void DrawDialogState(void)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();

    const DialogNode *n = s_loaded ? DialogCurrent(&s_dlg) : NULL;

    /* fondo 2D de la escena/nodo a pantalla completa (novela visual). */
    const char *fondo = NULL;
    if (n != NULL && n->fondo[0] != '\0') fondo = n->fondo;
    else if (s_dlg.scene.fondo[0] != '\0') fondo = s_dlg.scene.fondo;
    if (fondo != NULL)
        VnDrawCover(VnBackground(fondo), 0.30f);
    else {
        ClearBackground((Color){ 12, 12, 16, 255 });
    }

    if (!s_loaded) {
        UIText("Escena de dialogo no disponible (assets/dialogos/intro.txt)",
               sw/2 - UIMeasureText("Escena de dialogo no disponible", (int)(16*s))/2,
               sh/2, (int)(16*s), ORANGE);
        UIDrawFooter("[ESC] Volver");
        return;
    }
    if (n == NULL) {
        UIDrawFooter("[ESC] Volver");
        return;
    }

    /* U13: el panel crece con las opciones para que el texto + opciones
       no desborden por debajo (capado al alto de pantalla). */
    int panelH = (int)(200*s) + n->optionCount * (int)(24*s);
    if (panelH > sh - (int)(60*s)) panelH = sh - (int)(60*s);
    int panelY = sh - panelH - (int)(24*s);
    int panelX = (int)(40*s);
    int panelW = sw - 2 * panelX;

    /* personajes en primer plano, anclados al borde superior del panel.
       Hablante actual a la izquierda; el hablante anterior aparece a la
       derecha y atenuado para que el intercambio se lea como VN. */
    int bigH = (int)(sh * 0.66f);
    if (panelY + (int)(40*s) < bigH) bigH = panelY + (int)(40*s);
    if (n->speaker[0] != '\0')
        VnDrawChar(n->speaker, (int)(46*s), sh, bigH, 1.0f, false);
    if (s_prevSpeaker[0] != '\0'
        && strcmp(s_prevSpeaker, n->speaker) != 0)
        VnDrawChar(s_prevSpeaker, sw - (int)(46*s), sh,
                   (int)(bigH * 0.86f), 0.42f, true);

    /* caja de texto con placa de nombre. */
    DrawRectangle(panelX, panelY, panelW, panelH, Fade(BLACK, 0.78f));
    DrawRectangleLinesEx((Rectangle){ (float)panelX, (float)panelY,
                                      (float)panelW, (float)panelH },
                         1.5f, Fade(UI_ACCENT, 0.55f));
    char speaker[96];
    snprintf(speaker, sizeof(speaker), "%s",
             n->speaker[0] ? n->speaker : "(narrador)");
    speaker[0] = (char)toupper((unsigned char)speaker[0]);
    int plateH = (int)(30*s);
    int plateW = UIMeasureText(speaker, (int)(18*s)) + (int)(28*s);
    DrawRectangle(panelX + (int)(10*s), panelY - plateH + (int)(2*s),
                  plateW, plateH, Fade(BLACK, 0.85f));
    DrawRectangle(panelX + (int)(10*s), panelY - plateH + (int)(2*s),
                  (int)(4*s), plateH, UI_ACCENT);
    UIText(speaker, panelX + (int)(24*s), panelY - plateH + (int)(7*s),
           (int)(18*s), UI_ACCENT);

    int textX = panelX + (int)(24*s);
    int textW = panelX + panelW - textX - (int)(20*s);
    int dy = panelY + (int)(16*s);

    /* texto parcialmente revelado (maquina de escribir) */
    char shown[DIALOG_MAX_TEXT];
    float target = DialogRevealTarget(n);
    int shownN = (int)s_reveal;
    if (shownN > (int)target) shownN = (int)target;
    if (shownN < 0) shownN = 0;
    memcpy(shown, n->text, (size_t)shownN);
    shown[shownN] = '\0';

    char lines[6][256];
    int nl = WrapTextLines(shown, (int)(16*s), textW, lines, 6);
    for (int i = 0; i < nl; i++) {
        UIText(lines[i], textX, dy, (int)(16*s), RAYWHITE);
        dy += (int)(24*s);
    }

    if (n->optionCount > 0 && s_reveal >= target) {
        dy += (int)(8*s);
        for (int i = 0; i < n->optionCount; i++) {
            if (!DialogFlagActive(&s_dlg, n->options[i].cond)) continue;
            char opt[256];
            snprintf(opt, sizeof(opt), "%d. %s", i + 1, n->options[i].label);
            bool sel = (i == s_dlg.selected);
            UIText(opt, textX + (sel ? (int)(10*s) : 0), dy, (int)(15*s),
                   sel ? UI_ACCENT : LIGHTGRAY);
            dy += (int)(22*s);
        }
    } else if (s_reveal >= target) {
        UIText("[ENTER] continuar", panelX + panelW - (int)(170*s),
               panelY + panelH - (int)(26*s), (int)(13*s), Fade(GRAY, 0.9f));
    }
}
