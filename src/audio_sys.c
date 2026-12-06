#include "audio_sys.h"
#include "raylib.h"
#include "rlgl.h"
#include "car.h"
#include "model.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 44100
#define BUF_FRAMES 4096

static const float kGearMax[5] = { 11.0f, 20.0f, 30.0f, 41.0f, 56.0f };

static AudioStream s_engine;
static AudioStream s_noise;
static bool s_ready = false;

static int s_wantSlot = -1;
static AudioStream s_wav;
static const short *s_wavData = NULL;
static int s_wavFrames = 0;
static int s_wavCh = 1;
static Wave s_waveFile;
static float s_wavPos = 0.0f;

#define WAV_BASE_RPM 2600.0f
#define WAV_MAX_PITCH 2.2f
#define WAV_MIN_PITCH 0.45f

static float s_phase = 0.0f;
static float s_lpSkid = 0.0f;
static float s_lpWhoosh = 0.0f;
static float s_lpRumble = 0.0f;

static float s_busMaster = 1.0f;
static float s_busEngine = 1.0f;
static float s_busSfx = 1.0f;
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
        s = tanhf(s);
        s_bufEngine[i] = (short)(s * 32000.0f);
    }
}

static void FillNoise(float skid, float rumble, float whoosh)
{
    for (int i = 0; i < BUF_FRAMES; i++) {
        float n = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
        s_lpSkid += 0.18f * (n - s_lpSkid);
        s_lpRumble += 0.06f * (n - s_lpRumble);
        s_lpWhoosh += 0.75f * (n - s_lpWhoosh);
        float whooshBand = (n - s_lpWhoosh) * 0.5f;
        float s = s_lpSkid * 0.7f * skid + s_lpRumble * 1.4f * rumble + whooshBand * 0.5f * whoosh;
        s = tanhf(s);
        s_bufNoise[i] = (short)(s * 32000.0f);
    }
}

static void EngineWavUnload(void)
{
    if (s_wavData != NULL) {
        StopAudioStream(s_wav);
        UnloadAudioStream(s_wav);
        UnloadWave(s_waveFile);
        s_wavData = NULL;
        s_wavFrames = 0;
        s_wavPos = 0.0f;
    }
}

static void EngineWavLoad(int slot)
{
    EngineWavUnload();
    if (!s_ready || slot < 0) return;
    const char *model = ModelPathOf(slot);
    if (model == NULL) return;
    const char *slash = strrchr(model, '/');
    const char *base = slash ? slash + 1 : model;
    char path[512];
    snprintf(path, sizeof(path), "assets/cars/audio/%.*s_engine.wav",
             (int)strcspn(base, "."), base);
    if (!FileExists(path)) return;
    s_waveFile = LoadWave(path);
    if (s_waveFile.data == NULL || s_waveFile.frameCount == 0) return;
    if (s_waveFile.channels < 1 || s_waveFile.channels > 2) {
        TRACELOG(LOG_WARNING, "AUDIO: engine.wav con %d canales, solo mono/estereo: %s",
                 s_waveFile.channels, path);
        UnloadWave(s_waveFile);
        return;
    }
    int frames = (int)s_waveFile.frameCount;
    int xf = frames / 8;
    if (xf > 512) xf = 512;
    int ch = (int)s_waveFile.channels;
    if (frames > 2 * xf) {
        short *d = (short *)s_waveFile.data;
        for (int i = 0; i < xf; i++) {
            float t = (float)i / (float)xf;
            for (int c = 0; c < ch; c++) {
                int a = d[i * ch + c];
                int b = d[(frames - xf + i) * ch + c];
                d[i * ch + c] =
                    (short)((float)a * t + (float)b * (1.0f - t));
            }
        }
    }
    s_wavData = (const short *)s_waveFile.data;
    s_wavFrames = (int)s_waveFile.frameCount;
    s_wavCh = s_waveFile.channels;
    s_wav = LoadAudioStream(s_waveFile.sampleRate, 16, s_wavCh);
    if (s_wav.buffer == NULL) {
        UnloadWave(s_waveFile);
        s_wavData = NULL;
        s_wavFrames = 0;
        return;
    }
    SetAudioStreamVolume(s_wav, 1.0f);
    PlayAudioStream(s_wav);
    s_wavPos = 0.0f;
    TRACELOG(LOG_INFO, "AUDIO: engine.wav del coche %d cargado (%s, %d frames)",
             slot, path, s_wavFrames);
}

