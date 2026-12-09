/* HUD v2 (U2/U13): zonas ancladas y escalables a cualquier resolucion.
   Zonas (base 960x540, escala UIHudS):
     - arriba-izquierda: dinero, etiqueta de pista
     - arriba-centro:    panel de vuelta (fusiona el antiguo DrawTrackStrip)
     - abajo-derecha:    velocimetro circular + marcha/RPM
     - abajo-izquierda:  nitro compacto junto al velocimetro
   El cheat-sheet de controles vive en la pantalla de PAUSA (menu.c). */
#include "hud.h"
#include "ui_core.h"
#include "track.h"
#include "route.h"
#include "world.h"
#include "japon_debug.h"
#include "japon.h"
#include "rival_car.h"
#include "portrait.h"
#include "eventos.h"
#include "../assets/mundo_japon/japon_meta.h"
#include "raylib.h"
#include "economy.h"
#include "options.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

static void FmtTime(char *buf, size_t cap, float t)
{
    if (t <= 0.0f || t >= 359999.0f) {
        snprintf(buf, cap, "--:--.--");
        return;
    }
    int min = (int)(t / 60.0f);
    float sec = t - 60.0f * min;
    snprintf(buf, cap, "%d:%05.2f", min, sec);
}

static void Panel(Rectangle r, Color border)
{
    DrawRectangleRec(r, (Color){ 8, 8, 12, 175 });
    DrawRectangleLinesEx(r, 1.0f, border);
}

void DrawMoneyHud(int money)
{
    float s = UIHudS();
    char buf[32];
    snprintf(buf, sizeof(buf), "$ %d", money);
    int x, y;
    UIAnchor(0.0f, 0.0f, 12, 8, &x, &y);
    int fs = (int)(24 * s);
    /* sin caja (queja admin 2026-12-12: la parte superior rompia la
       composicion): dinero con sombra dura, texto como unico peso */
    UIText(buf, x + 2, y + 2, fs, Fade(BLACK, 0.85f));
    UIText(buf, x, y, fs, UI_ACCENT);

    /* Pulido (juice del cobro): al subir el dinero, "+$N" flotante que
       sube y se apaga (1.4 s); al gastar no se anuncia. */
    static int lastMoney = 0;
    static float floatT = 0.0f;
    static int delta = 0;
    if (money > lastMoney) {
        delta += money - lastMoney;
        floatT = 1.4f;
    }
    lastMoney = money;
    if (floatT > 0.0f) {
        floatT -= GetFrameTime();
        float k = floatT / 1.4f;
        if (k < 0.0f) k = 0.0f;
        char fb[24];
        snprintf(fb, sizeof(fb), "+ $ %d", delta);
        int ffs = (int)(16 * s);
        int fx = x + UIMeasureText(buf, fs) + (int)(8 * s);
        int fy = y - (int)((1.0f - k) * 18.0f * s);
        UIText(fb, fx, fy, ffs, Fade(LIME, k > 1.0f ? 1.0f : k));
    }
}

void DrawLapHud(const LapHudInfo *info)
{
    if (info == NULL) return;
    float s = UIHudS();

    char cur[16], last[16], best[16];
    FmtTime(cur, sizeof(cur), info->cur);
    FmtTime(last, sizeof(last), info->last);
    FmtTime(best, sizeof(best), info->best);

    int secs = TrackSectorCount();
    /* coord #18: delta contra el ghost del record (GHOST +0.42), una fila
       mas bajo los sectores; se calcula ANTES del panel para dimensionarlo */
    bool hasGhost = TrackGhostDeltaValid();
    int w = (int)(252 * s);
    /* U2: el panel de vuelta absorbe la linea de pista (antiguo
       DrawTrackStrip) para que el HUD de carrera tenga una sola zona
       superior. */
    int h = (int)(92 * s) + (secs > 0 ? (int)(18 * s) : 0) +
            (hasGhost ? (int)(18 * s) : 0);
    int x, y;
    UIAnchor(0.5f, 0.0f, -126.0f, 8, &x, &y);
    /* panel silencioso (CONTRATO-UI 1.2: la mayoria silenciosa; el tiempo
       actual domina por tamano, la caja no compite) */
    DrawRectangleRec((Rectangle){ (float)x, (float)y, (float)w, (float)h },
                     Fade(BLACK, 0.42f));
    DrawRectangleLinesEx((Rectangle){ (float)x, (float)y, (float)w, (float)h },
                         1.0f, Fade(RAYWHITE, 0.25f));

    int pad = (int)(12 * s);
    int y0 = y + (int)(8 * s);
    UIText(TextFormat("VUELTA %d", info->laps + 1), x + pad, y0,
           (int)(16 * s), LIGHTGRAY);
    int fsCur = (int)(22 * s);
    UIText(cur, x + w - pad - UIMeasureText(cur, fsCur), y0 - (int)(2 * s),
           fsCur, RAYWHITE);

    UIText(TextFormat("PISTA %d/%d: %s", TrackCurrent() + 1, TrackCount(),
                      TrackName(TrackCurrent())),
           x + pad, y0 + (int)(21 * s), (int)(11 * s), GRAY);
    UIText(TextFormat("ULTIMA %s", last), x + pad, y0 + (int)(38 * s),
           (int)(15 * s), LIGHTGRAY);
    UIText(TextFormat("MEJOR  %s", best), x + pad, y0 + (int)(56 * s),
           (int)(15 * s), UI_ACCENT);

    int cbSize = (int)(20 * s);
    int cbX = x + w - pad - 3 * (cbSize + (int)(6 * s)) + (int)(6 * s);
    int cbY = y0 + (int)(38 * s);
    for (int k = 0; k < 3; k++) {
        Rectangle c = { (float)(cbX + k * (cbSize + (int)(6 * s))),
                        (float)cbY, (float)cbSize, (float)cbSize };
        DrawRectangleRec(c, info->cp[k] ? GREEN : (Color){ 40, 40, 40, 255 });
        DrawRectangleLinesEx(c, 1.0f, RAYWHITE);
        UIText(TextFormat("%d", k + 1), (int)c.x + cbSize / 2 - 3,
               (int)c.y + (int)(3 * s), (int)(13 * s),
               info->cp[k] ? BLACK : GRAY);
    }

    /* coord #18: delta contra el ghost del record; verde = por delante,
       naranja = por detras (misma convencion que los sectores J1) */
    if (hasGhost) {
        float gd = TrackGhostDelta();
        int fsG = (int)(12 * s);
        int gy = cbY + cbSize + (int)(5 * s) +
                 (secs > 0 ? (int)(18 * s) : 0);
        Color gc = gd <= -0.005f ? LIME : (gd >= 0.005f ? ORANGE : RAYWHITE);
        UIText(TextFormat("GHOST %+.2f", gd), x + pad, gy, fsG, gc);
    }

    /* J1: sectores de contrarreloj de BRAVO (delta last-best por sector;
       + = mas lento que el mejor). Solo si la pista define sectores. */
    if (secs > 0) {
        int fsS = (int)(12 * s);
        int sy = cbY + cbSize + (int)(5 * s);
        int cellW = (w - 2 * pad) / (secs > 3 ? secs : 3);
        for (int k = 0; k < secs && k < 3; k++) {
            float lastS = TrackSectorLast(k);
            float bestS = TrackSectorBest(k);
            float d = TrackSectorDelta(k);
            const char *txt;
            Color col = GRAY;
            if (lastS <= 0.0f)
                txt = TextFormat("S%d --", k + 1);
            else if (bestS <= 0.0f) {
                char sb[16];
                FmtTime(sb, sizeof(sb), lastS);
                txt = TextFormat("S%d %s", k + 1, sb);
                col = LIGHTGRAY;
            } else {
                txt = TextFormat("S%d %+.2f", k + 1, d);
                col = d <= -0.005f ? LIME : (d >= 0.005f ? ORANGE : RAYWHITE);
            }
            UIText(txt, x + pad + k * cellW, sy, fsS, col);
        }
    }
}

