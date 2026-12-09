#include "vbuttons.h"
#include "input.h"
#include "ui_core.h"

#include <math.h>
#include <string.h>

/* Toma de poses tactil (peticion admin): overlay de botones que alimenta
   IsActionDown y los IsMenu* sin tocar ni car.c ni las pantallas. En
   escritorio el raton cuenta como punto de tacto 0 de raylib, asi que el
   overlay es probabile con capturas y tests. En Android va activado por
   defecto; en escritorio se alterna con F5. */

#if defined(PLATFORM_ANDROID)
static bool s_enabled = true;
#else
static bool s_enabled = false;
#endif

#define VB_MAX_ZONES 16

typedef struct {
    Vector2 c;    /* centro (zona circular cuando r > 0) */
    float r;
    Rectangle rc; /* o rectangulo (r <= 0) */
} VbZone;

static VbZone s_zones[VB_MAX_ZONES];
static int  s_zoneAction[VB_MAX_ZONES]; /* GameAction o -1 */
static int  s_zoneMenu[VB_MAX_ZONES];   /* VbMenuZone o -1 */
static int  s_zoneN = 0;

static bool s_hold[INPUT_ACTION_COUNT];
static bool s_zoneTouched[VB_MAX_ZONES];
static bool s_zonePrev[VB_MAX_ZONES];
static bool s_menuEdge[VB_MENU_COUNT];
static bool s_pauseEdge = false;

static bool s_injectOn = false;
static int  s_injectN = 0;
static Vector2 s_injectPts[8];

void VbTestInjectTouch(bool on, int count, const Vector2 *pts)
{
    s_injectOn = on;
    if (on && pts && count > 0) {
        s_injectN = (count > 8) ? 8 : count;
        for (int i = 0; i < s_injectN; i++) s_injectPts[i] = pts[i];
    } else {
        s_injectN = 0;
    }
}

bool VbEnabled(void) { return s_enabled; }

void VbToggle(void) { s_enabled = !s_enabled; }

bool VbActionDown(int action)
{
    if (!s_enabled || action < 0 || action >= INPUT_ACTION_COUNT) return false;
    return s_hold[action];
}

bool VbMenuPressed(VbMenuZone zone)
{
    if (!s_enabled || zone < 0 || zone >= VB_MENU_COUNT) return false;
    return s_menuEdge[zone];
}

bool VbPausePressed(void) { return s_pauseEdge; }

static bool ZoneHit(const VbZone *z, Vector2 p)
{
    if (z->r > 0.0f) {
        float dx = p.x - z->c.x, dy = p.y - z->c.y;
        return (dx * dx + dy * dy) <= z->r * z->r;
    }
    return (p.x >= z->rc.x && p.x <= z->rc.x + z->rc.width
         && p.y >= z->rc.y && p.y <= z->rc.y + z->rc.height);
}

static void AddCircle(Vector2 c, float r, int action, int menu)
{
    if (s_zoneN >= VB_MAX_ZONES) return;
    s_zones[s_zoneN].c = c;
    s_zones[s_zoneN].r = r;
    s_zoneAction[s_zoneN] = action;
    s_zoneMenu[s_zoneN] = menu;
    s_zoneN++;
}

static void AddRect(Rectangle rc, int action, int menu)
{
    if (s_zoneN >= VB_MAX_ZONES) return;
    s_zones[s_zoneN].rc = rc;
    s_zones[s_zoneN].r = 0.0f;
    s_zoneAction[s_zoneN] = action;
    s_zoneMenu[s_zoneN] = menu;
    s_zoneN++;
}

/* Zonas por modo (recalculadas cada frame: dependen de la resolucion).
   Acciones primero; la pausa es el rect final sin menu (flanco propio). */
