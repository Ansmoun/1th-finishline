#include "ui_core.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

static float currentScale = 1.0f;

static Font s_font;
static bool s_fontTried = false;
static bool s_fontOk = false;
static Font s_fontDisplay;
static bool s_fontDisplayTried = false;
static bool s_fontDisplayOk = false;
static Font s_fontTech;
static bool s_fontTechTried = false;
static bool s_fontTechOk = false;
static Font s_fontMenu;
static bool s_fontMenuTried = false;
static bool s_fontMenuOk = false;

static void UILoadFontEx(Font *out, bool *ok, const char *path)
{
    static const int codepoints[] = {
        0x00BF, 0x00A1, 0x00B0, 0x00A9,
        0x00C1, 0x00C9, 0x00CD, 0x00D1, 0x00D3, 0x00DA, 0x00DC,
        0x00E1, 0x00E9, 0x00ED, 0x00F1, 0x00F3, 0x00FA, 0x00FC,
        0x2014,
    };
    int cps[128 + 19];
    for (int i = 0; i < 95; i++) cps[i] = 32 + i;
    for (int i = 0; i < 19; i++) cps[95 + i] = codepoints[i];
    *out = LoadFontEx(path, 64, cps, 95 + 19);
    if (out->texture.id != 0) {
        SetTextureFilter(out->texture, TEXTURE_FILTER_BILINEAR);
        *ok = true;
    }
}

static void UIFontEnsure(void)
{
    if (s_fontTried) return;
    s_fontTried = true;
    UILoadFontEx(&s_font, &s_fontOk, "assets/fonts/Rajdhani-Bold.ttf");
}

static void UIDisplayEnsure(void)
{
    if (s_fontDisplayTried) return;
    s_fontDisplayTried = true;
    UIFontEnsure();
    s_fontDisplay = LoadFontEx("assets/fonts/ChakraPetch-BoldItalic.ttf", 64, 0, 0);
    if (s_fontDisplay.texture.id != 0) {
        SetTextureFilter(s_fontDisplay.texture, TEXTURE_FILTER_BILINEAR);
        s_fontDisplayOk = true;
    } else {
        s_fontDisplay = s_font;
        s_fontDisplayOk = s_fontOk;
    }
}

static void UITechEnsure(void)
{
    if (s_fontTechTried) return;
    s_fontTechTried = true;
    UILoadFontEx(&s_fontTech, &s_fontTechOk, "assets/fonts/Orbitron-ExtraBold.ttf");
    if (!s_fontTechOk) {
        UIDisplayEnsure();
        s_fontTech = s_fontDisplay;
        s_fontTechOk = s_fontDisplayOk;
    }
}

static void UIMenuEnsure(void)
{
    if (s_fontMenuTried) return;
    s_fontMenuTried = true;
    UILoadFontEx(&s_fontMenu, &s_fontMenuOk, "assets/fonts/Teko-SemiBold.ttf");
    if (!s_fontMenuOk) {
        UIFontEnsure();
        s_fontMenu = s_font;
        s_fontMenuOk = s_fontOk;
    }
}

void UITextTech(const char *text, int x, int y, int fontSize, Color color)
{
    UITechEnsure();
    if (s_fontTechOk) {
        DrawTextEx(s_fontTech, text, (Vector2){ (float)x, (float)y }, (float)fontSize,
                   (float)fontSize / 10.0f, color);
    } else {
        UIText(text, x, y, fontSize, color);
    }
}

int UIMeasureTech(const char *text, int fontSize)
{
    UITechEnsure();
    if (s_fontTechOk) {
        Vector2 v = MeasureTextEx(s_fontTech, text, (float)fontSize, (float)fontSize / 10.0f);
        return (int)v.x;
    }
    return UIMeasureText(text, fontSize);
}

void UITextMenu(const char *text, int x, int y, int fontSize, Color color)
{
    UIMenuEnsure();
    if (s_fontMenuOk) {
        DrawTextEx(s_fontMenu, text, (Vector2){ (float)x, (float)y }, (float)fontSize,
                   (float)fontSize / 14.0f, color);
    } else {
        UIText(text, x, y, fontSize, color);
    }
}