/* Velocimetro circular dibujado por codigo (U3): dial con arco de progreso,
   marcha y RPM integrados. Reemplaza el PNG de baja resolucion cuando
   el PNG no esta disponible; el PNG se mantiene como opcion de arte. */
static void DrawSpeedoCode(const Car *car, int speedKmh, float cx, float cy,
                           float radius, float s)
{
    const float a0 = 135.0f, a1 = 405.0f;
    float frac = (float)speedKmh / 240.0f;
    if (frac > 1.0f) frac = 1.0f;
    if (frac < 0.0f) frac = 0.0f;

    DrawCircleV((Vector2){ cx, cy }, radius + 3.0f * s, (Color){ 8, 8, 12, 200 });
    DrawRing((Vector2){ cx, cy }, radius * 0.82f, radius, a0, a1, 48,
             (Color){ 45, 45, 55, 220 });
    if (frac > 0.002f)
        DrawRing((Vector2){ cx, cy }, radius * 0.82f, radius, a0,
                 a0 + (a1 - a0) * frac, 48,
                 frac > 0.85f ? RED : (frac > 0.65f ? UI_ACCENT : SKYBLUE));

    for (int k = 0; k <= 12; k++) {
        float a = (a0 + (a1 - a0) * (float)k / 12.0f) * DEG2RAD;
        float r1 = radius * (k % 3 == 0 ? 0.70f : 0.76f);
        Vector2 p1 = { cx + cosf(a) * r1, cy + sinf(a) * r1 };
        Vector2 p2 = { cx + cosf(a) * radius * 0.80f, cy + sinf(a) * radius * 0.80f };
        DrawLineEx(p1, p2, (k % 3 == 0 ? 2.5f : 1.2f) * s,
                   k % 3 == 0 ? RAYWHITE : (Color){ 110, 110, 125, 255 });
    }

    float rpmRatio = car->spec.redline > 0.0f ? car->rpm / car->spec.redline : 0.0f;
    if (rpmRatio > 1.0f) rpmRatio = 1.0f;
    if (rpmRatio < 0.0f) rpmRatio = 0.0f;

    char gearStr[2] = "N";
    if (car->t_vF < -0.1f) gearStr[0] = 'R';
    else {
        int gear = car->gear;
        if (gear < 1) gear = 1;
        if (gear > car->spec.gearCount) gear = car->spec.gearCount;
        gearStr[0] = (char)('1' + gear - 1);
    }
    int fsGear = (int)(30 * s);
    UIText(gearStr, (int)(cx - radius * 0.55f),
           (int)(cy - fsGear * 0.45f), fsGear, ORANGE);

    int fsSpeed = (int)(34 * s);
    const char *spd = TextFormat("%d", speedKmh);
    UIText(spd, (int)(cx + radius * 0.10f - UIMeasureText(spd, fsSpeed) * 0.5f),
           (int)(cy - fsSpeed * 0.45f), fsSpeed, RAYWHITE);

    const char *kmh = "km/h";
    UIText(kmh, (int)(cx - UIMeasureText(kmh, (int)(13 * s)) * 0.5f),
           (int)(cy + fsSpeed * 0.55f), (int)(13 * s), LIGHTGRAY);

    /* mini barra de RPM */
    float bw = radius * 1.1f, bh = 6.0f * s;
    float bx = cx - bw * 0.5f, by = cy + radius * 0.30f;
    DrawRectangle((int)bx, (int)by, (int)bw, (int)bh, (Color){ 40, 40, 48, 220 });
    Color rc = rpmRatio > 0.85f ? RED : (rpmRatio > 0.65f ? UI_ACCENT : GREEN);
    DrawRectangle((int)bx, (int)by, (int)(bw * rpmRatio), (int)bh, rc);
}


/* D3: cluster digital estilo Lexus LFA (referencia declarada del admin en
   docs/CONTRATO-UI.md §2): tacometro circular central de segmentos con
   zona roja real del coche, velocidad grande, marcha display y shift-light
   de LEDs. Renderizado a textura (recacheada al cambiar la escala) para
   ser renderizable a cualquier resolucion. */
static RenderTexture s_clusterTex = { 0 };
static float s_clusterTexScale = -1.0f;
static bool s_clusterTexBroken = false;

