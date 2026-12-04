#ifndef UI_CORE_H
#define UI_CORE_H

#include "raylib.h"

typedef struct {
    const char *label;
    const char *description;
    bool isSelected;
} UIOption;

typedef struct {
    Rectangle bounds;
    Color fillColor;
    Color borderColor;
    float borderThickness;
} UIPanel;

float UIGetPulse(void);
float UIGetScale(void);
void UI_SetScale(float scale);
void UIText(const char *text, int x, int y, int fontSize, Color color);
int UIMeasureText(const char *text, int fontSize);

void UIDrawBackground(void);
void UIDrawOptionsBackground(void);
void UIDrawMenuBackground(void);
void UIDrawGarageBackground(void);
void UIDrawPanel(UIPanel panel);
void UIDrawTitle(const char *mainTitle, const char *subtitle, int titleFontSize, int subtitleFontSize);
void UIDrawFooter(const char *helpText);
void UIDrawOptionList(UIOption *options, int count, int selectedIndex, Rectangle area);

#endif