int UIMeasureMenu(const char *text, int fontSize)
{
    UIMenuEnsure();
    if (s_fontMenuOk) {
        Vector2 v = MeasureTextEx(s_fontMenu, text, (float)fontSize, (float)fontSize / 14.0f);
        return (int)v.x;
    }
    return UIMeasureText(text, fontSize);
}

void UITextDisplay(const char *text, int x, int y, int fontSize, Color color)
{
    UIDisplayEnsure();
    if (s_fontDisplayOk) {
        DrawTextEx(s_fontDisplay, text, (Vector2){ (float)x, (float)y }, (float)fontSize,
                   (float)fontSize / 12.0f, color);
    } else {
        UIText(text, x, y, fontSize, color);
    }
}

int UIMeasureDisplay(const char *text, int fontSize)
{
    UIDisplayEnsure();
    if (s_fontDisplayOk) {
        Vector2 v = MeasureTextEx(s_fontDisplay, text, (float)fontSize, (float)fontSize / 12.0f);
        return (int)v.x;
    }
    return UIMeasureText(text, fontSize);
}

void UIDrawLogo(const char *mainTitle, const char *subtitle, int cx, int y,
                float titleSize, float subtitleSize)
{
    UIDisplayEnsure();
    if (!s_fontDisplayOk) {
        UIText(mainTitle, cx - UIMeasureText(mainTitle, (int)titleSize) / 2, (int)y,
               (int)titleSize, UI_ACCENT);
        if (subtitle && subtitleSize > 0.0f)
            UIText(subtitle, cx - UIMeasureText(subtitle, (int)subtitleSize) / 2,
                   (int)(y + titleSize + 6.0f), (int)subtitleSize, LIGHTGRAY);
        return;
    }
    int tw = UIMeasureDisplay(mainTitle, (int)titleSize);
    int x = cx - tw / 2;
    Vector2 pos = { (float)x, y };
    float spacing = titleSize / 12.0f;
    /* sombra dura negra desplazada (estetica 2000s: borde duro, sin blur) */
    DrawTextEx(s_fontDisplay, mainTitle, (Vector2){ pos.x + titleSize * 0.055f,
               pos.y + titleSize * 0.055f }, titleSize, spacing, BLACK);
    /* cuerpo dorado con núcleo claro arriba (gradiente de 2 pasos) */
    DrawTextEx(s_fontDisplay, mainTitle, pos, titleSize, spacing, UI_ACCENT);
    DrawTextEx(s_fontDisplay, mainTitle, (Vector2){ pos.x, pos.y - titleSize * 0.045f },
               titleSize, spacing, UI_ACCENT_HI);
    /* banda de acento con muesca bajo el titulo */
    int bandY = (int)(y + titleSize * 1.02f);
    int bandH = (int)(titleSize * 0.10f);
    DrawRectangle(x, bandY, tw, bandH, UI_ACCENT);
    DrawRectangle(x + tw - bandH * 3, bandY, bandH * 3, bandH, UI_ACCENT_HI);
    DrawTriangle((Vector2){ (float)x + tw + bandH * 2.0f, (float)bandY },
                 (Vector2){ (float)x + tw + bandH * 2.0f, (float)(bandY + bandH) },
                 (Vector2){ (float)x + tw, (float)(bandY + bandH) }, UI_ACCENT);
    if (subtitle && subtitleSize > 0.0f) {
        int sw = UIMeasureDisplay(subtitle, (int)subtitleSize);
        UITextDisplay(subtitle, cx - sw / 2, (int)(bandY + bandH + titleSize * 0.16f),
                      (int)subtitleSize, Fade(RAYWHITE, 0.92f));
    }
}

void UIText(const char *text, int x, int y, int fontSize, Color color)
{
    UIFontEnsure();
    if (s_fontOk) {
        DrawTextEx(s_font, text, (Vector2){ (float)x, (float)y }, (float)fontSize,
                   (float)fontSize / 10.0f, color);
    } else {
        DrawText(text, x, y, fontSize, color);
    }
}