static void DrawClusterLFAContent(const Car *car, int speedKmh, float w, float h, float s)
{
    /* Peticion del admin: sin recuadro negro (no encerrado) y sin las
       luces de arriba (LED shift-light fuera). El gauge se centra en el
       mismo punto que el velocimetro clasico. Sombra bajo el texto para
       legibilidad sin panel. */
    const float cx = w * 0.5f, cy = h * 0.5f;
    float radius = h * 0.40f;

    float rpmRatio = car->spec.redline > 0.0f ? car->rpm / car->spec.redline : 0.0f;
    if (rpmRatio < 0.0f) rpmRatio = 0.0f;
    if (rpmRatio > 1.0f) rpmRatio = 1.0f;
    bool blink = (rpmRatio > 0.94f) && (((int)(GetTime() * 12.0f)) & 1);

    /* tacometro circular: 24 segmentos, zona roja real del coche (>= 85%) */
    const int segs = 24;
    const float a0 = 145.0f, a1 = 395.0f;
    for (int k = 0; k < segs; k++) {
        float t0 = (float)k / segs, t1 = (float)(k + 1) / segs;
        float f0 = a0 + (a1 - a0) * t0, f1 = a0 + (a1 - a0) * t1 - 2.5f;
        bool redzone = t0 >= 0.85f;
        bool lit = rpmRatio > t0 + 0.5f / segs;
        Color c = redzone ? (Color){ 235, 30, 20, lit ? 255 : 70 }
                          : (lit ? (Color){ 255, 179, 0, 255 }
                                 : (Color){ 60, 60, 70, 255 });
        DrawRing((Vector2){ cx, cy }, radius * 0.80f, radius * 0.94f, f0, f1, 6, c);
    }

    /* nitro integrado al dial: arco exterior izquierdo (peticion admin:
       representacion alternativa a la barra) */
    {
        float nf = car->nitro / 100.0f;
        if (nf < 0.0f) nf = 0.0f;
        if (nf > 1.0f) nf = 1.0f;
        float na0 = 150.0f, na1 = 215.0f;
        Color nc = car->nitroActive ? SKYBLUE
                 : (nf > 0.25f ? (Color){ 255, 179, 0, 255 }
                               : (Color){ 235, 30, 20, 255 });
        DrawRing((Vector2){ cx, cy }, radius * 1.02f, radius * 1.12f,
                 na0, na1, 8, (Color){ 40, 40, 46, 160 });
        if (nf > 0.004f)
            DrawRing((Vector2){ cx, cy }, radius * 1.02f, radius * 1.12f,
                     na0, na0 + (na1 - na0) * nf, 8, nc);
        const char *nl = "N";
        int nfsN = (int)(11 * s);
        UIText(nl, (int)(cx - radius * 1.22f), (int)(cy - nfsN * 0.5f),
               nfsN, car->nitroActive ? SKYBLUE : Fade(GRAY, 0.9f));
    }

    /* marchas + velocidad grandes en el centro (LFA: digital, alta jerarquia) */
    char gearStr[2] = "N";
    if (car->t_vF < -0.1f) gearStr[0] = 'R';
    else {
        int gear = car->gear;
        if (gear < 1) gear = 1;
        if (gear > car->spec.gearCount) gear = car->spec.gearCount;
        gearStr[0] = (char)('1' + gear - 1);
    }
    int fsGear = (int)(40 * s);
    int fsSpeed = (int)(30 * s);
    Color gearCol = (rpmRatio > 0.92f && blink) ? (Color){ 235, 30, 20, 255 } : UI_ACCENT;
    /* sombra dura 1px bajo cada texto: legible sin panel */
    int gx = (int)(cx - UIMeasureDisplay(gearStr, fsGear) * 0.5f - radius * 0.48f);
    int gy2 = (int)(cy - fsGear * 0.62f);
    UITextDisplay(gearStr, gx + 1, gy2 + 1, fsGear, Fade(BLACK, 0.85f));
    UITextDisplay(gearStr, gx, gy2, fsGear, gearCol);
    const char *spd = TextFormat("%d", speedKmh);
    int sx = (int)(cx + radius * 0.30f - UIMeasureDisplay(spd, fsSpeed) * 0.5f);
    int sy = (int)(cy - fsSpeed * 0.55f);
    UITextDisplay(spd, sx + 1, sy + 1, fsSpeed, Fade(BLACK, 0.85f));
    UITextDisplay(spd, sx, sy, fsSpeed, RAYWHITE);
    const char *kmh = "km/h";
    int fsKmh = (int)(12 * s);
    int kx = (int)(cx + radius * 0.30f - UIMeasureText(kmh, fsKmh) * 0.5f);
    int ky = (int)(cy + fsSpeed * 0.55f);
    UIText(kmh, kx + 1, ky + 1, fsKmh, Fade(BLACK, 0.85f));
    UIText(kmh, kx, ky, fsKmh, LIGHTGRAY);
    /* RPM textual compacto bajo el arco */
    const char *rpmTxt = TextFormat("%d RPM", (int)car->rpm);
    int fsRpm = (int)(11 * s);
    int rx = (int)(cx - UIMeasureText(rpmTxt, fsRpm) * 0.5f);
    int ry = (int)(cy + radius * 0.62f);
    UIText(rpmTxt, rx + 1, ry + 1, fsRpm, Fade(BLACK, 0.85f));
    UIText(rpmTxt, rx, ry, fsRpm, Fade(GRAY, 0.9f));
}

static void DrawClusterLFA(const Car *car, int speedKmh, float x, float y, float w, float h, float s)
{
    if (s_clusterTexBroken) {
        DrawClusterLFAContent(car, speedKmh, w, h, s);
        return;
    }
    if (s_clusterTex.id == 0 || s_clusterTexScale != s) {
        if (s_clusterTex.id != 0) UnloadRenderTexture(s_clusterTex);
        s_clusterTex = LoadRenderTexture((int)w, (int)h);
        if (s_clusterTex.id == 0) {
            s_clusterTexBroken = true;
            DrawClusterLFAContent(car, speedKmh, w, h, s);
            return;
        }
        s_clusterTexScale = s;
    }
    BeginTextureMode(s_clusterTex);
    ClearBackground(BLANK);
    DrawClusterLFAContent(car, speedKmh, w, h, s);
    EndTextureMode();
    DrawTextureRec(s_clusterTex.texture,
                   (Rectangle){ 0, 0, w, -h }, (Vector2){ x, y }, WHITE);
}

/* D3: tercer estilo (MINIMAL). Panel compacto: marcha + velocidad + barra
 * de RPM, misma paleta del contrato (UI_ACCENT/UI_ACCENT_DIM). */
static void DrawClusterMinimal(const Car *car, int speedKmh, float x, float y,
                               float w, float h, float s)
{
    DrawRectangle((int)x, (int)y, (int)w, (int)h, (Color){ 8, 8, 12, 215 });
    DrawRectangleLinesEx((Rectangle){ x + 0.5f, y + 0.5f, w - 1.0f, h - 1.0f },
                         2.0f, UI_ACCENT_DIM);
    DrawRectangle((int)x, (int)y, (int)(3 * s), (int)h, UI_ACCENT);

    char gearStr[2] = "N";
    if (car->t_vF < -0.1f) gearStr[0] = 'R';
    else {
        int gear = car->gear;
        if (gear < 1) gear = 1;
        if (gear > car->spec.gearCount) gear = car->spec.gearCount;
        gearStr[0] = (char)('1' + gear - 1);
    }
    float rpmRatio = car->spec.redline > 0.0f ? car->rpm / car->spec.redline : 0.0f;
    if (rpmRatio < 0.0f) rpmRatio = 0.0f;
    if (rpmRatio > 1.0f) rpmRatio = 1.0f;

    int fsGear = (int)(34 * s);
    int fsSpeed = (int)(30 * s);
    int fsKmh = (int)(11 * s);
    UITextDisplay(gearStr, (int)(x + 14 * s), (int)(y + 10 * s), fsGear,
                  UI_ACCENT);
    const char *spd = TextFormat("%d", speedKmh);
    UITextDisplay(spd, (int)(x + w - 12 * s - UIMeasureDisplay(spd, fsSpeed)),
                  (int)(y + 8 * s), fsSpeed, RAYWHITE);
    const char *kmh = "km/h";
    UIText(kmh, (int)(x + w - 12 * s - UIMeasureText(kmh, fsKmh)),
           (int)(y + 8 * s + fsSpeed + 2 * s), fsKmh, LIGHTGRAY);

    float bw = w - 28 * s;
    Rectangle bar = { x + 14 * s, y + h - 12 * s, bw, 5 * s };
    DrawRectangleRec(bar, (Color){ 40, 40, 46, 255 });
    if (bw > 1.0f)
        DrawRectangleRec((Rectangle){ bar.x, bar.y, bw * rpmRatio, bar.height },
                         rpmRatio > 0.85f ? RED : UI_ACCENT);
}

