#define _POSIX_C_SOURCE 200809L
#include "japon_debug.h"
#include "japon.h"
#include "pois.h"
#include "track.h"
#include "../assets/mundo_japon/japon_meta.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

#define JPN_DEBUG_ASSET_DIR "assets/mundo_japon/"
#define JPN_DEBUG_MAP_PX 220.0f
#define JPN_DEBUG_BUG_FILE "bug_report.txt"

static Texture2D s_map = { 0 };
static bool s_mapTried = false;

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

static Vector2 WorldToMap(Vector3 p, float dst)
{
    float u = (p.x - JPN_WIN_X0) / JPN_WIN_SIZE;
    float v = (p.z - JPN_WIN_Z0) / JPN_WIN_SIZE;
    if (u < 0.0f) u = 0.0f;
    if (v < 0.0f) v = 0.0f;
    if (u > 1.0f) u = 1.0f;
    if (v > 1.0f) v = 1.0f;
    return (Vector2) { dst * u, dst * v };
}

static void MinimapRouteDraw(float x, float y, float dst)
{
    int n = JaponRouteCount();
    if (n < 2) return;
    int step = n / 240 + 1;
    Vector2 prev = { 0.0f, 0.0f };
    bool havePrev = false;
    for (int i = 0; i < n; i += step) {
        Vector2 mp = WorldToMap(JaponRoutePoint(i), dst);
        Vector2 sp = { x + mp.x, y + mp.y };
        if (havePrev) DrawLineV(prev, sp, Fade(RAYWHITE, 0.35f));
        prev = sp;
        havePrev = true;
    }
}

static void MinimapPoisDraw(float x, float y, float dst)
{
    const char *cur = TrackName(TrackCurrent());
    if (!cur || cur[0] == '\0') return;
    Vector3 st = TrackStartPos();
    for (int i = 0; i < PoisCount(); i++) {
        const PoiDef *p = PoisGet(i);
        if (!p || strcmp(p->pista, cur) != 0) continue;
        Vector3 w = { st.x + p->dx, st.y, st.z + p->dz };
        Vector2 mp = WorldToMap(w, dst);
        Vector2 sp = { x + mp.x, y + mp.y };
        Color c = RAYWHITE;
        bool square = false;
        if (strcmp(p->tipo, "taller") == 0) {
            c = GOLD;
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

static void MinimapFurnitureDraw(float x, float y, float dst)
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
        Vector2 mp = WorldToMap(p, dst);
        DrawCircleV((Vector2) { x + mp.x, y + mp.y }, r, c);
    }
}

void JaponDebugMinimapDraw(Vector3 player)
{
    if (!MapReady()) return;
    float x = (float)GetScreenWidth() - JPN_DEBUG_MAP_PX - 12.0f;
    float legendY = 12.0f + JPN_DEBUG_MAP_PX + 4.0f;
    DrawRectangle((int)x - 2, 10, (int)JPN_DEBUG_MAP_PX + 4,
                  (int)(legendY + 22.0f) - 10, Fade(BLACK, 0.65f));
    DrawTexturePro(s_map,
                   (Rectangle) { 0.0f, 0.0f, (float)s_map.width, (float)s_map.height },
                   (Rectangle) { x, 12.0f, JPN_DEBUG_MAP_PX, JPN_DEBUG_MAP_PX },
                   (Vector2) { 0.0f, 0.0f }, 0.0f, WHITE);
    MinimapRouteDraw(x, 12.0f, JPN_DEBUG_MAP_PX);
    MinimapFurnitureDraw(x, 12.0f, JPN_DEBUG_MAP_PX);
    MinimapPoisDraw(x, 12.0f, JPN_DEBUG_MAP_PX);
    Vector2 mp = WorldToMap(player, JPN_DEBUG_MAP_PX);
    DrawCircleV((Vector2) { x + mp.x, 12.0f + mp.y }, 4.0f, YELLOW);
    DrawCircleLines((int)(x + mp.x), (int)(12.0f + mp.y), 6.0f, BLACK);
    DrawText("taller", (int)x + 6, (int)legendY, 10, GOLD);
    DrawText("reunion", (int)x + 52, (int)legendY, 10, SKYBLUE);
    DrawText("salida", (int)x + 104, (int)legendY, 10, LIME);
    DrawText("ruta", (int)x + 148, (int)legendY, 10, Fade(RAYWHITE, 0.7f));
    DrawText("tienda", (int)x + 6, (int)legendY + 11, 10, ORANGE);
    DrawText("semaforo", (int)x + 52, (int)legendY + 11, 10, VIOLET);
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
