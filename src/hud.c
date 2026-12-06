/* HUD v2 (U2/U13): zonas ancladas y escalables a cualquier resolucion.
   Zonas (base 960x540, escala UIHudS):
     - arriba-izquierda: dinero, etiqueta de pista
     - arriba-centro:    panel de vuelta (fusiona el antiguo DrawTrackStrip)
     - abajo-derecha:    velocimetro circular + marcha/RPM
     - abajo-izquierda:  nitro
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
    int w = UIMeasureText(buf, fs) + (int)(18 * s);
    int h = (int)(32 * s);
    Panel((Rectangle){ (float)x - 6 * s, (float)y - 4 * s, (float)w, (float)h },
          (Color){ 90, 90, 110, 255 });
    UIText(buf, x, y, fs, GOLD);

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
        int fx = x + w + (int)(8 * s);
        int fy = y - (int)((1.0f - k) * 18.0f * s);
        UIText(fb, fx, fy, ffs, Fade(LIME, k > 1.0f ? 1.0f : k));
    }
}

void DrawTrackStrip(void)
{
    float s = UIHudS();
    int x, y;
    UIAnchor(0.0f, 0.0f, 12, 46, &x, &y);
    UIText(TextFormat("PISTA %d/%d: %s", TrackCurrent() + 1, TrackCount(),
                      TrackName(TrackCurrent())),
           x, y, (int)(16 * s), GREEN);
}

/* J1 en vivo: delta del sector contra el mejor ANTERIOR. TrackSectorDelta
   compara contra el mejor ya actualizado (track.c), asi que un nuevo record
   daria delta 0 y el tinte LIME seria inalcanzable; aqui guardamos el mejor
   previo por sector y lo reseteamos cuando el sistema de sectores reinicia. */
static bool SectorDeltaLive(int k, float *dOut)
{
    static float prevBest[3] = { 0, 0, 0 };
    if (k < 0 || k >= 3 || dOut == NULL) return false;
    float sl = TrackSectorLast(k);
    float sb = TrackSectorBest(k);
    if (sb <= 0.0f || sl <= 0.0f) {
        prevBest[k] = 0.0f;
        return false;
    }
    if (prevBest[k] <= 0.0f) {
        prevBest[k] = sl;
        return false;
    }
    *dOut = sl - prevBest[k];
    if (sl < prevBest[k]) prevBest[k] = sl;
    return true;
}

void DrawLapHud(const LapHudInfo *info)
{
    if (info == NULL) return;
    float s = UIHudS();

    char cur[16], last[16], best[16];
    FmtTime(cur, sizeof(cur), info->cur);
    FmtTime(last, sizeof(last), info->last);
    FmtTime(best, sizeof(best), info->best);

    int w = (int)(252 * s);
    int h = (int)(78 * s);
    int x, y;
    UIAnchor(0.5f, 0.0f, -w / 2.0f, 8, &x, &y);
    Panel((Rectangle){ (float)x, (float)y, (float)w, (float)h }, RAYWHITE);

    int pad = (int)(12 * s);
    int y0 = y + (int)(8 * s);
    UIText(TextFormat("VUELTA %d", info->laps + 1), x + pad, y0,
           (int)(16 * s), LIGHTGRAY);
    int fsCur = (int)(22 * s);
    UIText(cur, x + w - pad - UIMeasureText(cur, fsCur), y0 - (int)(2 * s),
           fsCur, RAYWHITE);

    UIText(TextFormat("ULTIMA %s", last), x + pad, y0 + (int)(24 * s),
           (int)(15 * s), LIGHTGRAY);
    UIText(TextFormat("MEJOR  %s", best), x + pad, y0 + (int)(42 * s),
           (int)(15 * s), GOLD);

    int cbSize = (int)(20 * s);
    int cbX = x + w - pad - 3 * (cbSize + (int)(6 * s)) + (int)(6 * s);
    int cbY = y0 + (int)(24 * s);
    for (int k = 0; k < 3; k++) {
        Rectangle c = { (float)(cbX + k * (cbSize + (int)(6 * s))),
                        (float)cbY, (float)cbSize, (float)cbSize };
        Color fill = info->cp[k] ? GREEN : (Color){ 40, 40, 40, 255 };
        /* J1 en vivo: el sector completado se tine por su delta contra el
           mejor previo (verde = mas rapido, naranja = mas lento), igual que
           el panel de resultados. */
        float d = 0.0f;
        bool conDelta = info->cp[k] && SectorDeltaLive(k, &d);
        if (conDelta && fabsf(d) > 0.05f)
            fill = d <= 0.0f ? LIME : ORANGE;
        DrawRectangleRec(c, fill);
        DrawRectangleLinesEx(c, 1.0f, RAYWHITE);
        UIText(TextFormat("%d", k + 1), (int)c.x + cbSize / 2 - 3,
               (int)c.y + (int)(3 * s), (int)(13 * s),
               info->cp[k] ? BLACK : GRAY);
        if (conDelta && fabsf(d) > 0.05f)
            UIText(TextFormat("%+.2f", d),
                   cbX + k * (cbSize + (int)(6 * s))
                       + cbSize / 2 - (int)(UIMeasureText(TextFormat("%+.2f", d),
                                                          (int)(11 * s)) / 2),
                   cbY + cbSize + (int)(2 * s), (int)(11 * s),
                   d <= 0.0f ? LIME : ORANGE);
    }
}

