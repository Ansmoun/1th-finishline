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

/* UI arcade 2000s (docs/PROPUESTA-UI-ARCADE2000.md): paleta base oscura +
   2 acentos. Ambar dorado = acento primario (marcas, seleccion, logo);
   ROJO solo peligro/urgencia/salir (CONTRATO-UI §6). */
#define UI_ACCENT      ((Color){255, 179, 0, 255})
#define UI_ACCENT_HI   ((Color){255, 214, 92, 255})
#define UI_ACCENT_DIM  ((Color){122, 85, 0, 255})
/* Texto secundario: pasa 4.5:1 sobre panel/mundo (medido 5.8:1);
   ACCENT_DIM (2.7:1) queda reservado a bordes/lineas, no texto. */
#define UI_ACCENT_SOFT ((Color){180, 130, 30, 255})
#define UI_DANGER      ((Color){225, 6, 0, 255})
#define UI_BG_PANEL    ((Color){10, 10, 14, 205})

/* Fuente DISPLAY (Chakra Petch Bold Italic, OFL): titulos, logo,
   encabezados de seccion. CONTRATO-UI §1.5: jerarquia de 4 niveles. */
void UITextDisplay(const char *text, int x, int y, int fontSize, Color color);
int UIMeasureDisplay(const char *text, int fontSize);
/* Fuente TECH (Orbitron ExtraBold, OFL): titulos de pantalla y cifras
   protagonistas (racing-tech, U1 opcion A). Fallback: display/Rajdhani. */
void UITextTech(const char *text, int x, int y, int fontSize, Color color);
int UIMeasureTech(const char *text, int fontSize);
/* Fuente MENU (Teko SemiBold, OFL): items de menu y listas largas
   (condensada alta, economica en filas). Fallback: Rajdhani. */
void UITextMenu(const char *text, int x, int y, int fontSize, Color color);
int UIMeasureMenu(const char *text, int fontSize);
/* Logo arcade: display italica con sombra dura, banda de acento con muesca
   y subtitulo con tracking. Centrado horizontal en cx. */
void UIDrawLogo(const char *mainTitle, const char *subtitle, int cx, int y,
                float titleSize, float subtitleSize);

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

/* U6: iconografia geometrica (sin assets) para menus. */
typedef enum {
    UI_ICON_FLAG = 0,
    UI_ICON_WRENCH,
    UI_ICON_CHART,
    UI_ICON_GEAR,
    UI_ICON_EXIT,
    UI_ICON_CAR,
    UI_ICON_PAINT,
    UI_ICON_TIMER,
    UI_ICON_GATE,
    UI_ICON_DRIFT,
    UI_ICON_COUNT
} UIIcon;
void UIDrawIcon(UIIcon kind, int x, int y, int size, Color c);

/* U6: transicion de fundido al cambiar de estado. UITransitionReset()
   arranca un fundido desde negro; UITransitionDraw() lo pinta y lo
   avanza. No-op si no hay transicion activa. */
void UITransitionReset(void);
void UITransitionDraw(void);
void UIDrawPanel(UIPanel panel);
void UIDrawTitle(const char *mainTitle, const char *subtitle, int titleFontSize, int subtitleFontSize);
void UIDrawFooter(const char *helpText);
void UIDrawOptionList(UIOption *options, int count, int selectedIndex, Rectangle area);

#endif
