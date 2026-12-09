#define _POSIX_C_SOURCE 200809L
#include "japon_debug.h"
#include "japon.h"
#include "pois.h"
#include "track.h"
#include "ui_core.h"
#include "../assets/mundo_japon/japon_meta.h"

#include <stdio.h>
#include <string.h>
#include <time.h>
#include <math.h>

#define JPN_DEBUG_ASSET_DIR "assets/mundo_japon/"
#define JPN_DEBUG_MAP_PX 220.0f
#define JPN_DEBUG_BUG_FILE "bug_report.txt"

/* C8: minimapa rotativo centrado en el coche (norte dinamico). Vista
 * local de +-JPN_MAP_VIEW_R m, trazada con el tramo proximo resaltado y
 * GPS de la proxima curva (icono + distancia). Tamano configurable via
 * JaponDebugMinimapSetSize (GANCHO ALFA: opciones). El rumbo se sigue de
 * la tangente de la ruta en el progreso del jugador y se conserva cuando
 * esta fuera de via (evita el giro loco derrapando). */
#define JPN_MAP_VIEW_R   420.0f
#define JPN_MAP_AHEAD    400.0f
#define JPN_MAP_CURVE_R  500.0f

static Texture2D s_map = { 0 };
static bool s_mapTried = false;
static float s_mapPx = JPN_DEBUG_MAP_PX;
static float s_mapPhi = 0.0f;

static bool MapReady(void)
{
    if (!s_mapTried) {
        s_mapTried = true;
        if (FileExists(JPN_DEBUG_ASSET_DIR "preview.png")) {
            s_map = LoadTexture(JPN_DEBUG_ASSET_DIR "preview.png");
        }
    }
    return s_map.id != 0;
}

void JaponDebugMinimapSetSize(float px)
{
    if (px < 120.0f) px = 120.0f;
    if (px > 420.0f) px = 420.0f;
    s_mapPx = px;
}

static Vector2 MapCenter(void)
{
    /* Peticion del admin: el mapa vive abajo-izquierda (la telemetria se
       mudo a arriba-derecha). 91 px sobre el borde dejan la columna
       ordenada: mapa -> panel del rival -> barra de progreso. */
    return (Vector2) { s_mapPx * 0.5f + 12.0f,
                       (float)GetScreenHeight() - s_mapPx * 0.5f - 91.0f };
}

Rectangle JaponDebugMinimapRect(void)
{
    Vector2 ctr = MapCenter();
    float half = s_mapPx * 0.5f;
    return (Rectangle) { ctr.x - half, ctr.y - half, s_mapPx, s_mapPx };
}

/* mundo -> pantalla del minimapa rotativo: el delta del jugador se rota
 * por phi (rumbo de la ruta) de forma que la tangente apunta ARRIBA */
static Vector2 MapWorldToScreen(Vector3 w, Vector2 ctr, Vector3 player,
                                float cs, float sn)
{
    float dx = w.x - player.x, dz = w.z - player.z;
    float sc = s_mapPx / (2.0f * JPN_MAP_VIEW_R);
    float rx = dx * cs - dz * sn;
    float ry = dx * sn + dz * cs;
    return (Vector2) { ctr.x + rx * sc, ctr.y + ry * sc };
}