static void BuildZones(VbMode mode)
{
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    s_zoneN = 0;
    memset(s_zoneTouched, 0, sizeof(s_zoneTouched));

    if (mode == VB_MODE_GAME) {
        AddCircle((Vector2){ 76*s, sh - 96*s }, 46*s, INPUT_LEFT, -1);
        AddCircle((Vector2){ 190*s, sh - 96*s }, 46*s, INPUT_RIGHT, -1);
        AddCircle((Vector2){ sw - 92*s, sh - 100*s }, 58*s, INPUT_ACCELERATE, -1);
        AddCircle((Vector2){ sw - 218*s, sh - 84*s }, 46*s, INPUT_BRAKE, -1);
        AddCircle((Vector2){ sw - 152*s, sh - 208*s }, 40*s, INPUT_HANDBRAKE, -1);
        AddCircle((Vector2){ sw - 52*s, sh - 216*s }, 40*s, INPUT_NITRO, -1);
        AddRect((Rectangle){ sw - 60*s, 14*s, 44*s, 44*s }, -1, -1);
    } else {
        float by = sh - 54*s;
        AddCircle((Vector2){ sw/2.0f - 168*s, by }, 38*s, -1, VB_MENU_LEFT);
        AddCircle((Vector2){ sw/2.0f - 84*s, by }, 38*s, -1, VB_MENU_DOWN);
        AddCircle((Vector2){ sw/2.0f, by }, 38*s, -1, VB_MENU_UP);
        AddCircle((Vector2){ sw/2.0f + 84*s, by }, 38*s, -1, VB_MENU_RIGHT);
        AddCircle((Vector2){ sw/2.0f + 180*s, by }, 48*s, -1, VB_MENU_CONFIRM);
        AddRect((Rectangle){ 12*s, 12*s, 96*s, 46*s }, -1, VB_MENU_BACK);
    }
}

void VbUpdate(VbMode mode)
{
    for (int z = 0; z < VB_MENU_COUNT; z++) s_menuEdge[z] = false;
    s_pauseEdge = false;
    for (int a = 0; a < INPUT_ACTION_COUNT; a++) s_hold[a] = false;
    if (!s_enabled) {
        memset(s_zonePrev, 0, sizeof(s_zonePrev));
        return;
    }

    BuildZones(mode);

    int n;
    if (s_injectOn) {
        n = s_injectN;
    } else {
        n = GetTouchPointCount();
    }
    if (n > 8) n = 8;
    for (int t = 0; t < n; t++) {
        Vector2 p = s_injectOn ? s_injectPts[t] : GetTouchPosition(t);
        for (int zi = 0; zi < s_zoneN; zi++) {
            if (!ZoneHit(&s_zones[zi], p)) continue;
            s_zoneTouched[zi] = true;
            int act = s_zoneAction[zi], mn = s_zoneMenu[zi];
            if (act >= 0) s_hold[act] = true;
            if (mn >= 0 && mn < VB_MENU_COUNT && !s_zonePrev[zi])
                s_menuEdge[mn] = true;
            if (act < 0 && mn < 0 && !s_zonePrev[zi])
                s_pauseEdge = true;
        }
    }
    for (int zi = 0; zi < s_zoneN; zi++) s_zonePrev[zi] = s_zoneTouched[zi];
}

void VbInit(void) { /* todo el estado es estatico */ }

/* --- Dibujo -------------------------------------------------------------- */

static void DrawTriBtn(Vector2 c, float r, float deg, bool down, Color ring)
{
    Color fill = down ? Fade(UI_ACCENT, 0.40f) : Fade(BLACK, 0.38f);
    Color line = down ? UI_ACCENT : ring;
    DrawCircleV(c, r, fill);
    DrawCircleLines((int)c.x, (int)c.y, r, line);
    Vector2 v[3];
    for (int i = 0; i < 3; i++) {
        float a = deg * DEG2RAD + i * (2.0f * 3.1415926f / 3.0f);
        v[i] = (Vector2){ c.x + cosf(a) * r * 0.40f, c.y + sinf(a) * r * 0.40f };
    }
    DrawTriangle(v[0], v[2], v[1], down ? UI_ACCENT : Fade(RAYWHITE, 0.85f));
}