int UIMeasureText(const char *text, int fontSize)
{
    UIFontEnsure();
    if (s_fontOk) {
        Vector2 v = MeasureTextEx(s_font, text, (float)fontSize, (float)fontSize / 10.0f);
        return (int)v.x;
    }
    return MeasureText(text, fontSize);
}

void UI_SetScale(float scale) {
    currentScale = scale;
}

float UIGetScale(void) {
    return currentScale;
}

float UIHudS(void)
{
    float sx = (float)GetScreenWidth() / 960.0f;
    float sy = (float)GetScreenHeight() / 540.0f;
    float s = (sx < sy) ? sx : sy;
    if (s < 0.55f) s = 0.55f;
    if (s > 2.0f) s = 2.0f;
    return s;
}

void UIAnchor(float ax, float ay, float dx, float dy, int *outX, int *outY)
{
    float s = UIHudS();
    if (outX) *outX = (int)(ax * (float)GetScreenWidth() + dx * s);
    if (outY) *outY = (int)(ay * (float)GetScreenHeight() + dy * s);
}

float UIGetPulse(void) {
    float time = (float)GetTime();
    return (sinf(time * 2.0f) + 1.0f) * 0.5f;
}

void UIDrawBackground(void) {
    int bands = 20;
    int bandHeight = GetScreenHeight() / bands;
    for (int i = 0; i < bands; i++) {
        float t = (float)i / (float)bands;
        unsigned char r = (unsigned char)(15 + t * 25);
        unsigned char g = (unsigned char)(5 + t * 10);
        unsigned char b = (unsigned char)(35 + t * 45);
        DrawRectangle(0, i * bandHeight, GetScreenWidth(), bandHeight + 1, (Color){r, g, b, 255});
    }
    for (int i = 0; i < 5; i++) {
        int y = 100 + i * 90;
        DrawLine(50, y, GetScreenWidth() - 50, y, Fade(RED, 0.15f));
    }
    DrawTriangle((Vector2){10, 10}, (Vector2){50, 10}, (Vector2){10, 50}, Fade(RED, 0.6f));
    DrawTriangle((Vector2){GetScreenWidth() - 10, GetScreenHeight() - 60},
                 (Vector2){GetScreenWidth() - 50, GetScreenHeight() - 60},
                 (Vector2){GetScreenWidth() - 10, GetScreenHeight() - 100}, Fade(RED, 0.6f));
}

/* Fondos 2D pintados (OpenGameArt, CC0: docs/verificacion/fondos/).
   Cover + velo; fallback procedural si el PNG no carga. */
static Texture2D UiBgTex(const char *rel)
{
    static Texture2D city = { 0 };
    static Texture2D moon = { 0 };
    static bool triedCity = false, triedMoon = false;
    Texture2D *slot = (rel[0] == 'c') ? &city : &moon;
    bool *tried = (rel[0] == 'c') ? &triedCity : &triedMoon;
    if (!*tried) {
        *tried = true;
        if (FileExists(rel)) *slot = LoadTexture(rel);
    }
    return (*slot).id != 0 ? *slot : (Texture2D){ 0 };
}

static void UiDrawBgCover(Texture2D bg, float veil)
{
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    float k = fmaxf((float)sw / bg.width, (float)sh / bg.height);
    int dw = (int)(bg.width * k), dh = (int)(bg.height * k);
    DrawTexturePro(bg,
                   (Rectangle){ 0, 0, (float)bg.width, (float)bg.height },
                   (Rectangle){ (sw - dw) / 2, (sh - dh) / 2, (float)dw, (float)dh },
                   (Vector2){ 0, 0 }, 0.0f, WHITE);
    DrawRectangle(0, 0, sw, sh, Fade(BLACK, veil));
    for (int k2 = 0; k2 < 18; k2++) {
        float f = (float)k2 / 18.0f;
        DrawRectangle(0, (int)(sh * (0.45f + 0.55f * f)), sw, 1,
                      Fade(BLACK, 0.10f + 0.55f * f));
    }
}