void DrawCarHUD(const Car *car)
{
    if (car == NULL) return;
    float s = UIHudS();
    int speedKmh = (int)(fabsf(car->t_vF) * 3.6f);

    float gs = 150.0f * s;
    float gx, gy;
    int ix, iy;
    UIAnchor(1.0f, 1.0f, -164.0f, -162.0f, &ix, &iy);
    gx = (float)ix;
    gy = (float)iy;

    /* D3: cluster elegible en OPCIONES (0 LFA digital, 1 clasico,
       2 minimal). Todos ocupan el mismo anclaje abajo-derecha
       (CONTRATO-UI §4). */
    int cluStyle = OptionsGetClusterStyle();
    float radius = gs * 0.5f - 4.0f * s;
    float ccx = gx + gs * 0.5f, ccy = gy + gs * 0.5f;
    if (cluStyle == 0) {
        float cw = 330.0f * s, ch = 190.0f * s;
        /* peticion del admin: mas grande, posicion similar al velocimetro
           original de raylib: mismo centro (ccx, ccy), sin caja que lo
           encierre. El nitro va integrado al dial (arco), no en barra */
        DrawClusterLFA(car, speedKmh, ccx - cw * 0.5f, ccy - ch * 0.5f, cw, ch, s);
    } else if (cluStyle == 2) {
        float mw = 150.0f * s, mh = 70.0f * s;
        DrawClusterMinimal(car, speedKmh, ccx - radius - (mw - 2.0f * radius),
                           gy + gs - mh, mw, mh, s);
    } else {
        DrawSpeedoCode(car, speedKmh, ccx, ccy, radius, s);
    }

    /* nitro compacto: barra vertical junto al cluster. En el LFA el nitro
       es un arco integrado al dial (peticion admin), no barra */
    if (cluStyle != 0) {
    float clLeft = (cluStyle == 0) ? ccx - 150.0f * s : ccx - radius;
    float clMidY = ccy;
    float nbw = 9.0f * s, nbh = radius * 1.1f;
    float nbx = clLeft - 16.0f * s - nbw;
    float nby = clMidY - nbh * 0.5f;
    Rectangle nb = { nbx, nby, nbw, nbh };
    DrawRectangleRec(nb, (Color){ 0, 0, 0, 190 });
    DrawRectangleLinesEx(nb, 1.0f, car->nitroActive ? SKYBLUE : RAYWHITE);
    float nfrac = car->nitro / 100.0f;
    if (nfrac < 0.0f) nfrac = 0.0f;
    if (nfrac > 1.0f) nfrac = 1.0f;
    Color ncol = car->nitroActive ? SKYBLUE : (nfrac > 0.25f ? ORANGE : RED);
    float nfh = (nb.height - 3.0f * s) * nfrac;
    if (nfh < 0.0f) nfh = 0.0f;
    Rectangle nfill = { nb.x + 1.5f * s, nb.y + nb.height - 1.5f * s - nfh,
                        nb.width - 3.0f * s, nfh };
    DrawRectangleRec(nfill, ncol);
    int nfs = (int)(12 * s);
    const char *nlab = "N";
    UIText(nlab, (int)(nbx + nbw * 0.5f - UIMeasureText(nlab, nfs) * 0.5f),
           (int)(nby - nfs - 3.0f * s), nfs,
           car->nitroActive ? SKYBLUE : LIGHTGRAY);
    const char *npct = TextFormat("%.0f%%", car->nitro);
    UIText(npct, (int)(nbx + nbw * 0.5f - UIMeasureText(npct, nfs) * 0.5f),
           (int)(nby + nbh + 3.0f * s), nfs,
           car->nitro <= 0.5f ? RED : (car->nitroActive ? SKYBLUE : LIGHTGRAY));
    }

    /* J5 (#29): HUD de derrape visible: angulo, cadena, banco y
       multiplicador. Los puntos crecen en vivo (Economy_DriftPending) con
       el multiplicador de cadena; al terminar se retiene ~1.5 s para leer
       la marca. */
    static float s_driftHold = 0.0f;
    static int s_driftShown = 0;
    static float s_driftMultShown = 1.0f;
    static int s_driftChainShown = 0;
    static float s_driftChainTShown = 0.0f;
    if (car->drifting) {
        s_driftShown = (int)Economy_DriftPending();
        s_driftMultShown = Economy_DriftMult();
        s_driftChainShown = Economy_DriftChainSegs();
        s_driftChainTShown = Economy_DriftChainTime();
        s_driftHold = 1.5f;
    } else if (s_driftHold > 0.0f) {
        s_driftHold -= GetFrameTime();
    }
    if (car->drifting || s_driftHold > 0.0f) {
        /* H5: indicador compacto de 2 filas (el panel de 3 filas 252x58
           ocupaba media esquina y tapaba la carretera). Angulo y banco
           quedan en el panel de resultados; aqui solo puntos, cadena y
           multiplicador. Acento ambar (CONTRATO-UI s6); rojo solo cuando
           el multiplicador maximo esta en peligro de perderse. */
        int dx, dy;
        int pw = (int)(168 * s), ph = (int)(40 * s);
        UIAnchor(1.0f, 1.0f, -182.0f, -178.0f, &dx, &dy);
        DrawRectangle(dx, dy, pw, ph, (Color){ 20, 18, 16, 200 });
        Color borde = (car->drifting && s_driftMultShown >= 2.5f)
                          ? RED
                          : (Color){ 255, 179, 0, 230 };
        DrawRectangleLinesEx((Rectangle){ (float)dx, (float)dy, (float)pw,
                                          (float)ph },
                             1.5f, borde);
        int fs = (int)(13 * s);
        int rowH = (int)(17 * s);
        /* fila 1: DRIFT + puntos en vivo */
        UIText("DRIFT", dx + (int)(8 * s), dy + (int)(4 * s), fs,
               (Color){ 255, 179, 0, 255 });
        char pts[24];
        snprintf(pts, sizeof(pts), "%d pts", s_driftShown);
        UIText(pts, dx + pw - (int)(8 * s) - UIMeasureText(pts, fs),
               dy + (int)(4 * s), fs, RAYWHITE);
        /* fila 2: cadena + multiplicador (rojo solo a x2.5+) */
        int y2 = dy + (int)(4 * s) + rowH;
        char cadena[32];
        snprintf(cadena, sizeof(cadena), "CAD %d (%.0fs)", s_driftChainShown,
                 s_driftChainTShown);
        UIText(cadena, dx + (int)(8 * s), y2, fs, LIGHTGRAY);
        Color multCol = s_driftMultShown >= 2.5f
                            ? RED
                            : (s_driftMultShown >= 1.6f
                                   ? (Color){ 255, 179, 0, 255 }
                                   : RAYWHITE);
        char mult[24];
        snprintf(mult, sizeof(mult), "x%.1f", s_driftMultShown);
        UIText(mult, dx + pw - (int)(8 * s) - UIMeasureText(mult, fs), y2, fs,
               multCol);
    }

    /* C7 (API de BRAVO): barra de progreso de ruta con fronteras de
       seccion, solo en el touge (TrackIsJaponTrack). En el Mundo
       (prototipo) misma barra sin secciones (API World, etiqueta %).
       Abajo-izquierda, sobre el footer (CONTRATO-UI §4: sin solape con
       cluster/drift). */
    bool mundoTrack = TrackIsWorldTrack();
    if (TrackIsJaponTrack() || mundoTrack) {
        float dist = 0.0f;
        float prog = TrackIsJaponTrack()
                         ? JaponProgressAt(car->position.x, car->position.z,
                                           &dist)
                         : WorldProgressAt(car->position.x, car->position.z,
                                           &dist);
        float L = TrackIsJaponTrack() ? JaponRouteLength()
                                      : WorldRoadLength();
        if (L > 1.0f) {
            if (prog < 0.0f) prog = 0.0f;
            if (prog > 1.0f) prog = 1.0f;
            int bx, by;
            /* ultima fila de la columna abajo-izquierda (mapa -> rival ->
               barra); -22 deja la etiqueta entre panel rival y barra */
            UIAnchor(0.0f, 1.0f, 12.0f, -22.0f, &bx, &by);
            int bw = (int)(220 * s), bh = (int)(6 * s);
            Rectangle rb = { (float)bx, (float)by, (float)bw, (float)bh };
            DrawRectangleRec(rb, (Color){ 0, 0, 0, 190 });
            DrawRectangleLinesEx(rb, 1.0f, UI_ACCENT_DIM);
            Rectangle rf = { rb.x + 1.0f, rb.y + 1.0f,
                             (rb.width - 2.0f) * prog, rb.height - 2.0f };
            if (rf.width > 0.5f) DrawRectangleRec(rf, UI_ACCENT);
            /* fronteras de seccion: raya blanca vertical (patron C8 del
               minimapa de BRAVO); solo el touge tiene secciones C7 */
            if (TrackIsJaponTrack()) {
                for (int si = 0; si < JaponSectionCount(); si++) {
                    float f = JaponSectionStart(si) / L;
                    if (f <= 0.0f || f >= 1.0f) continue;
                    int tx = (int)(rb.x + 1.0f + (rb.width - 2.0f) * f);
                    DrawRectangle(tx, (int)rb.y + 1, 1, bh - 2, RAYWHITE);
                }
                int secNow = JaponSectionAt(dist);
                if (secNow >= 0 && JaponSectionCount() > 0) {
                    /* C7: nombre descriptivo de la seccion, no solo el
                       numero (queja del admin sobre nombres genericos) */
                    const char *lab = TextFormat("%d/%d %s", secNow + 1,
                                                 JaponSectionCount(),
                                                 JaponSectionName(secNow));
                    int lf = (int)(11 * s);
                    UIText(lab, bx, by - lf - 2 * (int)s, lf,
                           UI_ACCENT_SOFT);
                }
            } else {
                const char *lab = TextFormat("RUTA %.0f%%", prog * 100.0f);
                int lf = (int)(11 * s);
                UIText(lab, bx, by - lf - 2 * (int)s, lf, UI_ACCENT_SOFT);
            }
        }
    }
}