/* Velocimetro circular dibujado por codigo (U3): dial con arco de progreso,
   aguja, marcha y RPM integrados. Reemplaza el PNG de baja resolucion cuando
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
                 frac > 0.85f ? RED : (frac > 0.65f ? GOLD : SKYBLUE));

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
    float ang = (a0 + (a1 - a0) * frac) * DEG2RAD;
    Vector2 tip = { cx + cosf(ang) * radius * 0.62f, cy + sinf(ang) * radius * 0.62f };
    DrawLineEx((Vector2){ cx, cy }, tip, 4.0f * s, RED);
    DrawCircleV((Vector2){ cx, cy }, 5.0f * s, ORANGE);

    char gearStr[2] = "N";
    if (car->t_vF < -0.1f) gearStr[0] = 'R';
    else {
        int gear = car->gear;
        if (gear < 1) gear = 1;
        if (gear > car->spec.gearCount) gear = car->spec.gearCount;
        gearStr[0] = (char)('1' + gear - 1);
    }
    int fsGear = (int)(30 * s);
    UIText(gearStr, (int)(cx - radius * 0.42f),
           (int)(cy - fsGear * 0.45f), fsGear, ORANGE);

    int fsSpeed = (int)(34 * s);
    const char *spd = TextFormat("%d", speedKmh);
    UIText(spd, (int)(cx + radius * 0.02f - UIMeasureText(spd, fsSpeed) * 0.5f),
           (int)(cy - fsSpeed * 0.45f), fsSpeed, RAYWHITE);

    const char *kmh = "km/h";
    UIText(kmh, (int)(cx - UIMeasureText(kmh, (int)(13 * s)) * 0.5f),
           (int)(cy + fsSpeed * 0.55f), (int)(13 * s), LIGHTGRAY);

    /* mini barra de RPM bajo la aguja */
    float bw = radius * 1.1f, bh = 6.0f * s;
    float bx = cx - bw * 0.5f, by = cy + radius * 0.30f;
    DrawRectangle((int)bx, (int)by, (int)bw, (int)bh, (Color){ 40, 40, 48, 220 });
    Color rc = rpmRatio > 0.85f ? RED : (rpmRatio > 0.65f ? GOLD : GREEN);
    DrawRectangle((int)bx, (int)by, (int)(bw * rpmRatio), (int)bh, rc);
}