void UIDrawOptionsBackground(void) {
    float time = (float)GetTime();
    Texture2D bg = UiBgTex("assets/backgrounds/night_fullmoon.png");
    if (bg.id != 0) {
        UiDrawBgCover(bg, 0.62f);
    } else {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){20, 20, 30, 255});
    }
    float scrollSpeed = 15.0f;
    float offset = fmodf(time * scrollSpeed, 40.0f);
    for (float x = -40.0f + offset; x < GetScreenWidth() + 40.0f; x += 40.0f)
        DrawLineEx((Vector2){x, 0}, (Vector2){x, (float)GetScreenHeight()}, 1.0f, Fade(WHITE, 0.04f));
    for (float y = -40.0f + offset; y < GetScreenHeight() + 40.0f; y += 40.0f)
        DrawLineEx((Vector2){0, y}, (Vector2){(float)GetScreenWidth(), y}, 1.0f, Fade(WHITE, 0.04f));
}

static void UIDrawNightRoad(void);

void UIDrawMenuBackground(void) {
    Texture2D bg = UiBgTex("assets/backgrounds/citynight.png");
    if (bg.id != 0) {
        UiDrawBgCover(bg, 0.52f);
        return;
    }
    UIDrawNightRoad();
}

static float PRand(int i) {
    float x = sinf((float)i * 127.1f) * 43758.5453f;
    return x - floorf(x);
}

/* U6: carretera nocturna en pseudo-3D por codigo (sin assets, barata:
   ~120 rects/lineas por frame). */