/* U7: panel de resultados tras cada vuelta (no bloqueante, ~5 s). */
void DrawResultsHud(const ResultsInfo *info)
{
    if (info == NULL || info->clock <= 0.0f) return;
    float s = UIHudS();
    float fade = info->clock;
    if (fade > 0.5f) fade = 0.5f;
    unsigned char alpha = (unsigned char)(255.0f * (fade / 0.5f));

    int w = (int)(300 * s);
    /* altura segun contenido: el bloque de duelo (frase, SU VUELTA y
       retrato) no cabe en el panel base de 176; el consejo de derrota
       anade una linea */
    bool dueloPerdido = info->rivalName[0] != '\0' && !info->beatRival
                        && !info->sprint;
    /* J1: sectores en resultados (hook de track.h), solo carreras con sectores */
    bool hasSect = !info->sprint && TrackSectorCount() > 0
                   && TrackSectorLast(0) > 0.0f;
    int h = (int)((info->rivalName[0] != '\0' ? 266.0f : 196.0f) * s)
          + (dueloPerdido ? (int)(24 * s) : 0)
          + (hasSect ? (int)(18 * s) : 0);
    int x, y;
    UIAnchor(1.0f, 0.0f, -314.0f, 96, &x, &y);
    Rectangle p = { (float)x, (float)y, (float)w, (float)h };
    DrawRectangleRec(p, (Color){ 8, 8, 12, (unsigned char)(190 * fade / 0.5f > 190 ? 190 : (int)(190 * fade / 0.5f)) });
    DrawRectangleLinesEx(p, 1.5f, (Color){ 255, 200, 60, alpha });

    char t[16];
    FmtTime(t, sizeof(t), info->time);
    int pad = (int)(14 * s);
    int yy = y + (int)(10 * s);
    UIText(info->sprint ? "SPRINT COMPLETADO" : "VUELTA COMPLETADA",
           x + pad, yy, (int)(17 * s), UI_ACCENT);
    yy += (int)(26 * s);
    int fs = (int)(30 * s);
    UIText(t, x + pad, yy, fs, info->isRecord ? UI_ACCENT : RAYWHITE);
    if (info->isRecord) {
        const char *rec = "NUEVO RECORD";
        int blink = (((int)(GetTime() * 4.0f)) % 2) == 0;
        if (blink)
            UIText(rec, x + w - pad - UIMeasureText(rec, (int)(16 * s)), yy + (int)(8 * s),
                   (int)(16 * s), RED);
    }
    yy += (int)(40 * s);
    FmtTime(t, sizeof(t), info->best);
    if (info->deltaBest > 0.05f)
        UIText(TextFormat("MEJOR %s  (+%.2f)", t, info->deltaBest),
               x + pad, yy, (int)(14 * s), LIGHTGRAY);
    else
        UIText(TextFormat("MEJOR %s", t), x + pad, yy, (int)(14 * s), LIGHTGRAY);
    yy += (int)(22 * s);

    if (info->sprint) {
        /* Sprint: sin pago de vuelta (BASE/POS/LIMPIA son 0); el panel
           muestra la recompensa del evento y el veredicto del objetivo. */
        char ob[16];
        FmtTime(ob, sizeof(ob), info->objetivo);
        if (info->evReward > 0)
            UIText(TextFormat("+ $ %d  RECOMPENSA DEL EVENTO", info->evReward),
                   x + pad, yy, (int)(16 * s), UI_ACCENT);
        else
            UIText("SIN RECOMPENSA - objetivo no batido", x + pad, yy,
                   (int)(14 * s), ORANGE);
        yy += (int)(26 * s);
        if (info->objetivo > 0.0f) {
            char tu[16];
            FmtTime(tu, sizeof(tu), info->time);
            UIText(TextFormat("OBJETIVO %s  -  TU %s", ob, tu), x + pad, yy,
                   (int)(14 * s), info->evWon ? LIME : ORANGE);
        }
    } else {
        const EconomyPayout *pay = &info->pay;
        UIText(TextFormat("BASE %d  POS %d (%d)", pay->base, pay->position,
                          pay->positionPayout),
               x + pad, yy, (int)(13 * s), LIGHTGRAY);
        yy += (int)(18 * s);
        UIText(TextFormat("LIMPIA %d  DERRAPE %d", pay->clean, pay->drift),
               x + pad, yy, (int)(13 * s), LIGHTGRAY);
        yy += (int)(20 * s);
        if (hasSect) {
            int fsS = (int)(12 * s);
            int cellW = (w - 2 * pad) / 3;
            for (int k = 0; k < 3; k++) {
                float d = TrackSectorDelta(k);
                float bestS = TrackSectorBest(k);
                const char *txt;
                Color col = GRAY;
                if (TrackSectorLast(k) <= 0.0f)
                    txt = TextFormat("S%d --", k + 1);
                else if (bestS <= 0.0f) {
                    char sb[16];
                    FmtTime(sb, sizeof(sb), TrackSectorLast(k));
                    txt = TextFormat("S%d %s", k + 1, sb);
                    col = LIGHTGRAY;
                } else {
                    txt = TextFormat("S%d %+.2f", k + 1, d);
                    col = d <= -0.005f ? LIME : (d >= 0.005f ? ORANGE : RAYWHITE);
                }
                UIText(txt, x + pad + k * cellW, yy, fsS, col);
            }
            yy += (int)(18 * s);
        }
        UIText(TextFormat("+ $ %d", pay->total), x + pad, yy, (int)(20 * s), UI_ACCENT);
    }

    /* J1: sin rival (contrarreloj o pista sin rival) se deja claro el modo */
    if (info->rivalName[0] == '\0') {
        yy += (int)(26 * s);
        UIText("CONTRARRELOJ - a por el record", x + pad, yy, (int)(14 * s), SKYBLUE);
    }

    /* P6/duelo: veredicto e identidad del rival de la pista */
    if (info->rivalName[0] != '\0' && info->rivalFrase[0] != '\0') {
        yy += (int)(26 * s);
        UIText(info->beatRival ? "DUELO GANADO" : "DUELO PERDIDO",
               x + pad, yy, (int)(14 * s), info->beatRival ? LIME : ORANGE);
        UIText(info->rivalName,
               x + pad + UIMeasureText("DUELO GANADO", (int)(14 * s)) + (int)(10 * s),
               yy, (int)(14 * s), SKYBLUE);
        yy += (int)(19 * s);
        UIText(info->rivalFrase, x + pad, yy, (int)(13 * s), LIGHTGRAY);
        if (info->rivalTime > 0.0f) {
            char rt[16];
            FmtTime(rt, sizeof(rt), info->rivalTime);
            yy += (int)(19 * s);
            UIText(TextFormat("SU VUELTA %s", rt), x + pad, yy,
                   (int)(13 * s), LIGHTGRAY);
        }
        /* Pulido del bucle: al perder el duelo, el siguiente paso es claro */
        if (dueloPerdido) {
            yy += (int)(21 * s);
            UIText("Consejo: mejora el coche en el TALLER", x + pad, yy,
                   (int)(13 * s), ORANGE);
        }
        /* P6: retrato del rival (cache de portrait.c; estatico en carrera) */
        if (info->rivalRetrato[0] != '\0') {
            RenderTexture pt;
            if (LoadPortraitVrm(info->rivalRetrato, &pt) && pt.texture.id != 0) {
                int ps = (int)(72 * s);
                Rectangle src = { 0.0f, 0.0f,
                                  (float)pt.texture.width, (float)-pt.texture.height };
                Rectangle dst = { (float)(x + w - ps - (int)(10 * s)),
                                  (float)(y + (int)(34 * s)), (float)ps, (float)ps };
                DrawTexturePro(pt.texture, src, dst, (Vector2){ 0, 0 }, 0.0f, WHITE);
                DrawRectangleLinesEx(dst, 1.0f,
                                     info->beatRival ? Fade(LIME, 0.7f) : Fade(ORANGE, 0.7f));
            }
        }
    }
}

