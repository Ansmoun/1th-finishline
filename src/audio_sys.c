#include "audio_sys.h"
#include "raylib.h"
#include "rlgl.h"
#include "car.h"
#include <math.h>
#include <stdlib.h>

#define SR 44100
#define BUF_FRAMES 4410

static const float kGearMax[5] = { 11.0f, 20.0f, 30.0f, 41.0f, 56.0f };

static AudioStream s_engine;
static AudioStream s_noise;
static bool s_ready = false;

static float s_phase = 0.0f;
static float s_lpSkid = 0.0f;
static float s_lpWhoosh = 0.0f;
static float s_lpRumble = 0.0f;

static float s_volEngine = 0.0f;
static float s_volSkid = 0.0f;
static float s_volRumble = 0.0f;
static float s_volWhoosh = 0.0f;

static float Clamp01(float v)
{
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

static float RpmEstimate(const Car *car)
{
    float rpm = 900.0f;
    if (car->t_vF < -0.1f) {
        rpm = 900.0f + 6600.0f * (fabsf(car->t_vF) / 12.0f);
    } else if (fabsf(car->t_vF) >= 0.1f) {
        int gear = 0;
        while (gear < 4 && car->t_vF > kGearMax[gear]) gear++;
        float lo = (gear == 0) ? 0.0f : kGearMax[gear - 1];
        float span = kGearMax[gear] - lo;
        rpm = 900.0f + 6600.0f * ((car->t_vF - lo) / span);
    }
    if (rpm > 7500.0f) rpm = 7500.0f;
    if (rpm < 900.0f) rpm = 900.0f;
    return rpm;
}

static short *s_bufEngine = NULL;
static short *s_bufNoise = NULL;

static void FillEngine(float rpm, float vol)
{
    float f0 = rpm * 2.0f / 60.0f;
    float inc = f0 / (float)SR;
    float twopi = 6.2831853f;
    for (int i = 0; i < BUF_FRAMES; i++) {
        s_phase += inc;
        if (s_phase >= 1.0f) s_phase -= 1.0f;
        float p = s_phase * twopi;
        float n = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
        float s = 0.50f * sinf(p)
                + 0.22f * sinf(2.0f * p + 0.6f)
                + 0.12f * sinf(3.0f * p + 1.8f)
                + 0.07f * sinf(4.0f * p + 2.6f)
                + 0.05f * n;
        s *= vol;
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        s_bufEngine[i] = (short)(s * 32000.0f);
    }
}

static void FillNoise(float skid, float rumble, float whoosh)
{
    for (int i = 0; i < BUF_FRAMES; i++) {
        float n = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
        s_lpSkid += 0.35f * (n - s_lpSkid);
        s_lpRumble += 0.06f * (n - s_lpRumble);
        s_lpWhoosh += 0.75f * (n - s_lpWhoosh);
        float whooshBand = (n - s_lpWhoosh) * 0.5f;
        float s = s_lpSkid * 2.2f * skid + s_lpRumble * 3.0f * rumble + whooshBand * 1.4f * whoosh;
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        s_bufNoise[i] = (short)(s * 32000.0f);
    }
}

bool AudioSysInit(void)
{
    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        TRACELOG(LOG_WARNING, "AUDIO: dispositivo no disponible (juego sin sonido)");
        return false;
    }
    SetAudioStreamBufferSizeDefault(BUF_FRAMES);
    s_engine = LoadAudioStream(SR, 16, 1);
    s_noise = LoadAudioStream(SR, 16, 1);
    if (s_engine.buffer == NULL || s_noise.buffer == NULL) {
        TRACELOG(LOG_WARNING, "AUDIO: no se pudieron crear los streams");
        return false;
    }
    s_bufEngine = (short *)MemAlloc(sizeof(short) * BUF_FRAMES);
    s_bufNoise = (short *)MemAlloc(sizeof(short) * BUF_FRAMES);
    SetAudioStreamVolume(s_engine, 1.0f);
    SetAudioStreamVolume(s_noise, 0.9f);
    PlayAudioStream(s_engine);
    PlayAudioStream(s_noise);
    s_ready = true;
    TRACELOG(LOG_INFO, "AUDIO: motor y ruido procedurales activos (%d Hz)", SR);
    return true;
}

void AudioSysUpdate(const Car *car, float dt)
{
    if (!s_ready) return;
    float k = 1.0f - expf(-9.0f * dt);
    float tEngine = 0.0f, tSkid = 0.0f, tRumble = 0.0f, tWhoosh = 0.0f;
    float rpm = 900.0f;
    if (car != NULL) {
        rpm = RpmEstimate(car);
        float speed = car->absVel;
        tEngine = 0.16f + 0.42f * Clamp01(car->throttleInput) + 0.10f * Clamp01(speed / 50.0f);
        if (car->nitroActive) {
            tEngine += 0.08f;
            tWhoosh = Clamp01(speed / 20.0f) * 0.8f;
        }
        if (car->drifting) tSkid = Clamp01(fabsf(car->t_slipDeg) / 22.0f) * 0.75f;
        else if (car->ebrakeInput > 0.5f && speed > 3.0f) tSkid = 0.25f;
        if (car->offroad && speed > 4.0f) tRumble = Clamp01(speed / 35.0f) * 0.8f;
    }
    s_volEngine += (tEngine - s_volEngine) * k;
    s_volSkid += (tSkid - s_volSkid) * k;
    s_volRumble += (tRumble - s_volRumble) * k;
    s_volWhoosh += (tWhoosh - s_volWhoosh) * k;

    if (IsAudioStreamProcessed(s_engine)) {
        FillEngine(rpm, s_volEngine);
        UpdateAudioStream(s_engine, s_bufEngine, sizeof(short) * BUF_FRAMES);
    }
    if (IsAudioStreamProcessed(s_noise)) {
        FillNoise(s_volSkid, s_volRumble, s_volWhoosh);
        UpdateAudioStream(s_noise, s_bufNoise, sizeof(short) * BUF_FRAMES);
    }
}

void AudioSysShutdown(void)
{
    if (!s_ready) {
        if (IsAudioDeviceReady()) CloseAudioDevice();
        return;
    }
    StopAudioStream(s_engine);
    StopAudioStream(s_noise);
    UnloadAudioStream(s_engine);
    UnloadAudioStream(s_noise);
    if (s_bufEngine) MemFree(s_bufEngine);
    if (s_bufNoise) MemFree(s_bufNoise);
    s_bufEngine = NULL;
    s_bufNoise = NULL;
    s_ready = false;
    CloseAudioDevice();
}