static void UIDrawNightRoad(void) {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    float time = (float)GetTime();
    float s = UIHudS();
    float hY = sh * 0.58f;
    float vpX = sw * 0.16f;

    for (int i = 0; i < 14; i++) {
        float t = (float)i / 14.0f;
        unsigned char r = (unsigned char)(6 + t * 34);
        unsigned char g = (unsigned char)(5 + t * 12);
        unsigned char b = (unsigned char)(18 + t * 34);
        DrawRectangle(0, (int)(i * hY / 14), sw, (int)(hY / 14) + 1, (Color){r, g, b, 255});
    }
    for (int k = 0; k < 42; k++) {
        float x = PRand(k) * (float)sw;
        float y = PRand(k + 50) * hY * 0.85f;
        float tw = 0.35f + 0.45f * PRand(k + 100)
                 + 0.2f * sinf(time * (1.0f + PRand(k + 7)) + k);
        if (tw < 0.05f) continue;
        DrawPixel((int)x, (int)y, Fade(RAYWHITE, tw));
    }
    {
        float mx = sw * 0.78f, my = hY * 0.28f, mr = 16.0f * s;
        DrawCircle((int)mx, (int)my, mr * 2.4f, Fade((Color){200, 210, 255, 255}, 0.05f));
        DrawCircle((int)mx, (int)my, mr * 1.6f, Fade((Color){200, 210, 255, 255}, 0.07f));
        DrawCircle((int)mx, (int)my, mr, (Color){222, 228, 245, 255});
        DrawCircle((int)(mx - mr * 0.35f), (int)(my - mr * 0.25f), mr * 0.22f, Fade((Color){160, 170, 200, 255}, 0.7f));
        DrawCircle((int)(mx + mr * 0.3f), (int)(my + mr * 0.3f), mr * 0.16f, Fade((Color){160, 170, 200, 255}, 0.7f));
    }
    {
        float bx = 0.0f;
        int i = 0;
        while (bx < (float)sw && i < 48) {
            float w = (26.0f + PRand(i) * 64.0f) * s;
            float hgt = (26.0f + PRand(i + 40) * 96.0f) * s;
            DrawRectangle((int)bx, (int)(hY - hgt), (int)w + 1, (int)hgt + 1,
                          (Color){11, 9, 22, 255});
            if (PRand(i + 80) > 0.45f) {
                int wins = 2 + (int)(PRand(i + 120) * 3.0f);
                for (int wn = 0; wn < wins; wn++) {
                    float wx = bx + 3.0f * s + PRand(i + 160 + wn) * (w - 8.0f * s);
                    float wy = hY - hgt + 3.0f * s + PRand(i + 200 + wn) * (hgt - 10.0f * s);
                    DrawRectangle((int)wx, (int)wy, (int)(3 * s), (int)(4 * s),
                                  Fade((Color){255, 205, 90, 255}, 0.55f));
                }
            }
            bx += w + 2.0f * s;
            i++;
        }
    }
    DrawRectangle(0, (int)hY, sw, sh - (int)hY, (Color){9, 9, 13, 255});
    {
        float botHalf = sw * 0.62f;
        DrawTriangle((Vector2){vpX, hY},
                     (Vector2){vpX - botHalf, (float)sh},
                     (Vector2){vpX + botHalf, (float)sh},
                     (Color){26, 26, 31, 255});
        DrawLineEx((Vector2){vpX, hY}, (Vector2){vpX - botHalf, (float)sh}, 2.0f, Fade(WHITE, 0.35f));
        DrawLineEx((Vector2){vpX, hY}, (Vector2){vpX + botHalf, (float)sh}, 2.0f, Fade(WHITE, 0.35f));
        float frac = fmodf(time * 1.4f, 1.0f);
        for (int k = 0; k < 13; k++) {
            float z = (float)k + 1.0f - frac;
            if (z < 0.14f) continue;
            float y = hY + (float)(sh - (int)hY) / z;
            if (y > (float)sh) continue;
            float halfw = (sw * 0.018f) / z;
            float dhh = ((float)sh - hY) * 0.14f / z;
            if (dhh > sh * 0.2f) dhh = sh * 0.2f;
            unsigned char a = (unsigned char)(200.0f / (1.0f + z * 0.25f));
            DrawRectangle((int)(vpX - halfw), (int)(y - dhh), (int)(halfw * 2.0f) + 1,
                          (int)dhh + 1, (Color){228, 226, 190, a});
            float postH = ((float)sh - hY) * 0.07f / z;
            if (postH > sh * 0.1f) postH = sh * 0.1f;
            float ex = (sw * 0.42f) / z;
            DrawRectangle((int)(vpX - ex), (int)(y - postH), (int)(3.0f / z) + 1,
                          (int)postH + 1, (Color){70, 74, 84, 255});
            DrawRectangle((int)(vpX + ex), (int)(y - postH), (int)(3.0f / z) + 1,
                          (int)postH + 1, (Color){70, 74, 84, 255});
        }
    }
    {
        float bob = sinf(time * 9.0f) * 1.5f * s;
        float cx = vpX;
        float cy = sh * 0.87f + bob;
        float bw = sw * 0.17f, bh = sw * 0.030f;
        DrawTriangle((Vector2){cx - bw * 0.30f, cy - bh * 1.15f},
                     (Vector2){cx + bw * 0.30f, cy - bh * 1.15f},
                     (Vector2){cx + bw * 0.24f, cy}, Fade(BLACK, 0.85f));
        DrawTriangle((Vector2){cx - bw * 0.30f, cy - bh * 1.15f},
                     (Vector2){cx + bw * 0.24f, cy},
                     (Vector2){cx - bw * 0.24f, cy}, Fade(BLACK, 0.85f));
        DrawRectangle((int)(cx - bw / 2), (int)cy, (int)bw, (int)bh + 1,
                      (Color){16, 14, 20, 255});
        for (int d = 0; d < 2; d++) {
            float lx = cx + (d == 0 ? -bw * 0.34f : bw * 0.34f);
            DrawRectangle((int)(lx - 5 * s), (int)(cy + bh * 0.25f),
                          (int)(10 * s), (int)(4 * s), (Color){255, 46, 46, 255});
            DrawRectangle((int)(lx - 9 * s), (int)(cy + bh * 0.1f),
                          (int)(18 * s), (int)(10 * s), Fade((Color){255, 40, 40, 255}, 0.16f));
        }
        DrawTriangle((Vector2){cx - bw * 0.18f, cy},
                     (Vector2){cx + bw * 0.18f, cy},
                     (Vector2){vpX + sw * 0.05f, hY + 6.0f * s},
                     Fade((Color){255, 244, 200, 255}, 0.05f));
        DrawTriangle((Vector2){cx - bw * 0.18f, cy},
                     (Vector2){vpX + sw * 0.05f, hY + 6.0f * s},
                     (Vector2){vpX + sw * 0.10f, hY + 6.0f * s},
                     Fade((Color){255, 244, 200, 255}, 0.05f));
    }
}