static void DrawCircleBtn(Vector2 c, float r, const char *label, int fs,
                          bool down, Color ring)
{
    Color fill = down ? Fade(UI_ACCENT, 0.40f) : Fade(BLACK, 0.38f);
    Color line = down ? UI_ACCENT : ring;
    DrawCircleV(c, r, fill);
    DrawCircleLines((int)c.x, (int)c.y, r, line);
    if (label && label[0])
        UIText(label, (int)(c.x - UIMeasureText(label, fs) / 2.0f),
               (int)(c.y - fs / 2.0f), fs,
               down ? UI_ACCENT : Fade(RAYWHITE, 0.9f));
}

static void DrawRectBtn(Rectangle rc, const char *label, int fs, bool down)
{
    Color fill = down ? Fade(UI_ACCENT, 0.40f) : Fade(BLACK, 0.38f);
    Color line = down ? UI_ACCENT : Fade(WHITE, 0.5f);
    DrawRectangleRec(rc, fill);
    DrawRectangleLinesEx(rc, 1.5f, line);
    if (label && label[0])
        UIText(label, (int)(rc.x + rc.width/2.0f - UIMeasureText(label, fs)/2.0f),
               (int)(rc.y + rc.height/2.0f - fs/2.0f), fs,
               down ? UI_ACCENT : Fade(RAYWHITE, 0.9f));
}

void VbDraw(VbMode mode)
{
    if (!s_enabled) return;
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    Color ring = Fade(WHITE, 0.5f);

    if (mode == VB_MODE_GAME) {
        DrawTriBtn((Vector2){ 76*s, sh - 96*s }, 46*s, 180.0f,
                   s_hold[INPUT_LEFT], ring);
        DrawTriBtn((Vector2){ 190*s, sh - 96*s }, 46*s, 0.0f,
                   s_hold[INPUT_RIGHT], ring);
        DrawCircleBtn((Vector2){ sw - 92*s, sh - 100*s }, 58*s, "GAS",
                      (int)(18*s), s_hold[INPUT_ACCELERATE], ring);
        DrawCircleBtn((Vector2){ sw - 218*s, sh - 84*s }, 46*s, "FRENO",
                      (int)(14*s), s_hold[INPUT_BRAKE], ring);
        DrawCircleBtn((Vector2){ sw - 152*s, sh - 208*s }, 40*s, "MANO",
                      (int)(13*s), s_hold[INPUT_HANDBRAKE], ring);
        DrawCircleBtn((Vector2){ sw - 52*s, sh - 216*s }, 40*s, "NITRO",
                      (int)(12*s), s_hold[INPUT_NITRO], ring);
        DrawRectBtn((Rectangle){ sw - 60*s, 14*s, 44*s, 44*s }, "||",
                    (int)(20*s), false);
    } else {
        float by = sh - 54*s;
        DrawTriBtn((Vector2){ sw/2.0f - 168*s, by }, 38*s, 180.0f,
                   s_menuEdge[VB_MENU_LEFT], ring);
        DrawTriBtn((Vector2){ sw/2.0f - 84*s, by }, 38*s, 90.0f,
                   s_menuEdge[VB_MENU_DOWN], ring);
        DrawTriBtn((Vector2){ sw/2.0f, by }, 38*s, 270.0f,
                   s_menuEdge[VB_MENU_UP], ring);
        DrawTriBtn((Vector2){ sw/2.0f + 84*s, by }, 38*s, 0.0f,
                   s_menuEdge[VB_MENU_RIGHT], ring);
        DrawCircleBtn((Vector2){ sw/2.0f + 180*s, by }, 48*s, "OK",
                      (int)(20*s), s_menuEdge[VB_MENU_CONFIRM], ring);
        DrawRectBtn((Rectangle){ 12*s, 12*s, 96*s, 46*s }, "< ATRAS",
                    (int)(15*s), s_menuEdge[VB_MENU_BACK]);
    }
}
