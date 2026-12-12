/* Hito 4: silueta del ghost con alpha por proximidad (ver ghost_fx.h).
 * El playback de la traza sigue siendo de track.c (territorio BRAVO);
 * este modulo solo sabe DIBUJAR la silueta correcta y calibrar el alpha. */
#include "ghost_fx.h"
#include "rlgl.h"
#include <math.h>
#include <stddef.h>

static const ModelSlot *s_slot = NULL;
static Color s_color = { 120, 200, 255, 255 };
static Vector3 s_player = { 0.0f, 0.0f, 0.0f };

void GhostFxSetSlot(const ModelSlot *s) { s_slot = s; }
void GhostFxSetPlayer(Vector3 playerPos) { s_player = playerPos; }
void GhostFxSetColor(Color c) { s_color = c; }

float GhostFxAlpha(float dist)
{
    float k = (dist - GHOST_FX_NEAR) / (GHOST_FX_FAR - GHOST_FX_NEAR);
    if (k < 0.0f) k = 0.0f;
    if (k > 1.0f) k = 1.0f;
    return GHOST_FX_MAX * k;
}

void GhostFxDraw(Vector3 pos, float yaw)
{
    float dx = pos.x - s_player.x;
    float dz = pos.z - s_player.z;
    float dist = sqrtf(dx * dx + dz * dz);
    float af = GhostFxAlpha(dist);
    if (af < 0.5f) return;
    unsigned char a = (unsigned char)(af + 0.5f);
    Color tint = { s_color.r, s_color.g, s_color.b, a };
    rlPushMatrix();
    rlTranslatef(pos.x, pos.y, pos.z);
    rlRotatef(yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
    if (s_slot != NULL && s_slot->loaded) {
        rlScalef(s_slot->scale, s_slot->scale, s_slot->scale);
        Vector3 off = { s_slot->ox, s_slot->oy, s_slot->oz };
        ModelDrawBody(s_slot, off, tint);
        ModelDrawWheels((ModelSlot *)s_slot, off, 0.0f, 0.0f, 0.0f, 0.0f);
    } else {
        Color glass = { 200, 240, 255, (unsigned char)(a * 3 / 4) };
        DrawCube((Vector3){ 0.0f, 0.40f, 0.0f }, 1.76f, 0.48f, 4.10f, tint);
        DrawCube((Vector3){ 0.0f, 0.90f, -0.20f }, 1.52f, 0.42f, 1.80f, glass);
    }
    rlPopMatrix();
}