static void FillEngineWav(float rpm, float vol)
{
    float pitch = rpm / WAV_BASE_RPM;
    if (pitch < WAV_MIN_PITCH) pitch = WAV_MIN_PITCH;
    if (pitch > WAV_MAX_PITCH) pitch = WAV_MAX_PITCH;
    float inc = pitch * (float)s_wavCh;
    int total = s_wavFrames * s_wavCh;
    float v = vol * 0.9f;
    for (int i = 0; i < BUF_FRAMES; i++) {
        s_wavPos += inc;
        while (s_wavPos >= (float)total) s_wavPos -= (float)total;
        int idx = (int)s_wavPos;
        if (idx >= total - s_wavCh) idx = total - s_wavCh;
        float frac = s_wavPos - (float)idx;
        int nxt = idx + s_wavCh;
        if (nxt >= total) nxt = idx;
        for (int c = 0; c < s_wavCh; c++) {
            float a = (float)s_wavData[idx + c];
            float b = (float)s_wavData[nxt + c];
            s_bufEngine[i * s_wavCh + c] = (short)((a + (b - a) * frac) * v);
        }
        if (s_wavCh == 1) s_bufEngine[i * 2 + 1] = s_bufEngine[i * 2];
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
    s_bufEngine = (short *)MemAlloc(sizeof(short) * BUF_FRAMES * 2);
    s_bufNoise = (short *)MemAlloc(sizeof(short) * BUF_FRAMES);
    SetAudioStreamVolume(s_engine, 1.0f);
    SetAudioStreamVolume(s_noise, 0.75f);
    PlayAudioStream(s_engine);
    PlayAudioStream(s_noise);
    s_ready = true;
    TRACELOG(LOG_INFO, "AUDIO: motor y ruido procedurales activos (%d Hz)", SR);
    return true;
}

void AudioSysUpdate(const Car *car, int curSlot, float dt)
{
    if (!s_ready) return;
    if (curSlot != s_wantSlot) {
        s_wantSlot = curSlot;
        EngineWavLoad(curSlot);
    }
    float k = 1.0f - expf(-9.0f * dt);
    float tEngine = 0.0f, tSkid = 0.0f, tRumble = 0.0f, tWhoosh = 0.0f;
    float rpm = 900.0f;
    if (car != NULL) {
        rpm = RpmEstimate(car);
        float speed = car->absVel;
        tEngine = 0.24f + 0.34f * Clamp01(car->throttleInput) + 0.07f * Clamp01(speed / 50.0f);
        if (car->nitroActive) {
            tEngine += 0.08f;
            tWhoosh = Clamp01(speed / 20.0f) * 0.45f;
        }
        if (car->drifting) tSkid = Clamp01(fabsf(car->t_slipDeg) / 26.0f) * 0.36f;
        else if (car->ebrakeInput > 0.5f && speed > 3.0f) tSkid = 0.12f;
        if (car->offroad && speed > 4.0f) tRumble = Clamp01(speed / 35.0f) * 0.42f;
    }
    s_volEngine += (tEngine - s_volEngine) * k;
    s_volSkid += (tSkid - s_volSkid) * k;
    s_volRumble += (tRumble - s_volRumble) * k;
    s_volWhoosh += (tWhoosh - s_volWhoosh) * k;
    float ve = s_volEngine * s_busEngine;
    float vs = s_volSkid * s_busSfx;
    float vr = s_volRumble * s_busSfx;
    float vw = s_volWhoosh * s_busSfx;

    if (s_wavData != NULL) {
        if (IsAudioStreamProcessed(s_wav)) {
            FillEngineWav(rpm, ve);
            UpdateAudioStream(s_wav, s_bufEngine, BUF_FRAMES);
        }
    } else if (IsAudioStreamProcessed(s_engine)) {
        FillEngine(rpm, ve);
        UpdateAudioStream(s_engine, s_bufEngine, BUF_FRAMES);
    }
    if (IsAudioStreamProcessed(s_noise)) {
        FillNoise(vs, vr, vw);
        UpdateAudioStream(s_noise, s_bufNoise, BUF_FRAMES);
    }
}

void AudioSysSetVolumes(float master, float engine, float sfx)
{
    if (master < 0.0f) master = 0.0f;
    if (master > 1.0f) master = 1.0f;
    if (engine < 0.0f) engine = 0.0f;
    if (engine > 1.0f) engine = 1.0f;
    if (sfx < 0.0f) sfx = 0.0f;
    if (sfx > 1.0f) sfx = 1.0f;
    s_busMaster = master;
    s_busEngine = engine;
    s_busSfx = sfx;
    if (IsAudioDeviceReady()) SetMasterVolume(master);
}

void AudioSysShutdown(void)
{
    if (!s_ready) {
        if (IsAudioDeviceReady()) CloseAudioDevice();
        return;
    }
    EngineWavUnload();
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