void UIDrawIcon(UIIcon kind, int x, int y, int size, Color c) {
    float f = (float)size;
    switch (kind) {
    case UI_ICON_FLAG:
        DrawRectangle(x, y, (int)(f * 0.10f), size, c);
        DrawTriangle((Vector2){(float)x + f * 0.10f, (float)y},
                     (Vector2){(float)x + f, (float)y + f * 0.18f},
                     (Vector2){(float)x + f * 0.10f, (float)y + f * 0.42f}, c);
        break;
    case UI_ICON_WRENCH:
        DrawLineEx((Vector2){(float)x + f * 0.2f, (float)y + f * 0.8f},
                   (Vector2){(float)x + f * 0.7f, (float)y + f * 0.3f}, f * 0.18f, c);
        DrawCircle((int)(x + f * 0.75f), (int)(y + f * 0.25f), f * 0.24f, c);
        DrawCircle((int)(x + f * 0.75f), (int)(y + f * 0.25f), f * 0.10f, Fade(BLACK, 0.0f));
        DrawCircleLines((int)(x + f * 0.75f), (int)(y + f * 0.25f), f * 0.11f, Fade(BLACK, 0.55f));
        break;
    case UI_ICON_CHART:
        DrawRectangle(x, y + (int)(f * 0.55f), (int)(f * 0.22f), (int)(f * 0.45f), c);
        DrawRectangle(x + (int)(f * 0.36f), y + (int)(f * 0.3f), (int)(f * 0.22f), (int)(f * 0.7f), c);
        DrawRectangle(x + (int)(f * 0.72f), y, (int)(f * 0.22f), size, c);
        break;
    case UI_ICON_GEAR:
        DrawCircle((int)(x + f / 2), (int)(y + f / 2), f * 0.30f, c);
        for (int k = 0; k < 6; k++) {
            float ang = (float)k * 60.0f * DEG2RAD;
            float px = (float)x + f / 2 + cosf(ang) * f * 0.42f;
            float py = (float)y + f / 2 + sinf(ang) * f * 0.42f;
            DrawCircle((int)px, (int)py, f * 0.10f, c);
        }
        DrawCircle((int)(x + f / 2), (int)(y + f / 2), f * 0.12f, Fade(BLACK, 0.65f));
        break;
    case UI_ICON_EXIT:
        DrawRectangleLinesEx((Rectangle){(float)x, (float)y, f * 0.6f, (float)size},
                             f * 0.08f, c);
        DrawLineEx((Vector2){(float)x + f * 0.25f, (float)y + f * 0.5f},
                   (Vector2){(float)x + f * 0.95f, (float)y + f * 0.5f}, f * 0.10f, c);
        DrawTriangle((Vector2){(float)x + f * 0.95f, (float)y + f * 0.5f},
                     (Vector2){(float)x + f * 0.7f, (float)y + f * 0.32f},
                     (Vector2){(float)x + f * 0.7f, (float)y + f * 0.68f}, c);
        break;
    case UI_ICON_CAR:
        DrawRectangle(x, y + (int)(f * 0.45f), size, (int)(f * 0.3f), c);
        DrawRectangle(x + (int)(f * 0.2f), y + (int)(f * 0.2f), (int)(f * 0.6f),
                      (int)(f * 0.28f), c);
        DrawCircle((int)(x + f * 0.25f), (int)(y + f * 0.8f), f * 0.13f, c);
        DrawCircle((int)(x + f * 0.75f), (int)(y + f * 0.8f), f * 0.13f, c);
        break;
    case UI_ICON_PAINT:
        DrawRectangle(x + (int)(f * 0.3f), y + (int)(f * 0.25f), (int)(f * 0.4f),
                      (int)(f * 0.7f), c);
        DrawRectangle(x + (int)(f * 0.4f), y + (int)(f * 0.05f), (int)(f * 0.2f),
                      (int)(f * 0.2f), c);
        DrawCircle((int)(x + f * 0.12f), (int)(y + f * 0.15f), f * 0.06f, c);
        DrawCircle((int)(x + f * 0.08f), (int)(y + f * 0.4f), f * 0.05f, c);
        DrawCircle((int)(x + f * 0.16f), (int)(y + f * 0.62f), f * 0.045f, c);
        break;
    case UI_ICON_TIMER:
        DrawCircleLines((int)(x + f / 2), (int)(y + f * 0.55f), f * 0.38f, c);
        DrawLineEx((Vector2){(float)x + f / 2, (float)y + f * 0.55f},
                   (Vector2){(float)x + f * 0.70f, (float)y + f * 0.38f},
                   f * 0.08f, c);
        DrawRectangle(x + (int)(f * 0.38f), y, (int)(f * 0.24f), (int)(f * 0.14f), c);
        break;
    case UI_ICON_GATE:
        DrawRectangle(x, y + (int)(f * 0.1f), (int)(f * 0.12f), (int)(f * 0.8f), c);
        DrawRectangle(x + (int)(f * 0.88f), y + (int)(f * 0.1f), (int)(f * 0.12f),
                      (int)(f * 0.8f), c);
        DrawRectangle(x, y, size, (int)(f * 0.10f), c);
        DrawLineEx((Vector2){(float)x + f * 0.30f, (float)y + f * 0.85f},
                   (Vector2){(float)x + f * 0.70f, (float)y + f * 0.85f},
                   f * 0.07f, c);
        break;
    case UI_ICON_DRIFT:
        for (int k = 0; k <= 10; k++) {
            float tt = (float)k / 10.0f;
            float px = (float)x + f * (0.15f + 0.70f * tt);
            float py = (float)y + f * (0.85f - 0.55f * tt * tt);
            if (k > 0)
                DrawLineEx((Vector2){(float)x + f * (0.15f + 0.70f * (tt - 0.1f)),
                                     (float)y + f * (0.85f - 0.55f * (tt - 0.1f) * (tt - 0.1f))},
                           (Vector2){px, py}, f * 0.09f, c);
        }
        DrawLineEx((Vector2){(float)x + f * 0.62f, (float)y + f * 0.42f},
                   (Vector2){(float)x + f * 0.88f, (float)y + f * 0.30f},
                   f * 0.07f, c);
        break;
    default:
        break;
    }
}