/* U12: minimapa/GPS general. TrackSample* es un stub en track.c, asi que
   la trazada sale de las fuentes reales por tipo de pista: route.h (modelo),
   WorldRoute* (Mundo). Japon delega en JaponDebugMinimapDraw (mapa pintado). */
/* Pulido del bucle: el objetivo del evento armado (sprint) es visible
   durante toda la carrera, con progreso en vivo; antes solo se veia en
   EXTRAS y en el toast de 4 s al cobrar. */
void DrawEventGoalHud(const Vector3 *player)
{
    const EventoDef *ev = EventosArmada();
    if (ev == NULL) return;
    if (ev->pista[0] == '\0'
        || strcmp(ev->pista, TrackName(TrackCurrent())) != 0) return;
    float s = UIHudS();

    char obj[16];
    FmtTime(obj, sizeof(obj), ev->objetivo);
    char goal[128];
    if (!strcmp(ev->tipo, "sprint") && ev->meta > 0.0f) {
        int metaPct = (int)(ev->meta * 100.0f + 0.5f);
        if (player != NULL) {
            float dist;
            float p = (!TrackIsJaponTrack() && !TrackIsModelTrack())
                    ? WorldProgressAt(player->x, player->z, &dist)
                    : TrackProgressAt(player->x, player->z, &dist);
            snprintf(goal, sizeof(goal),
                     "SPRINT  vas %d%%  -  meta %d%%  -  objetivo %s",
                     (int)(p * 100.0f + 0.5f), metaPct, obj);
        } else {
            snprintf(goal, sizeof(goal), "SPRINT  meta %d%%  -  objetivo %s",
                     metaPct, obj);
        }
    } else {
        snprintf(goal, sizeof(goal), "RETO  -  objetivo %s", obj);
    }

    int fs = (int)(14 * s);
    int x, y;
    UIAnchor(0.0f, 0.0f, 12, 70, &x, &y);
    int w = UIMeasureText(goal, fs) + (int)(18 * s);
    int h = (int)(24 * s);
    Panel((Rectangle){ (float)x - 6 * s, (float)y - 4 * s, (float)w, (float)h },
          UI_ACCENT);
    UIText(goal, x, y, fs, UI_ACCENT);
}

