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

/* Escalado a cualquier resolucion (U13): factor global s = min(w/960,h/540)
   acotado a [0.55, 2.0]; UIHudS() lo aplica y UIS() es la escala manual. */
float UIHudS(void);
/* Posicion anclada: ax/ay en [0,1] dentro de la pantalla (0.5,0.5 = centro);
   dx/dy son offsets en pixeles de la resolucion base 960x540. */
void UIAnchor(float ax, float ay, float dx, float dy, int *outX, int *outY);

void UIDrawBackground(void);
void UIDrawOptionsBackground(void);
void UIDrawMenuBackground(void);
void UIDrawGarageBackground(void);
void UIDrawPanel(UIPanel panel);
void UIDrawTitle(const char *mainTitle, const char *subtitle, int titleFontSize, int subtitleFontSize);
void UIDrawFooter(const char *helpText);
void UIDrawOptionList(UIOption *options, int count, int selectedIndex, Rectangle area);

#endif