static float s_trans = -1.0f;

void UITransitionReset(void) {
    s_trans = 0.0f;
}

void UITransitionDraw(void) {
    if (s_trans < 0.0f) return;
    s_trans += GetFrameTime();
    float a = 1.0f - s_trans / 0.35f;
    if (a <= 0.0f) { s_trans = -1.0f; return; }
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, a));
}

void UIDrawGarageBackground(void) {
    float time = (float)GetTime();
    int bands = 20, bandHeight = GetScreenHeight() / bands;
    for (int i = 0; i < bands; i++) {
        float t = (float)i / (float)bands;
        DrawRectangle(0, i * bandHeight, GetScreenWidth(), bandHeight + 1,
            (Color){(unsigned char)(25+t*15), (unsigned char)(5+t*5), (unsigned char)(45+t*25), 255});
    }
    for (int i = 0; i < 8; i++) DrawLine(40, 60+i*75, GetScreenWidth()-40, 60+i*75, Fade(RED, 0.08f));
    int bannerY = 8, bannerH = 28;
    DrawRectangle(0, bannerY, GetScreenWidth(), bannerH, RED);
    const char *txt = ">>> GARAJE >>> ";
    int textW = UIMeasureText(txt, 22);
    float offset = fmodf(time * 100.0f, textW);
    for (float x = -textW + offset; x < GetScreenWidth() + textW; x += textW)
        UIText(txt, (int)x, bannerY + 4, 22, BLACK);
}