static void MinimapRouteDraw(Vector2 ctr, Vector3 player, float cs,
                             float sn, int i0)
{
    int n = JaponRouteCount();
    if (n < 2) return;
    int step = 3;
    int r = (int)(JPN_MAP_VIEW_R / 2.0f);
    int lo = i0 - r < 0 ? 0 : i0 - r;
    int hi = i0 + r >= n ? n - 1 : i0 + r;
    Vector2 prev = { 0.0f, 0.0f };
    bool havePrev = false;
    for (int i = lo; i <= hi; i += step) {
        Vector2 sp = MapWorldToScreen(JaponRoutePoint(i), ctr, player,
                                      cs, sn);
        if (havePrev) DrawLineEx(prev, sp, 2.0f, Fade(RAYWHITE, 0.75f));
        prev = sp;
        havePrev = true;
    }
    if (havePrev)
        DrawLineEx(prev, MapWorldToScreen(JaponRoutePoint(hi), ctr, player,
                                          cs, sn),
                   2.0f, Fade(RAYWHITE, 0.75f));
    /* tramo proximo resaltado: 400 m hacia delante en dorado */
    int hiA = i0 + (int)(JPN_MAP_AHEAD / 2.0f);
    if (hiA >= n) hiA = n - 1;
    prev = MapWorldToScreen(JaponRoutePoint(i0), ctr, player, cs, sn);
    havePrev = true;
    for (int i = i0 + step; i <= hiA; i += step) {
        Vector2 sp = MapWorldToScreen(JaponRoutePoint(i), ctr, player,
                                      cs, sn);
        DrawLineEx(prev, sp, 3.0f, Fade(UI_ACCENT, 0.95f));
        prev = sp;
    }
    /* fronteras de seccion (C7) dentro de la vista: raya perpendicular
     * ENCIMA del resaltado (una frontera a <400 m cae en el tramo dorado) */
    int nSec = JaponSectionCount();
    if (nSec > 1 && n > 1) {
        float stepM = JaponRouteLength() / (float)(n - 1);
        for (int sIdx = 1; sIdx < nSec; sIdx++) {
            float sb = JaponSectionStart(sIdx);
            int bi = (int)(sb / stepM);
            if (bi < lo + step || bi > hi - step) continue;
            Vector2 bp = MapWorldToScreen(JaponRoutePoint(bi), ctr, player,
                                          cs, sn);
            Vector2 b2 = MapWorldToScreen(JaponRoutePoint(bi + step), ctr,
                                          player, cs, sn);
            float tx = b2.x - bp.x, ty = b2.y - bp.y;
            float tl = sqrtf(tx * tx + ty * ty);
            if (tl < 1e-3f) continue;
            float px2 = -ty / tl, py2 = tx / tl;
            DrawLineEx((Vector2) { bp.x - px2 * 5.0f, bp.y - py2 * 5.0f },
                       (Vector2) { bp.x + px2 * 5.0f, bp.y + py2 * 5.0f },
                       2.5f, RAYWHITE);
        }
    }
}

/* GPS de proxima curva: primer pico de curvatura (r < 120 m) en los
 * 500 m siguientes al progreso; icono + distancia */
static void MinimapCurveGps(Vector2 ctr, Vector3 player, float cs,
                            float sn, int i0)
{
    int n = JaponRouteCount();
    int win = 10;
    int hi = i0 + (int)(JPN_MAP_CURVE_R / 2.0f);
    if (hi >= n - win - 1) hi = n - win - 2;
    float bestK = 0.0f;
    int bestI = -1;
    for (int i = i0 + win; i <= hi; i++) {
        Vector3 a = JaponRoutePoint(i - win);
        Vector3 b = JaponRoutePoint(i);
        Vector3 c = JaponRoutePoint(i + win);
        float dx1 = b.x - a.x, dz1 = b.z - a.z;
        float dx2 = c.x - b.x, dz2 = c.z - b.z;
        float cross = dx1 * dz2 - dz1 * dx2;
        float l1 = sqrtf(dx1 * dx1 + dz1 * dz1);
        float l2 = sqrtf(dx2 * dx2 + dz2 * dz2);
        if (l1 < 1e-4f || l2 < 1e-4f) continue;
        float k = 2.0f * fabsf(cross) / (l1 * l2 * (l1 + l2));
        if (k > bestK) {
            bestK = k;
            bestI = i;
        }
    }
    if (bestI < 0 || bestK < 1.0f / 120.0f) return;
    /* severidad: horquilla ciega (r < 55 m) = rojo semantico de peligro;
     * curva rapida (55-120 m) = acento */
    float rad = 1.0f / bestK;
    Color acc = rad < 55.0f ? RED : UI_ACCENT;
    Vector3 cp = JaponRoutePoint(bestI);
    Vector2 sp = MapWorldToScreen(cp, ctr, player, cs, sn);
    float dx = sp.x - ctr.x, dy = sp.y - ctr.y;
    float dl = sqrtf(dx * dx + dy * dy);
    if (dl > s_mapPx * 0.5f - 14.0f) {
        float k = (s_mapPx * 0.5f - 14.0f) / dl;
        sp.x = ctr.x + dx * k;
        sp.y = ctr.y + dy * k;
    }
    DrawCircleV(sp, 6.0f, Fade(BLACK, 0.55f));
    DrawCircleLines((int)sp.x, (int)sp.y, 6.0f, acc);
    DrawText("C", (int)sp.x - 4, (int)sp.y - 6, 10, acc);
    int distM = (int)((bestI - i0) * 2.0f);
    char buf[24];
    snprintf(buf, sizeof(buf), "%dm", distM);
    int tw = MeasureText(buf, 10);
    DrawText(buf, (int)sp.x - tw / 2, (int)sp.y + 8, 10, acc);
}