/* J3 (feedback TXR): aviso instantaneo al romperse una SP en el duelo;
   t = segundos restantes del aviso (3.5 al disparar), con fundidos de
   entrada/salida de 0.5 s. */
void DrawSpFlashHud(bool won, float t)
{
    if (t <= 0.0f) return;
    float s = UIHudS();
    const char *msg = won
        ? "\u00a1SP DEL RIVAL ROTA! - aguanta hasta la meta"
        : "\u00a1TU SP SE ROTO! - recupera posicion";
    int fs = (int)(16 * s);
    int bw = UIMeasureText(msg, fs) + (int)(24 * s);
    int x = GetScreenWidth() / 2 - bw / 2;
    int y = (int)(178 * s);
    float a = t > 3.0f ? (3.5f - t) / 0.5f
                       : (t < 0.5f ? t / 0.5f : 1.0f);
    if (a > 1.0f) a = 1.0f;
    if (a < 0.0f) a = 0.0f;
    DrawRectangle(x, y, bw, (int)(26 * s), Fade(BLACK, 0.75f * a));
    DrawRectangleLinesEx((Rectangle){ (float)x, (float)y,
                          (float)bw, (float)(26 * s) }, 1.0f,
                         Fade(won ? LIME : ORANGE, a));
    UIText(msg, x + (int)(12 * s), y + (int)(4 * s), fs,
           Fade(won ? LIME : ORANGE, a));
}

void DrawMinimap(const Vector3 *player, float playerYaw)
{
    if (TrackIsJaponTrack()) {
        JaponDebugMinimapDraw(*player);
        /* J4: meta del sprint armado en el mapa de Japon */
        {
            const EventoDef *sevJ = EventosArmada();
            if (sevJ != NULL && !strcmp(sevJ->tipo, "sprint") && sevJ->meta > 0.0f
                && !strcmp(sevJ->pista, TrackName(TrackCurrent()))) {
                Vector3 mp;
                float myYaw;
                if (EventosSprintMeta(&mp, &myYaw)) {
                    float mxJ = (mp.x - JPN_WIN_X0) / JPN_WIN_SIZE;
                    float myJ = (mp.z - JPN_WIN_Z0) / JPN_WIN_SIZE;
                    if (mxJ < 0.0f) mxJ = 0.0f;
                    if (myJ < 0.0f) myJ = 0.0f;
                    if (mxJ > 1.0f) mxJ = 1.0f;
                    if (myJ > 1.0f) myJ = 1.0f;
                    Rectangle mrJ = JaponDebugMinimapRect();
                    DrawCircleV((Vector2){ mrJ.x + mrJ.width * mxJ,
                                           mrJ.y + mrJ.height * myJ },
                                4.0f, UI_ACCENT);
                }
            }
        }
        if (RivalCarActive()) {
            const RivalCarState *rv = RivalCarGet();
            float mx = (rv->pos.x - JPN_WIN_X0) / JPN_WIN_SIZE;
            float my = (rv->pos.z - JPN_WIN_Z0) / JPN_WIN_SIZE;
            if (mx < 0.0f) mx = 0.0f;
            if (my < 0.0f) my = 0.0f;
            if (mx > 1.0f) mx = 1.0f;
            if (my > 1.0f) my = 1.0f;
            Rectangle mr = JaponDebugMinimapRect();
            DrawCircleV((Vector2){ mr.x + mr.width * mx,
                                   mr.y + mr.height * my },
                        4.0f, ORANGE);
        }
        return;
    }
    int n = TrackIsModelTrack() ? RouteCount() : WorldRouteCount();
    if (n < 2 || !player) return;
    float s = UIHudS();

    static int serial = -1;
    static float minx = 0, minz = 0, scale = 1.0f, offx = 0, offy = 0;
    int box = (int)(150 * s);
    int pad = (int)(10 * s);
    /* abajo-izquierda (peticion del admin; misma altura que el mapa de
       Japon para que el layout sea coherente entre pistas) */
    int x0 = (int)(12 * s);
    int y0 = GetScreenHeight() - box - (int)(92 * s);

    int curSerial = TrackBuildSerial();
    if (serial != curSerial) {
        serial = curSerial;
        minx = minz = 1e9f;
        float maxx = -1e9f, maxz = -1e9f;
        for (int i = 0; i < n; i++) {
            Vector3 p = TrackIsModelTrack() ? RoutePointAt(i) : WorldRoutePoint(i);
            if (p.x < minx) minx = p.x;
            if (p.x > maxx) maxx = p.x;
            if (p.z < minz) minz = p.z;
            if (p.z > maxz) maxz = p.z;
        }
        float w = maxx - minx, h = maxz - minz;
        if (w < 1.0f) w = 1.0f;
        if (h < 1.0f) h = 1.0f;
        float inner = (float)(box - 2 * pad);
        scale = inner / (w > h ? w : h);
        offx = (inner - w * scale) * 0.5f;
        offy = (inner - h * scale) * 0.5f;
    }

    DrawRectangle(x0, y0, box, box, Fade(BLACK, 0.5f));
    DrawRectangleLinesEx((Rectangle){ (float)x0, (float)y0,
                          (float)box, (float)box }, 1.0f, Fade(RED, 0.6f));

#define MMX(wx) (x0 + pad + offx + ((wx) - minx) * scale)
#define MMY(wz) (y0 + pad + offy + ((wz) - minz) * scale)

    int stride = 1 + n / 240;
    Vector3 prev = TrackIsModelTrack() ? RoutePointAt(0) : WorldRoutePoint(0);
    for (int i = stride; i <= n; i += stride) {
        Vector3 cur = TrackIsModelTrack() ? RoutePointAt(i % n)
                                          : WorldRoutePoint(i % n);
        DrawLineEx((Vector2){ MMX(prev.x), MMY(prev.z) },
                   (Vector2){ MMX(cur.x), MMY(cur.z) },
                   2.0f, Fade(RAYWHITE, 0.7f));
        prev = cur;
    }

    Vector3 st = TrackStartPos();
    DrawCircle((int)MMX(st.x), (int)MMY(st.z), 3.0f * s, LIME);

    /* J4: meta del sprint armado en el minimapa */
    {
        const EventoDef *sev = EventosArmada();
        if (sev != NULL && !strcmp(sev->tipo, "sprint") && sev->meta > 0.0f
            && !strcmp(sev->pista, TrackName(TrackCurrent()))) {
            int nS = TrackIsModelTrack() ? RouteCount() : WorldRouteCount();
            if (nS > 2) {
                int idxS = (int)(sev->meta * (float)nS) % nS;
                Vector3 mp = TrackIsModelTrack() ? RoutePointAt(idxS)
                                                 : WorldRoutePoint(idxS);
                DrawCircle((int)MMX(mp.x), (int)MMY(mp.z), 4.0f * s, UI_ACCENT);
            }
        }
    }

    if (RivalCarActive()) {
        const RivalCarState *rv = RivalCarGet();
        DrawCircle((int)MMX(rv->pos.x), (int)MMY(rv->pos.z), 3.0f * s, ORANGE);
    }

    float px = MMX(player->x), py = MMY(player->z);
    float ax = cosf(playerYaw), az = sinf(playerYaw);
    DrawTriangle((Vector2){ px + ax * 6 * s, py + az * 6 * s },
                 (Vector2){ px - ax * 4 * s - az * 3.5f * s,
                            py - az * 4 * s + ax * 3.5f * s },
                 (Vector2){ px - ax * 4 * s + az * 3.5f * s,
                            py - az * 4 * s - ax * 3.5f * s },
                 (Color){ 255, 60, 60, 255 });
}