void DrawCarHUD(const Car *car)
{
    if (car == NULL) return;
    float s = UIHudS();
    int speedKmh = (int)(fabsf(car->t_vF) * 3.6f);

    float gs = 150.0f * s;
    float gx, gy;
    int ix, iy;
    UIAnchor(1.0f, 1.0f, -14 - (int)gs, -12 - (int)gs, &ix, &iy);
    gx = (float)ix;
    gy = (float)iy;

    /* U3: velocimetro por codigo como UNICO (el PNG antiguo duplicaba la
       velocidad en un panel separado y era de baja resolucion). La variante
       PNG queda en assets/hud/ como arte alternativo, sin usarse. */
    DrawSpeedoCode(car, speedKmh, gx + gs * 0.5f, gy + gs * 0.5f,
                   gs * 0.5f - 4.0f * s, s);

    /* nitro abajo-izquierda */
    int nx, ny;
    UIAnchor(0.0f, 1.0f, 10, -34, &nx, &ny);
    float nw = 340.0f * s, nh = 26.0f * s;
    Rectangle nb = { (float)nx, (float)ny, nw, nh };
    DrawRectangleRec(nb, (Color){ 0, 0, 0, 190 });
    DrawRectangleLinesEx(nb, 1.0f, RAYWHITE);
    float frac = car->nitro / 100.0f;
    if (frac < 0.0f) frac = 0.0f;
    Color ncol = car->nitroActive ? SKYBLUE : (frac > 0.25f ? ORANGE : RED);
    Rectangle fill = { nb.x + 3.0f * s, nb.y + 3.0f * s,
                       (nb.width - 6.0f * s) * frac, nb.height - 6.0f * s };
    if (fill.width < 0.0f) fill.width = 0.0f;
    DrawRectangleRec(fill, ncol);
    const char *nlabel = car->nitroActive ? "  [ACTIVO]"
                       : (car->nitro <= 0.5f ? "  [VACIA]" : "");
    UIText(TextFormat("NITRO %3.0f%%%s", car->nitro, nlabel),
           nx + (int)(12 * s), ny + (int)(5 * s), (int)(16 * s), RAYWHITE);

    /* J5: puntos de drift ocultos -> puntuacion en pantalla. Mientras
       derrapa crece en vivo (Economy_DriftPending); al terminar la
       cadena se retiene ~1.5 s para leer la marca. */
    static float s_driftHold = 0.0f;
    static int s_driftShown = 0;
    if (car->drifting) {
        s_driftShown = (int)Economy_DriftPending();
        s_driftHold = 1.5f;
    } else if (s_driftHold > 0.0f) {
        s_driftHold -= GetFrameTime();
    }
    if (car->drifting || s_driftHold > 0.0f) {
        int dx, dy;
        UIAnchor(1.0f, 1.0f, -14 - (int)(240 * s), -12 - (int)(gs + 34 * s),
                 &dx, &dy);
        Color flash = car->drifting
            ? ((((int)(GetTime() * 5.0f)) % 2) == 0 ? RED : (Color){ 120, 20, 20, 255 })
            : (Color){ 60, 20, 20, 255 };
        DrawRectangle(dx, dy, (int)(240 * s), (int)(22 * s), flash);
        UIText("DRIFT", dx + (int)(8 * s), dy + (int)(4 * s), (int)(12 * s),
               RAYWHITE);
        char pts[24];
        snprintf(pts, sizeof(pts), "%d pts", s_driftShown);
        Color valCol = s_driftShown >= 1000 ? GOLD : RAYWHITE;
        UIText(pts, dx + (int)(240 * s) - (int)(8 * s)
                     - UIMeasureText(pts, (int)(12 * s)),
               dy + (int)(4 * s), (int)(12 * s), valCol);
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
    /* J1: sectores de contrarreloj (API de BRAVO en track.c): caben si no
       hay bloque de duelo ni sprint. */
    bool sectores = false;
    if (info->rivalName[0] == '\0' && !info->sprint) {
        for (int k = 0; k < TrackSectorCount() && k < 3; k++)
            if (TrackSectorLast(k) > 0.0f) { sectores = true; break; }
    }
    int h = (int)((info->rivalName[0] != '\0' ? 266.0f : 196.0f) * s)
          + (dueloPerdido ? (int)(24 * s) : 0)
          + (sectores ? (int)(84 * s) : 0);
    int x, y;
    UIAnchor(1.0f, 0.0f, -14 - w, 96, &x, &y);
    Rectangle p = { (float)x, (float)y, (float)w, (float)h };
    DrawRectangleRec(p, (Color){ 8, 8, 12, (unsigned char)(190 * fade / 0.5f > 190 ? 190 : (int)(190 * fade / 0.5f)) });
    DrawRectangleLinesEx(p, 1.5f, (Color){ 255, 200, 60, alpha });

    char t[16];
    FmtTime(t, sizeof(t), info->time);
    int pad = (int)(14 * s);
    int yy = y + (int)(10 * s);
    UIText(info->sprint ? "SPRINT COMPLETADO" : "VUELTA COMPLETADA",
           x + pad, yy, (int)(17 * s), GOLD);
    yy += (int)(26 * s);
    int fs = (int)(30 * s);
    UIText(t, x + pad, yy, fs, info->isRecord ? GOLD : RAYWHITE);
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
                   x + pad, yy, (int)(16 * s), GOLD);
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
        UIText(TextFormat("+ $ %d", pay->total), x + pad, yy, (int)(20 * s), GOLD);
    }

    /* J1: sectores de contrarreloj: last, best y delta (+ = mas lento) */
    if (sectores) {
        yy += (int)(20 * s);
        for (int k = 0; k < TrackSectorCount() && k < 3; k++) {
            float sl = TrackSectorLast(k);
            if (sl <= 0.0f) continue;
            char a[16], b[16];
            FmtTime(a, sizeof(a), sl);
            float d = 0.0f;
            if (SectorDeltaLive(k, &d) && fabsf(d) > 0.05f) {
                FmtTime(b, sizeof(b), TrackSectorBest(k));
                UIText(TextFormat("S%d %s  (MEJOR %s  %+.2f)", k + 1, a, b, d),
                       x + pad, yy, (int)(13 * s), d <= 0.0f ? LIME : ORANGE);
            } else {
                UIText(TextFormat("S%d %s", k + 1, a),
                       x + pad, yy, (int)(13 * s), LIGHTGRAY);
            }
            yy += (int)(17 * s);
        }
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
          GOLD);
    UIText(goal, x, y, fs, GOLD);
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

