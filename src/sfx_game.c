#include "sfx_game.h"
#include "car.h"
#include "japon.h"
#include "track.h"
#include "raylib.h"
#include <math.h>
#include <stddef.h>

/* A5: reproductor propio de la capa ambiente. Los loops se relanzan al
   terminar (raylib Sound no repite en loop nativo) y el gain se fija cada
   frame por estado del coche y la region. El volumen de OPCIONES escala
   todo el sistema; el bus de audio_sys queda intacto. */

typedef enum {
    SFX_SKID = 0,
    SFX_WIND,
    SFX_RAIN,
    SFX_CRASH_COUNT,
} SfxIdx;

static const char *kSfxFiles[] = {
    "assets/audio/sfx/skid_loop.wav",
    "assets/audio/sfx/wind_loop.wav",
    "assets/audio/sfx/rain_loop.wav",
};
static const char *kCrashFiles[] = {
    "assets/audio/sfx/crash_1.wav",
    "assets/audio/sfx/crash_2.wav",
    "assets/audio/sfx/crash_3.wav",
};

static Sound s_loop[3];
static Sound s_crash[3];
static bool s_loaded[3];
static bool s_crashLoaded[3];
static bool s_ready = false;
static float s_vol = 0.75f;

bool SfxGameInit(void)
{
    if (s_ready) return true;
    if (!IsAudioDeviceReady()) return false;
    for (int i = 0; i < 3; i++) {
        if (FileExists(kSfxFiles[i])) {
            s_loop[i] = LoadSound(kSfxFiles[i]);
            s_loaded[i] = s_loop[i].frameCount > 0;
        }
        if (FileExists(kCrashFiles[i])) {
            s_crash[i] = LoadSound(kCrashFiles[i]);
            s_crashLoaded[i] = s_crash[i].frameCount > 0;
        }
    }
    s_ready = true;
    return true;
}

void SfxGameShutdown(void)
{
    for (int i = 0; i < 3; i++) {
        if (s_loaded[i]) {
            StopSound(s_loop[i]);
            UnloadSound(s_loop[i]);
            s_loaded[i] = false;
        }
        if (s_crashLoaded[i]) {
            UnloadSound(s_crash[i]);
            s_crashLoaded[i] = false;
        }
    }
    s_ready = false;
}

void SfxGameSetVolume(float v)
{
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    s_vol = v;
}

static void LoopKeepAlive(SfxIdx idx, float gain)
{
    if (!s_loaded[idx]) return;
    if (gain <= 0.001f) {
        if (IsSoundPlaying(s_loop[idx])) StopSound(s_loop[idx]);
        return;
    }
    if (!IsSoundPlaying(s_loop[idx])) PlaySound(s_loop[idx]);
    SetSoundVolume(s_loop[idx], gain * s_vol);
}

void SfxGameUpdate(const Car *car, float dt)
{
    (void)dt;
    if (!s_ready || car == NULL) return;

    float speed = sqrtf(car->velocity.x * car->velocity.x
                        + car->velocity.z * car->velocity.z);

    /* derrape: audible con el derrape activo, escala con el deslizamiento */
    float skid = 0.0f;
    if (car->drifting) {
        skid = 0.35f + 0.45f * car->driftAmount;
        float slip = fabsf(car->t_slipDeg) / 45.0f;
        if (slip > 1.0f) slip = 1.0f;
        skid *= 0.45f + 0.55f * slip;
    }

    /* viento: crece con la velocidad (aprecible por encima de ~60 km/h) */
    float wind = (speed - 17.0f) / 45.0f;
    if (wind < 0.0f) wind = 0.0f;
    if (wind > 1.0f) wind = 1.0f;
    wind *= 0.38f;

    /* lluvia: nivel del hook de BRAVO, solo en el mundo japon con lluvia */
    float rain = 0.0f;
    if (TrackIsJaponTrack()) rain = JaponRainLevel() * 0.5f;

    LoopKeepAlive(SFX_SKID, skid);
    LoopKeepAlive(SFX_WIND, wind);
    LoopKeepAlive(SFX_RAIN, rain);
}

void SfxGameCrash(float strength)
{
    SfxGameCrashPan(strength, 0.0f);
}

/* Hito 7b (pulido): choque con paneo estereo: pan -1 (izquierda) .. +1
   (derecha) segun el lado del impacto respecto al coche. */
void SfxGameCrashPan(float strength, float pan)
{
    if (!s_ready || (!s_crashLoaded[0] && !s_crashLoaded[1] && !s_crashLoaded[2]))
        return;
    if (strength < 0.0f) strength = 0.0f;
    if (strength > 1.0f) strength = 1.0f;
    int n = 0;
    for (int i = 0; i < 3; i++)
        if (s_crashLoaded[i]) n++;
    if (n <= 0) return;
    int pick = GetRandomValue(0, n - 1);
    Sound *s = NULL;
    for (int i = 0; i < 3; i++) {
        if (s_crashLoaded[i]) {
            if (pick == 0) { s = &s_crash[i]; break; }
            pick--;
        }
    }
    if (s == NULL) return;
    float vol = (0.35f + 0.65f * strength) * s_vol;
    if (vol > 1.0f) vol = 1.0f;
    if (pan < -1.0f) pan = -1.0f;
    if (pan > 1.0f) pan = 1.0f;
    SetSoundVolume(*s, vol);
    SetSoundPan(*s, pan);
    PlaySound(*s);
}
