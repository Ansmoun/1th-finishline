#include "ui_core.h"
#include <math.h>
#include <string.h>

static float currentScale = 1.0f;

static Font s_font;
static bool s_fontTried = false;
static bool s_fontOk = false;

static void UIFontEnsure(void)
{
    if (s_fontTried) return;
    s_fontTried = true;
    static const int codepoints[] = {
        0x00BF, 0x00A1, 0x00B0, 0x00A9,
        0x00C1, 0x00C9, 0x00CD, 0x00D1, 0x00D3, 0x00DA, 0x00DC,
        0x00E1, 0x00E9, 0x00ED, 0x00F1, 0x00F3, 0x00FA, 0x00FC,
        0x2014,
    };
    int cps[128 + 19];
    for (int i = 0; i < 95; i++) cps[i] = 32 + i;
    for (int i = 0; i < 19; i++) cps[95 + i] = codepoints[i];
    s_font = LoadFontEx("assets/fonts/Rajdhani-Bold.ttf", 64, cps, 95 + 19);
    if (s_font.texture.id != 0) {
        SetTextureFilter(s_font.texture, TEXTURE_FILTER_BILINEAR);
        s_fontOk = true;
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

void UIDrawOptionsBackground(void) {
    float time = (float)GetTime();
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), (Color){20, 20, 30, 255});
    float scrollSpeed = 15.0f;
    float offset = fmodf(time * scrollSpeed, 40.0f);
    for (float x = -40.0f + offset; x < GetScreenWidth() + 40.0f; x += 40.0f)
        DrawLineEx((Vector2){x, 0}, (Vector2){x, (float)GetScreenHeight()}, 1.0f, Fade(WHITE, 0.04f));
    for (float y = -40.0f + offset; y < GetScreenHeight() + 40.0f; y += 40.0f)
        DrawLineEx((Vector2){0, y}, (Vector2){(float)GetScreenWidth(), y}, 1.0f, Fade(WHITE, 0.04f));
}

void UIDrawMenuBackground(void) {
    float time = (float)GetTime();
    int bands = 20, bandHeight = GetScreenHeight() / bands;
    for (int i = 0; i < bands; i++) {
        float t = (float)i / (float)bands;
        DrawRectangle(0, i * bandHeight, GetScreenWidth(), bandHeight + 1,
            (Color){(unsigned char)(15+t*25), (unsigned char)(5+t*10), (unsigned char)(35+t*45), 255});
    }
    float offset = fmodf(time * 30.0f, 80.0f);
    for (float d = -GetScreenHeight(); d < GetScreenWidth() + GetScreenHeight(); d += 40.0f) {
        float x1 = d - GetScreenHeight() + offset, y1 = 0.0f;
        float x2 = d + offset, y2 = (float)GetScreenHeight();
        if (x2 >= 0 && x1 <= GetScreenWidth()) DrawLineEx((Vector2){x1,y1}, (Vector2){x2,y2}, 1.0f, Fade(WHITE, 0.04f));
    }
    for (float d = -GetScreenHeight(); d < GetScreenWidth() + GetScreenHeight(); d += 40.0f) {
        float x1 = d + offset, y1 = 0.0f;
        float x2 = d - GetScreenHeight() + offset, y2 = (float)GetScreenHeight();
        if (x2 >= 0 && x1 <= GetScreenWidth()) DrawLineEx((Vector2){x1,y1}, (Vector2){x2,y2}, 1.0f, Fade(WHITE, 0.04f));
    }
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
    float pulse = UIGetPulse();
    UIText(mainTitle, 34, 24, (int)(titleFontSize*s), BLACK);
    Color tc = {(unsigned char)(220+pulse*35), (unsigned char)(40+pulse*30), (unsigned char)(40+pulse*20), 255};
    UIText(mainTitle, 30, 20, (int)(titleFontSize*s), tc);
    if (subtitle && subtitleFontSize > 0)
        UIText(subtitle, 30, 20 + (int)(titleFontSize*s) + 8, (int)(subtitleFontSize*s), LIGHTGRAY);
}

void UIDrawFooter(const char *helpText) {
    float s = UIGetScale();
    DrawRectangle(0, GetScreenHeight() - (int)(50*s), GetScreenWidth(), (int)(50*s), Fade(BLACK, 0.85f));
    DrawLine(0, GetScreenHeight() - (int)(50*s), GetScreenWidth(), GetScreenHeight() - (int)(50*s), RED);
    if (helpText)
        UIText(helpText, 30, GetScreenHeight() - (int)(32*s), (int)(13*s), LIGHTGRAY);
}

void UIDrawOptionList(UIOption *options, int count, int selectedIndex, Rectangle area) {
    float s = UIGetScale();
    float pulse = UIGetPulse();
    float time = (float)GetTime();
    UIPanel panel = { area, Fade(BLACK, 0.60f), RED, 1.0f };
    UIDrawPanel(panel);
    int startY = area.y + (int)(30*s);
    int spacing = (int)(55*s);
    for (int i = 0; i < count; i++) {
        int optY = startY + i * spacing;
        if (i == selectedIndex) {
            DrawRectangle(area.x + 10, optY - 5, area.width - 20, (int)(40*s), Fade(RED, 0.25f + pulse*0.15f));
            DrawRectangleLines(area.x + 10, optY - 5, area.width - 20, (int)(40*s), RED);
            int arrowOff = (int)(sinf(time * 6.0f) * 3.0f);
            UIText(">>", area.x + 20 + arrowOff, optY, (int)(28*s), GOLD);
        }
        Color tc = (i == selectedIndex) ? RAYWHITE : LIGHTGRAY;
        UIText(options[i].label, area.x + (int)(60*s), optY, (int)(24*s), tc);
        if (options[i].description)
            UIText(options[i].description, area.x + (int)(60*s), optY + (int)(22*s), (int)(11*s), Fade(GRAY, 0.7f));
    }
}