void UIDrawPanel(UIPanel panel) {
    DrawRectangle(panel.bounds.x, panel.bounds.y, panel.bounds.width, panel.bounds.height, panel.fillColor);
    DrawRectangleLines(panel.bounds.x, panel.bounds.y, panel.bounds.width, panel.bounds.height, panel.borderColor);
    DrawRectangleLines(panel.bounds.x+2, panel.bounds.y+2, panel.bounds.width-4, panel.bounds.height-4, Fade(panel.borderColor, 0.3f));
}

void UIDrawTitle(const char *mainTitle, const char *subtitle, int titleFontSize, int subtitleFontSize) {
    float s = UIGetScale();
    int tw = UIMeasureDisplay(mainTitle, (int)(titleFontSize*s));
    int x = 30;
    UITextDisplay(mainTitle, x + (int)(4*s), 24, (int)(titleFontSize*s), BLACK);
    UITextDisplay(mainTitle, x, 20, (int)(titleFontSize*s), UI_ACCENT);
    int bandY = 20 + (int)(titleFontSize*s*1.1f);
    DrawRectangle(x, bandY, tw, (int)(4*s), UI_ACCENT);
    if (subtitle && subtitleFontSize > 0)
        UIText(subtitle, x, bandY + (int)(8*s), (int)(subtitleFontSize*s), LIGHTGRAY);
}

void UIDrawFooter(const char *helpText) {
    float s = UIGetScale();
    DrawRectangle(0, GetScreenHeight() - (int)(50*s), GetScreenWidth(), (int)(50*s), Fade(BLACK, 0.85f));
    DrawLine(0, GetScreenHeight() - (int)(50*s), GetScreenWidth(), GetScreenHeight() - (int)(50*s), UI_ACCENT);
    DrawRectangle(0, GetScreenHeight() - (int)(50*s), (int)(6*s), (int)(50*s), UI_DANGER);
    if (helpText)
        UIText(helpText, 30, GetScreenHeight() - (int)(32*s), (int)(13*s), LIGHTGRAY);
}

void UIDrawOptionList(UIOption *options, int count, int selectedIndex, Rectangle area) {
    float s = UIGetScale();
    float pulse = UIGetPulse();
    UIPanel panel = { area, UI_BG_PANEL, UI_ACCENT_DIM, 1.0f };
    UIDrawPanel(panel);
    int startY = area.y + (int)(30*s);
    int spacing = (int)(55*s);
    for (int i = 0; i < count; i++) {
        int optY = startY + i * spacing;
        if (i == selectedIndex) {
            DrawRectangle(area.x + 10, optY - 5, area.width - 20, (int)(40*s), Fade(UI_ACCENT, 0.12f + pulse*0.08f));
            DrawRectangle(area.x + 10, optY - 5, (int)(4*s), (int)(40*s), UI_ACCENT);
            DrawRectangleLines(area.x + 10, optY - 5, area.width - 20, (int)(40*s), Fade(UI_ACCENT, 0.55f));
            UIText(">>", area.x + (int)(22*s), optY, (int)(28*s), UI_ACCENT);
        }
        Color tc = (i == selectedIndex) ? RAYWHITE : Fade(LIGHTGRAY, 0.75f);
        UIText(options[i].label, area.x + (int)(60*s), optY, (int)(24*s), tc);
        if (options[i].description)
            UIText(options[i].description, area.x + (int)(60*s), optY + (int)(22*s), (int)(11*s), Fade(GRAY, 0.7f));
    }
}