/* #17: unica transformacion mundo->minimapa de Japon (la misma de
   japon_debug.c, aislada aqui para que todos los puntos usen la misma). */
static Vector2 HudJpnMapPt(Vector3 p, float mapX)
{
    float u = (p.x - JPN_WIN_X0) / JPN_WIN_SIZE;
    float v = (p.z - JPN_WIN_Z0) / JPN_WIN_SIZE;
    if (u < 0.0f) u = 0.0f;
    if (v < 0.0f) v = 0.0f;
    if (u > 1.0f) u = 1.0f;
    if (v > 1.0f) v = 1.0f;
    return (Vector2){ mapX + 220.0f * u, 12.0f + 220.0f * v };
}

void DrawMinimap(const Vector3 *player, float playerYaw)
{
    if (TrackIsJaponTrack()) {
        JaponDebugMinimapDraw(*player);
        float jxJ = (float)GetScreenWidth() - 220.0f - 12.0f;
        /* #17: la ruta dibujada sale de la ruta en RUNTIME
           (JaponRoutePoint), no del PNG estatico: si el mundo cambia, el
           mapa no queda desincronizado. */
        {
            int nR = JaponRouteCount();
            if (nR > 1) {
                int stride = 1 + nR / 220;
                Vector2 prev = HudJpnMapPt(JaponRoutePoint(0), jxJ);
                for (int i = stride; i <= nR; i += stride) {
                    Vector2 cur = HudJpnMapPt(JaponRoutePoint(i % nR), jxJ);
                    DrawLineEx(prev, cur, 1.5f, Fade(RAYWHITE, 0.4f));
                    prev = cur;
                }
            }
        }
        /* #17: los rivales IA del mundo (BRAVO) ahora SI aparecen. */
        for (int i = 0; i < JaponRivalCount(); i++) {
            Vector2 rp = HudJpnMapPt(JaponRivalPos(i), jxJ);
            DrawCircleV(rp, 3.0f, ORANGE);
        }
        /* J4: meta del sprint armado en el mapa de Japon */
        {
            const EventoDef *sevJ = EventosArmada();
            if (sevJ != NULL && !strcmp(sevJ->tipo, "sprint") && sevJ->meta > 0.0f
                && !strcmp(sevJ->pista, TrackName(TrackCurrent()))) {
                Vector3 mp;
                float myYaw;
                if (EventosSprintMeta(&mp, &myYaw))
                    DrawCircleV(HudJpnMapPt(mp, jxJ), 4.0f, GOLD);
            }
        }
        if (RivalCarActive()) {
            const RivalCarState *rv = RivalCarGet();
            DrawCircleV(HudJpnMapPt(rv->pos, jxJ), 4.0f, ORANGE);
        }
        return;
    }
    int n = TrackIsModelTrack() ? RouteCount() : WorldRouteCount();
    if (n < 2 || !player) return;
    float s = UIHudS();
    int sw = GetScreenWidth();

    static int serial = -1;
    static float minx = 0, minz = 0, scale = 1.0f, offx = 0, offy = 0;
    int box = (int)(150 * s);
    int pad = (int)(10 * s);
    int x0 = sw - box - (int)(14 * s);
    int y0 = (int)(64 * s);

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
                DrawCircle((int)MMX(mp.x), (int)MMY(mp.z), 4.0f * s, GOLD);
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
    int sw = GetScreenWidth();
    int box = (int)(150 * s);
    int x0 = sw - box - (int)(14 * s);
    /* U12: en Japon el minimapa es de tamano fijo (220 px, hoy sin
       escalar): la caja va debajo del mapa, no del minimapa escalado */
    int y0 = TrackIsJaponTrack()
           ? 12 + 220 + (int)(8 * s)
           : (int)(64 * s) + box + (int)(8 * s);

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

/* P6: banner del reto del rival al arrancar un duelo. La frase "reto"
   de rivales.txt era dato muerto (solo victoria/derrota se mostraban);
   con esto el duelo arranca con la identidad del rival en pantalla y
   se apaga solo (6.5 s, fundidos de 0.6 s). */
static char  s_bannerName[48];
static char  s_bannerFrase[128];
static float s_bannerT = 0.0f;

void HudRivalBanner(const char *nombre, const char *frase)
{
    snprintf(s_bannerName, sizeof(s_bannerName), "%s", nombre ? nombre : "");
    snprintf(s_bannerFrase, sizeof(s_bannerFrase), "%s", frase ? frase : "");
    s_bannerT = 6.5f;
}

void DrawRivalBanner(float dt)
{
    if (s_bannerT <= 0.0f || s_bannerFrase[0] == '\0') return;
    s_bannerT -= dt;
    if (s_bannerT <= 0.0f) return;
    float s = UIHudS();
    float a = s_bannerT > 5.9f ? (6.5f - s_bannerT) / 0.6f
                               : (s_bannerT < 0.6f ? s_bannerT / 0.6f : 1.0f);
    if (a > 1.0f) a = 1.0f;
    if (a < 0.0f) a = 0.0f;

    const int fs = (int)(15 * s), nfs = (int)(17 * s);
    const int maxW = (int)(560 * s), lh = (int)(fs + 4 * s);

    char lines[3][128];
    int nLines = 0, start = 0;
    const char *p = s_bannerFrase;
    while (p[start] != '\0' && nLines < 3) {
        int best = 0, end = start, lastSpace = -1;
        char probe[128];
        while (p[end] != '\0') {
            if (p[end] == ' ') lastSpace = end;
            int len = end + 1 - start;
            if (len >= (int)sizeof(probe)) break;
            memcpy(probe, p + start, (size_t)len);
            probe[len] = '\0';
            if (UIMeasureText(probe, fs) > maxW) break;
            best = len;
            end++;
        }
        if (best == 0) break;
        (void)lastSpace;
        memcpy(lines[nLines], p + start, (size_t)best);
        lines[nLines][best] = '\0';
        start += best;
        nLines++;
    }

    int wName = UIMeasureText(s_bannerName, nfs);
    int wMax = wName;
    for (int i = 0; i < nLines; i++) {
        int w = UIMeasureText(lines[i], fs);
        if (w > wMax) wMax = w;
    }
    int h = (int)(10 * s) + nfs + (int)(4 * s) + nLines * lh;
    int x = GetScreenWidth() / 2 - wMax / 2;
    int y = (int)(112 * s);
    Panel((Rectangle){ (float)x - (int)(12 * s), (float)y,
                       (float)(wMax + (int)(24 * s)), (float)h }, GOLD);
    UIText(s_bannerName, x, y + (int)(6 * s), nfs, Fade(GOLD, a));
    for (int i = 0; i < nLines; i++)
        UIText(lines[i], x, y + (int)(6 * s) + nfs + (int)(4 * s) + i * lh,
               fs, Fade(WHITE, a));
}