static void MinimapPoisDraw(Vector2 ctr, Vector3 player, float cs,
                            float sn)
{
    const char *cur = TrackName(TrackCurrent());
    if (!cur || cur[0] == '\0') return;
    Vector3 st = TrackStartPos();
    for (int i = 0; i < PoisCount(); i++) {
        const PoiDef *p = PoisGet(i);
        if (!p || strcmp(p->pista, cur) != 0) continue;
        Vector3 w = { st.x + p->dx, st.y, st.z + p->dz };
        float dx = w.x - player.x, dz = w.z - player.z;
        if (dx * dx + dz * dz > JPN_MAP_VIEW_R * JPN_MAP_VIEW_R * 4.0f)
            continue;
        Vector2 sp = MapWorldToScreen(w, ctr, player, cs, sn);
        Color c = RAYWHITE;
        bool square = false;
        if (strcmp(p->tipo, "taller") == 0) {
            c = UI_ACCENT;
            square = true;
        } else if (strcmp(p->tipo, "reunion") == 0) {
            c = SKYBLUE;
        } else if (strcmp(p->tipo, "salida") == 0) {
            c = LIME;
        }
        if (square) {
            DrawRectangleV((Vector2) { sp.x - 3.5f, sp.y - 3.5f },
                           (Vector2) { 7.0f, 7.0f }, c);
        } else {
            DrawCircleV(sp, 3.5f, c);
        }
        DrawCircleLines((int)sp.x, (int)sp.y, 5, BLACK);
    }
}

static void MinimapFurnitureDrawRot(Vector2 ctr, Vector3 player, float cs,
                                    float sn)
{
    int n = JaponFurnitureCount();
    for (int i = 0; i < n; i++) {
        int kind = -1;
        Vector3 p = JaponFurniturePos(i, &kind);
        Color c;
        float r;
        if (kind == 1) {
            c = ORANGE;
            r = 2.5f;
        } else if (kind == 5) {
            c = VIOLET;
            r = 2.0f;
        } else {
            continue;
        }
        float dx = p.x - player.x, dz = p.z - player.z;
        if (dx * dx + dz * dz > JPN_MAP_VIEW_R * JPN_MAP_VIEW_R * 4.0f)
            continue;
        Vector2 sp = MapWorldToScreen(p, ctr, player, cs, sn);
        DrawCircleV(sp, r, c);
    }
}