/* Duelo: panel del rival bajo el minimapa (criterio 1 de PLAN-PRODUCTO). */
static float s_spPlayer = 100.0f;
static float s_spRival = 100.0f;

void HudSetSp(float player, float rival)
{
    s_spPlayer = player;
    s_spRival = rival;
}

void DrawDuelSpHud(void)
{
    if (!RivalCarActive()) return;
    const RivalCarState *rv = RivalCarGet();
    float s = UIHudS();
    int sw = GetScreenWidth();
    int bw = (int)(260 * s);
    int bx = sw / 2 - bw / 2;
    /* U2: debajo del panel de vuelta (8+78) - antes en y=64*s tapaba la
       fila MEJOR en todas las resoluciones */
    int by = (int)(96 * s);
    int bh = (int)(13 * s);
    int gap = (int)(7 * s);

    DrawRectangle(bx - (int)(2 * s), by - (int)(2 * s),
                  bw + (int)(4 * s), bh + (int)(4 * s), Fade(BLACK, 0.55f));
    DrawRectangle(bx, by, (int)(bw * s_spPlayer / 100.0f), bh, LIME);
    DrawRectangleLinesEx((Rectangle){ (float)bx, (float)by,
                          (float)bw, (float)bh }, 1.0f, Fade(RAYWHITE, 0.4f));
    const char *pl = "TU SP";
    UIText(pl, bx - UIMeasureText(pl, (int)(12 * s)) - (int)(6 * s),
           by, (int)(12 * s), LIME);

    int ry = by + bh + gap;
    DrawRectangle(bx - (int)(2 * s), ry - (int)(2 * s),
                  bw + (int)(4 * s), bh + (int)(4 * s), Fade(BLACK, 0.55f));
    DrawRectangle(bx, ry, (int)(bw * s_spRival / 100.0f), bh, ORANGE);
    DrawRectangleLinesEx((Rectangle){ (float)bx, (float)ry,
                          (float)bw, (float)bh }, 1.0f, Fade(RAYWHITE, 0.4f));
    char rl[56];
    snprintf(rl, sizeof(rl), "SP %s", rv->nombre);
    UIText(rl, bx - UIMeasureText(rl, (int)(12 * s)) - (int)(6 * s),
           ry, (int)(12 * s), ORANGE);
}

void DrawRivalHud(const Vector3 *player)
{
    if (!RivalCarActive() || !player) return;
    const RivalCarState *rv = RivalCarGet();
    float s = UIHudS();
    int sh = GetScreenHeight();
    int box = (int)(150 * s);
    /* peticion admin 2026-12-12: panel del rival DEBAJO del minimapa
       (columna abajo-izquierda: mapa -> rival -> barra de ruta) */
    int x0 = (int)(12 * s);
    int y0 = TrackIsJaponTrack()
           ? sh - (int)(83 * s)
           : sh - box - (int)(84 * s);

    float dP = 0.0f;
    float uPlayer = (!TrackIsJaponTrack() && !TrackIsModelTrack())
        ? WorldProgressAt(player->x, player->z, &dP)
        : TrackProgressAt(player->x, player->z, &dP);
    float du = uPlayer - rv->u;
    while (du > 0.5f) du -= 1.0f;
    while (du < -0.5f) du += 1.0f;
    float gap = du * TrackLapLength();
    bool ahead = gap > 0.0f;

    char lapTxt[20];
    snprintf(lapTxt, sizeof(lapTxt), "V%d  %.2f", rv->laps + 1, rv->lapTime);

    DrawRectangle(x0, y0, box, (int)(44 * s), Fade(BLACK, 0.5f));
    DrawRectangleLinesEx((Rectangle){ (float)x0, (float)y0,
                          (float)box, 44.0f * s }, 1.0f, Fade(ahead ? GREEN : RED, 0.6f));
    UIText(rv->nombre, x0 + (int)(6 * s), y0 + (int)(4 * s), (int)(15 * s), RAYWHITE);
    /* J2: posicion del duelo (2 coches) */
    UIText(ahead ? "1\u00ba" : "2\u00ba", x0 + box - (int)(6 * s)
                - UIMeasureText(ahead ? "1\u00ba" : "2\u00ba", (int)(15 * s)),
           y0 + (int)(4 * s), (int)(15 * s), ahead ? LIME : ORANGE);
    char gapTxt[20];
    snprintf(gapTxt, sizeof(gapTxt), "%+.0f m", gap);
    UIText(gapTxt, x0 + (int)(6 * s), y0 + (int)(23 * s), (int)(16 * s),
           ahead ? LIME : ORANGE);
    int gapW = UIMeasureText(gapTxt, (int)(16 * s));
    UIText(lapTxt, x0 + box - (int)(6 * s) - UIMeasureText(lapTxt, (int)(14 * s)),
           y0 + (int)(24 * s), (int)(14 * s), GRAY);
    (void)gapW;
}
