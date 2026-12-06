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
        /* #14: precarga escalonada de los retratos de la escena (1 VRM por
           frame en PortraitsUpdate) para no clavar el juego al cambiar de
           hablante (~0.6 s por carga). */
        {
            const char *vrmQ[DIALOG_MAX_PORTRAITS];
            for (int i = 0; i < s_dlg.scene.portraitCount
                            && i < DIALOG_MAX_PORTRAITS; i++)
                vrmQ[i] = s_dlg.scene.portraits[i].vrm;
            PortraitsPreload(vrmQ, s_dlg.scene.portraitCount);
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
    /* nuevo nodo -> reiniciar revelado */
    if (n != NULL && strcmp(s_revealNode, n->id) != 0) {
        snprintf(s_revealNode, sizeof(s_revealNode), "%s", n->id);
        s_reveal = 0.0f;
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

void DrawDialogState(void)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    ClearBackground((Color){ 12, 12, 16, 255 });
    UIDrawTitle("HISTORIA (PROTO)", s_dlg.scene.name[0] ? s_dlg.scene.name : "intro",
                28, 14);

    if (!s_loaded) {
        UIText("Escena de dialogo no disponible (assets/dialogos/intro.txt)",
               sw/2 - UIMeasureText("Escena de dialogo no disponible", (int)(16*s))/2,
               sh/2, (int)(16*s), ORANGE);
        UIDrawFooter("[ESC] Volver");
        return;
    }

    const DialogNode *n = DialogCurrent(&s_dlg);
    if (n == NULL) {
        UIDrawFooter("[ESC] Volver");
        return;
    }

    /* U13: el panel crece con las opciones para que el texto + opciones
       no desborden por debajo (capado al alto de pantalla). */
    int panelH = (int)(210*s) + n->optionCount * (int)(22*s);
    if (panelH > sh - (int)(60*s)) panelH = sh - (int)(60*s);
    int panelY = sh - panelH - (int)(30*s);
    int panelX = (int)(40*s);
    int panelW = sw - 2 * panelX;
    DrawRectangle(panelX, panelY, panelW, panelH, Fade(BLACK, 0.72f));
    DrawRectangleLinesEx((Rectangle){ (float)panelX, (float)panelY,
                                      (float)panelW, (float)panelH },
                         1.5f, Fade(RED, 0.85f));

    /* retrato */
    const char *vrm = DialogPortraitVrm(&s_dlg, n->speaker);
    RenderTexture pr;
    bool havePortrait = (vrm != NULL) && LoadPortraitVrm(vrm, &pr);
    if (havePortrait) PortraitsMarkVisible(vrm);
    int portraitSize = panelH - (int)(24*s);
    int portraitX = panelX + (int)(14*s);
    int portraitY = panelY + (int)(12*s);
    if (havePortrait) {
        /* U13-fix: escalar el retrato al hueco del panel (antes se dibujaba
           a tamano natural de la textura y desbordaba el panel por debajo
           en toda resolucion con portraitSize < textura, incluida la base
           960x540). */
        DrawTexturePro(pr.texture,
                       (Rectangle){ 0.0f, 0.0f, (float)pr.texture.width,
                                    -(float)pr.texture.height },
                       (Rectangle){ (float)portraitX, (float)portraitY,
                                    (float)portraitSize, (float)portraitSize },
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
        DrawRectangleLinesEx((Rectangle){ (float)portraitX, (float)portraitY,
                                          (float)portraitSize, (float)portraitSize },
                             1.0f, Fade(SKYBLUE, 0.8f));
    } else {
        DrawRectangle(portraitX, portraitY, portraitSize, portraitSize,
                      (Color){ 26, 26, 32, 255 });
    }

    int textX = portraitX + portraitSize + (int)(18*s);
    int textW = panelX + panelW - textX - (int)(16*s);
    int dy = panelY + (int)(14*s);

    char speaker[96];
    snprintf(speaker, sizeof(speaker), "%s",
             n->speaker[0] ? n->speaker : "(narrador)");
    speaker[0] = (char)toupper((unsigned char)speaker[0]);
    UIText(speaker, textX, dy, (int)(18*s), GOLD);
    dy += (int)(30*s);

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
                   sel ? GOLD : LIGHTGRAY);
            dy += (int)(22*s);
        }
    } else if (s_reveal >= target) {
        UIText("[ENTER] continuar", panelX + panelW - (int)(170*s),
               panelY + panelH - (int)(26*s), (int)(13*s), Fade(GRAY, 0.9f));
    }
}