void JaponDebugMinimapDraw(Vector3 player)
{
    if (!MapReady()) return;
    Vector2 ctr = MapCenter();
    float half = s_mapPx * 0.5f;

    /* rumbo: tangente de la ruta en el progreso del jugador; si esta a
     * > 60 m de la via se conserva el ultimo rumbo */
    float distRoad = -1.0f;
    float u = JaponProgressAt(player.x, player.z, &distRoad);
    int n = JaponRouteCount();
    if (distRoad <= 60.0f && n > 8) {
        int i0 = (int)(u * (float)(n - 2));
        if (i0 < 0) i0 = 0;
        if (i0 > n - 3) i0 = n - 3;
        Vector3 a = JaponRoutePoint(i0);
        Vector3 b = JaponRoutePoint(i0 + 2);
        s_mapPhi = atan2f(b.x - a.x, b.z - a.z) + 3.14159f;
    }
    float cs = cosf(s_mapPhi), sn = sinf(s_mapPhi);

    DrawRectangleV((Vector2) { ctr.x - half - 2.0f, ctr.y - half - 2.0f },
                   (Vector2) { s_mapPx + 4.0f, s_mapPx + 4.0f },
                   Fade(BLACK, 0.65f));
    BeginScissorMode((int)(ctr.x - half), (int)(ctr.y - half),
                     (int)s_mapPx, (int)s_mapPx);

    /* fondo: preview.png con zoom local (ventana 2*VIEW_R) y rotacion
     * solidaria a la de la ruta */
    float tw = (float)s_map.width, th = (float)s_map.height;
    float uw = (player.x - JPN_WIN_X0) / JPN_WIN_SIZE;
    float vw = (player.z - JPN_WIN_Z0) / JPN_WIN_SIZE;
    float sw = 2.0f * JPN_MAP_VIEW_R / JPN_WIN_SIZE * tw;
    float sh = 2.0f * JPN_MAP_VIEW_R / JPN_WIN_SIZE * th;
    float sx = uw * tw - sw * 0.5f;
    float sy = vw * th - sh * 0.5f;
    if (sx < 0.0f) sx = 0.0f;
    if (sy < 0.0f) sy = 0.0f;
    if (sx + sw > tw) sx = tw - sw;
    if (sy + sh > th) sy = th - sh;
    if (sw > tw) { sw = tw; sx = 0.0f; }
    if (sh > th) { sh = th; sy = 0.0f; }
    DrawTexturePro(s_map,
                   (Rectangle) { sx, sy, sw, sh },
                   (Rectangle) { ctr.x, ctr.y, s_mapPx, s_mapPx },
                   (Vector2) { half, half }, s_mapPhi * 57.2958f,
                   WHITE);

    int i0 = (n > 8 && distRoad <= 60.0f)
                 ? (int)(u * (float)(n - 2))
                 : -1;
    if (i0 >= 0) {
        MinimapRouteDraw(ctr, player, cs, sn, i0);
        MinimapCurveGps(ctr, player, cs, sn, i0);
    }
    MinimapFurnitureDrawRot(ctr, player, cs, sn);
    MinimapPoisDraw(ctr, player, cs, sn);

    /* jugador: triangulo fijo apuntando arriba (el mapa rota) */
    DrawTriangle((Vector2) { ctr.x, ctr.y - 7.0f },
                 (Vector2) { ctr.x - 5.0f, ctr.y + 5.0f },
                 (Vector2) { ctr.x + 5.0f, ctr.y + 5.0f }, YELLOW);
    DrawCircleLines((int)ctr.x, (int)ctr.y, 8.0f, BLACK);

    /* norte dinamico en el borde */
    float nx = -sn, ny = cs;
    Vector2 np = { ctr.x + nx * (half - 10.0f),
                   ctr.y + ny * (half - 10.0f) };
    DrawText("N", (int)np.x - 4, (int)np.y - 5, 10, RAYWHITE);
    EndScissorMode();
    DrawCircleLines((int)ctr.x, (int)ctr.y, (int)half, Fade(BLACK, 0.8f));

    /* seccion actual (C7) bajo el anillo */
    if (n > 8) {
        float sNow = u * JaponRouteLength();
        const char *name = JaponSectionName(JaponSectionAt(sNow));
        if (name && name[0]) {
            int fs = 11;
            int tw2 = MeasureText(name, fs);
            int lx = (int)ctr.x - tw2 / 2;
            int ly = (int)(ctr.y + half) + 6;
            DrawRectangle(lx - 6, ly - 2, tw2 + 12, fs + 4,
                          Fade(BLACK, 0.65f));
            DrawText(name, lx, ly, fs, RAYWHITE);
        }
    }
}

void JaponDebugBugMark(Vector3 player)
{
    FILE *f = fopen(JPN_DEBUG_BUG_FILE, "a");
    if (!f) {
        TraceLog(LOG_WARNING, "japon debug: no se pudo abrir %s", JPN_DEBUG_BUG_FILE);
        return;
    }
    float distRoad = -1.0f;
    float sFrac = JaponProgressAt(player.x, player.z, &distRoad);
    float sKm = sFrac * JaponRoadLength() / 1000.0f;
    float y = JaponHeightAt(player.x, player.z);
    int tx = (int)((player.x - JPN_WIN_X0) / 256.0f);
    int tz = (int)((player.z - JPN_WIN_Z0) / 256.0f);
    time_t now = time(NULL);
    struct tm tmUtc;
    gmtime_r(&now, &tmUtc);
    char stamp[32];
    strftime(stamp, sizeof(stamp), "%Y-%m-%dT%H:%M:%SZ", &tmUtc);
    fprintf(f, "%s x=%.1f z=%.1f cota=%.1f s=%.2fkm dcarretera=%.1f chunk=(%d,%d)\n",
            stamp, player.x, player.z, y, sKm, distRoad, tx, tz);
    fclose(f);
    TraceLog(LOG_INFO, "japon debug: bug marcado en %s (s=%.2f km)", JPN_DEBUG_BUG_FILE, sKm);
}

void JaponDebugBugDump(void)
{
    FILE *f = fopen(JPN_DEBUG_BUG_FILE, "r");
    if (!f) {
        TraceLog(LOG_INFO, "japon debug: %s vacio (sin bugs marcados)", JPN_DEBUG_BUG_FILE);
        return;
    }
    int n = 0;
    char line[256];
    printf("=== %s ===\n", JPN_DEBUG_BUG_FILE);
    while (fgets(line, sizeof(line), f)) {
        fputs(line, stdout);
        n++;
    }
    fclose(f);
    printf("=== %d bugs ===\n", n);
}

void JaponDebugUnload(void)
{
    if (s_map.id != 0) {
        UnloadTexture(s_map);
        s_map.id = 0;
    }
    s_mapTried = false;
}
