#ifndef JAPON_DEBUG_H
#define JAPON_DEBUG_H

#include "raylib.h"

void    JaponDebugMinimapDraw(Vector3 player);
/* Rect en pantalla del minimapa rotativo (para marcadores externos). */
Rectangle JaponDebugMinimapRect(void);
/* C8: tamano del minimapa rotativo en px (120-420, default 220).
 * GANCHO ALFA: selector de tamano en opciones. */
void    JaponDebugMinimapSetSize(float px);
void    JaponDebugBugMark(Vector3 player);
void    JaponDebugBugDump(void);
void    JaponDebugUnload(void);

#endif
