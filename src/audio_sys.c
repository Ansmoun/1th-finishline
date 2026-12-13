#include "audio_sys.h"
#include "raylib.h"
#include "rlgl.h"
#include "car.h"
#include "model.h"
#include "track.h"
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
static float s_lpGravel = 0.0f;

static float s_busMaster = 1.0f;
static float s_busEngine = 1.0f;
static float s_busSfx = 1.0f;
static float s_volEngine = 0.0f;
static float s_volSkid = 0.0f;
static float s_volRumble = 0.0f;
static float s_volWhoosh = 0.0f;

/* A5: one-shots de UI por el bus sfx. */
static AudioStream s_ui;
static short *s_bufUi = NULL;
static int s_uiKind = 0;      /* 0 = silencio, 1..6 = one-shot activo */
static int s_uiPos = 0;       /* muestra dentro del one-shot */
static float s_uiAmp = 1.0f;  /* amplitud del one-shot (choque escala por fuerza) */

/* A2: deteccion de cambio de marcha para el blip. */
static int s_lastGear = 0;

/* Duelo: motor del rival (tono por velocidad, volumen por distancia). */
static Vector3 s_rivalPos = { 0.0f, 0.0f, 0.0f };
static float   s_rivalSpeed = 0.0f;
static bool    s_rivalNear = false;
static float   s_rivalPhase = 0.0f;
static float   s_rivalVol = 0.0f;

/* A4: ambiente por region (grillos en el touge, viento en montana). */
static AudioStream s_amb;
static short *s_bufAmb = NULL;
static float s_ambCricket = 0.0f;
static float s_ambWind = 0.0f;
static float s_ambPhase = 0.0f;
static float s_ambLp1 = 0.0f, s_ambLp2 = 0.0f;
static float s_lpCrash = 0.0f;
static bool s_ambWasJapon = false;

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

/* Orden 2026-12-13 (punto 4): motor por RPM/carga/superficie. La carga
 * (acelerador o G longitudinal sostenida) enriquece los armonicos y el
 * rugido; en freno motor el volumen cae y hay irregularidad de
 * combustion (sputter). Ambos se suavizan con el mismo k del bus. */
static float s_engineLoad = 0.0f;
static bool  s_engineBrake = false;

static void FillEngine(float rpm, float vol)
{
    AudioSysTestEngine(rpm, vol, s_engineLoad, s_engineBrake,
                       s_bufEngine, BUF_FRAMES);
}

static void FillNoise(float skid, float rumble, float whoosh)
{
    AudioSysTestNoise(skid, rumble, whoosh, s_bufNoise, BUF_FRAMES);
    if (s_rivalVol > 0.003f) {
        float twopi = 6.2831853f;
        for (int i = 0; i < BUF_FRAMES; i++) {
            float n = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
            float f0 = (38.0f + 2.1f * s_rivalSpeed) / (float)SR;
            s_rivalPhase += f0;
            if (s_rivalPhase >= 1.0f) s_rivalPhase -= 1.0f;
            float p = s_rivalPhase * twopi;
            float rv = (0.55f * sinf(p) + 0.25f * sinf(2.0f * p + 0.7f)
                     + 0.12f * n) * s_rivalVol;
            float s = (float)s_bufNoise[i] / 32000.0f + rv;
            s = tanhf(s);
            s_bufNoise[i] = (short)(s * 32000.0f);
        }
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
    int ch = (int)s_waveFile.channels;
    /* De-click de la costura del loop (A3): fundir las ultimas ~128 muestras
       hacia el valor de la primera garantiza continuidad final->inicio para
       cualquier contenido (medido en los 5 wavs: seam 2760 -> 0). */
    int K = frames > 1024 ? 128 : frames / 8;
    if (K > 0) {
        short *d = (short *)s_waveFile.data;
        for (int i = 0; i < K; i++) {
            float w = (float)(i + 1) / (float)K;
            w = w * w * (3.0f - 2.0f * w);
            for (int c = 0; c < ch; c++) {
                float a = (float)d[(frames - K + i) * ch + c];
                float first = (float)d[c];
                d[(frames - K + i) * ch + c] =
                    (short)(a * (1.0f - w) + first * w);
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
    if (pitch > WAV_MAX_PITCH)
        pitch = WAV_MAX_PITCH + (pitch - WAV_MAX_PITCH) * 0.25f;
    if (pitch < WAV_MIN_PITCH)
        pitch = WAV_MIN_PITCH - (WAV_MIN_PITCH - pitch) * 0.25f;
    float inc = pitch;
    int frames = s_wavFrames;
    float v = vol * 0.9f;
    for (int i = 0; i < BUF_FRAMES; i++) {
        s_wavPos += inc;
        while (s_wavPos >= (float)frames) s_wavPos -= (float)frames;
        int idxF = (int)s_wavPos;
        if (idxF >= frames - 1) idxF = frames - 1;
        float frac = s_wavPos - (float)idxF;
        int nxtF = idxF + 1;
        if (nxtF >= frames) nxtF = idxF;
        for (int c = 0; c < s_wavCh; c++) {
            float a = (float)s_wavData[idxF * s_wavCh + c];
            float b = (float)s_wavData[nxtF * s_wavCh + c];
            s_bufEngine[i * s_wavCh + c] = (short)((a + (b - a) * frac) * v);
        }
        if (s_wavCh == 1) s_bufEngine[i * 2 + 1] = s_bufEngine[i * 2];
    }
}

/* A1(d): UI con samples reales de OpenGameArt (Kenney Interface Sounds,
   CC0, assets/audio/sfx/ui/). Si un sample falta, ese sonido cae al
   sintetizador procedural de FillUi (kind 1..4). kind 5+ (crash, jingle)
   sigue sintetizado siempre. */
#define UI_SFX_KIND_MAX 4
static Sound s_uiSfx[UI_SFX_KIND_MAX + 1];
static bool s_uiSfxOk[UI_SFX_KIND_MAX + 1] = { false };

static void AudioSysUiSfxLoad(void)
{
    static const char *kFiles[UI_SFX_KIND_MAX + 1] = {
        NULL,
        "assets/audio/sfx/ui/ui_nav.ogg",
        "assets/audio/sfx/ui/ui_confirm.ogg",
        "assets/audio/sfx/ui/ui_back.ogg",
        "assets/audio/sfx/ui/ui_cash.ogg",
    };
    for (int k = 1; k <= UI_SFX_KIND_MAX; k++) {
        if (!FileExists(kFiles[k])) continue;
        s_uiSfx[k] = LoadSound(kFiles[k]);
        if (s_uiSfx[k].frameCount > 0) {
            SetSoundVolume(s_uiSfx[k], 0.55f);
            s_uiSfxOk[k] = true;
        }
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
    s_ui = LoadAudioStream(SR, 16, 1);
    s_amb = LoadAudioStream(SR, 16, 1);
    if (s_engine.buffer == NULL || s_noise.buffer == NULL
        || s_ui.buffer == NULL || s_amb.buffer == NULL) {
        TRACELOG(LOG_WARNING, "AUDIO: no se pudieron crear los streams");
        return false;
    }
    s_bufEngine = (short *)MemAlloc(sizeof(short) * BUF_FRAMES * 2);
    s_bufNoise = (short *)MemAlloc(sizeof(short) * BUF_FRAMES);
    s_bufUi = (short *)MemAlloc(sizeof(short) * BUF_FRAMES);
    s_bufAmb = (short *)MemAlloc(sizeof(short) * BUF_FRAMES);
    SetAudioStreamVolume(s_engine, 1.0f);
    SetAudioStreamVolume(s_noise, 0.75f);
    SetAudioStreamVolume(s_ui, 0.6f);
    SetAudioStreamVolume(s_amb, 0.5f);
    PlayAudioStream(s_engine);
    PlayAudioStream(s_noise);
    PlayAudioStream(s_ui);
    PlayAudioStream(s_amb);
    AudioSysUiSfxLoad();
    s_ready = true;
    TRACELOG(LOG_INFO, "AUDIO: motor, ruido, UI y ambiente procedurales activos (%d Hz)", SR);
    return true;
}

/* A5: sintetizador de one-shots de UI. Duraciones cortas, envolvente
   exponencial para evitar clicks. */
static float UiSample(int kind, int pos)
{
    float t = (float)pos / (float)SR;
    float dur = 0.0f, f0 = 0.0f, f1 = 0.0f;
    switch (kind) {
    case 1: dur = 0.055f; f0 = f1 = 660.0f; break;              /* navegar */
    case 2: dur = 0.14f;  f0 = 880.0f; f1 = 1320.0f; break;     /* confirmar */
    case 3: dur = 0.10f;  f0 = 660.0f; f1 = 440.0f; break;      /* atras */
    case 4: {                                                    /* cobrar */
        static const float coin[3] = { 1200.0f, 1600.0f, 2400.0f };
        int seg = (int)(t / 0.07f);
        if (seg > 2) return 0.0f;
        float lt = t - seg * 0.07f;
        float env = expf(-lt * 26.0f);
        return sinf(6.2831853f * coin[seg] * t) * env * 0.8f;
    }
    case 5: {                                                    /* choque (A2) */
        if (t >= 0.40f) return 0.0f;
        float n = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
        s_lpCrash += 0.10f * (n - s_lpCrash);
        float thump = sinf(6.2831853f * (70.0f + 40.0f * t) * t)
                    * expf(-t * 18.0f);
        return tanhf(s_lpCrash * 4.0f * expf(-t * 11.0f) + thump * 0.9f) * 0.95f;
    }
    case 6: {                                                    /* cambio de marcha (A2) */
        if (t >= 0.06f) return 0.0f;
        float env = expf(-t * 70.0f);
        return (sinf(6.2831853f * 1800.0f * t) * 0.5f + 0.5f) * env * 0.5f;
    }
    case 7: {                                                    /* jingle de resultados (A1/A5) */
        static const float nota[3] = { 523.25f, 659.25f, 783.99f };
        int seg = (int)(t / 0.16f);
        if (seg > 3) return 0.0f;
        float lt = t - seg * 0.16f;
        if (seg < 3) {
            float env = expf(-lt * 16.0f);
            return sinf(6.2831853f * nota[seg] * t) * env * 0.55f;
        }
        float vib = 1.0f + 0.006f * sinf(6.2831853f * 6.0f * lt);
        float envF = expf(-lt * 3.5f);
        return sinf(6.2831853f * nota[2] * vib * t) * envF * 0.5f;
    }
    default: return 0.0f;
    }
    if (t >= dur) return 0.0f;
    float env = expf(-t * (kind == 1 ? 60.0f : 30.0f));
    float f = f0 + (f1 - f0) * (t / dur);
    return sinf(6.2831853f * f * t) * env * 0.75f;
}

static void FillUi(void)
{
    for (int i = 0; i < BUF_FRAMES; i++) {
        float s = 0.0f;
        if (s_uiKind > 0) {
            s = UiSample(s_uiKind, s_uiPos);
            s_uiPos++;
            if (s == 0.0f) s_uiKind = 0;
        }
        s_bufUi[i] = (short)(s * s_uiAmp * s_busSfx * 32000.0f);
    }
}

/* A4: grillos (chirps AM a ~4.3 kHz) + viento (ruido low-pass con LFO). */
static void FillAmb(void)
{
    for (int i = 0; i < BUF_FRAMES; i++) {
        s_ambPhase += 1.0f / (float)SR;
        float tt = s_ambPhase;
        float s = 0.0f;
        if (s_ambCricket > 0.001f) {
            float ciclo = fmodf(tt, 0.65f);
            float chirp = 0.0f;
            for (int p = 0; p < 3; p++) {
                float pt = ciclo - (float)p * 0.055f;
                if (pt >= 0.0f && pt < 0.032f)
                    chirp = sinf(6.2831853f * 4300.0f * pt)
                          * expf(-pt * 90.0f);
            }
            s += chirp * 0.5f * s_ambCricket;
        }
        if (s_ambWind > 0.001f) {
            float n = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
            s_ambLp1 += 0.02f * (n - s_ambLp1);
            s_ambLp2 += 0.05f * (s_ambLp1 - s_ambLp2);
            float lfo = 0.65f + 0.35f * sinf(6.2831853f * 0.13f * tt);
            s += s_ambLp2 * 2.6f * lfo * s_ambWind;
        }
        s = tanhf(s);
        s_bufAmb[i] = (short)(s * s_busSfx * 32000.0f);
    }
}

void AudioSysUpdate(const Car *car, int curSlot, float dt)
{
    if (!s_ready) return;
    if (curSlot != s_wantSlot) {
        s_wantSlot = curSlot;
        EngineWavLoad(curSlot);
    }
    if (car != NULL && car->gear != s_lastGear) {
        s_lastGear = car->gear;
        s_uiKind = 6;
        s_uiPos = 0;
        s_uiAmp = 0.7f;
    }
    float k = 1.0f - expf(-9.0f * dt);
    float tEngine = 0.0f, tSkid = 0.0f, tRumble = 0.0f, tWhoosh = 0.0f;
    float rpm = 900.0f;
    float tLoad = 0.0f;
    bool  tBrake = false;
    if (car != NULL) {
        rpm = RpmEstimate(car);
        float speed = car->absVel;
        tEngine = 0.24f + 0.34f * Clamp01(car->throttleInput) + 0.07f * Clamp01(speed / 50.0f);
        /* carga: acelerador, o G longitudinal sostenida (remolque en
           subida) enriquecen el timbre aunque el gas sea parcial */
        tLoad = Clamp01(car->throttleInput);
        float loadG = Clamp01(car->accelLocal.y / 5.0f);
        if (loadG > tLoad) tLoad = loadG;
        /* freno motor: sin gas y con marcha, el motor frena al coche */
        if (car->throttleInput < 0.05f && speed > 5.0f) {
            tBrake = true;
            tEngine *= 0.75f;
        }
        if (car->nitroActive) {
            tEngine += 0.08f;
            tWhoosh = Clamp01(speed / 20.0f) * 0.45f;
        }
        if (car->drifting) tSkid = Clamp01(fabsf(car->t_slipDeg) / 26.0f) * 0.36f;
        else if (car->ebrakeInput > 0.5f && speed > 3.0f) tSkid = 0.12f;
        if (car->offroad && speed > 4.0f) tRumble = Clamp01(speed / 35.0f) * 0.42f;
    }
    {
        float tRival = 0.0f;
        if (car != NULL && s_rivalNear) {
            float dx = s_rivalPos.x - car->position.x;
            float dz = s_rivalPos.z - car->position.z;
            float d = sqrtf(dx * dx + dz * dz);
            tRival = 0.34f / (1.0f + d / 14.0f);
        }
        s_rivalVol += (tRival - s_rivalVol) * k;
    }
    s_volEngine += (tEngine - s_volEngine) * k;
    s_volSkid += (tSkid - s_volSkid) * k;
    s_volRumble += (tRumble - s_volRumble) * k;
    s_volWhoosh += (tWhoosh - s_volWhoosh) * k;
    s_engineLoad += (tLoad - s_engineLoad) * k;
    s_engineBrake = tBrake;
    float ve = s_volEngine * s_busEngine;
    float vs = s_volSkid * s_busSfx;
    float vr = s_volRumble * s_busSfx;
    float vw = s_volWhoosh * s_busSfx;

    if (s_wavData != NULL) {
        if (IsAudioStreamProcessed(s_wav)) {
            /* el WAV del coche sigue el mismo veredicto de carga: mas
               volumen con carga, mas sordo en freno motor */
            float veWav = ve * (0.92f + 0.12f * s_engineLoad)
                        * (s_engineBrake ? 0.80f : 1.0f);
            FillEngineWav(rpm, veWav);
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

    /* A4: ambiente solo en carrera, segun region (Japon = touge rural). */
    {
        float tCricket = 0.0f, tWind = 0.0f;
        if (car != NULL) {
            bool japon = TrackIsJaponTrack();
            if (japon != s_ambWasJapon) {
                s_ambWasJapon = japon;
                s_ambCricket = s_ambWind = 0.0f;
            }
            if (japon) {
                tCricket = 0.85f;
                tWind = 0.18f;
            } else {
                tCricket = 0.30f;
                tWind = 0.42f;
            }
        }
        s_ambCricket += (tCricket - s_ambCricket) * k;
        s_ambWind += (tWind - s_ambWind) * k;
        if (IsAudioStreamProcessed(s_amb)) {
            FillAmb();
            UpdateAudioStream(s_amb, s_bufAmb, BUF_FRAMES);
        }
    }
    if (IsAudioStreamProcessed(s_ui)) {
        FillUi();
        UpdateAudioStream(s_ui, s_bufUi, BUF_FRAMES);
    }
}

void AudioSysUi(int kind)
{
    if (!s_ready) return;
    if (kind >= 1 && kind <= UI_SFX_KIND_MAX && s_uiSfxOk[kind]) {
        SetSoundVolume(s_uiSfx[kind], 0.55f * s_busSfx);
        PlaySound(s_uiSfx[kind]);
        return;
    }
    s_uiKind = kind;
    s_uiPos = 0;
    s_uiAmp = 1.0f;
}

/* A2: golpe contra muro/obstaculo, fuerza 0..1 (escala volumen y agudeza). */
/* Duelo: alimenta el motor del rival (posicion en mundo y velocidad m/s). */
void AudioSysSetRival(const Vector3 *rivalPos, float speed, bool active)
{
    if (rivalPos != NULL) s_rivalPos = *rivalPos;
    s_rivalSpeed = speed;
    s_rivalNear = active;
}

void AudioSysCrash(float strength)
{
    if (!s_ready) return;
    if (strength < 0.0f) strength = 0.0f;
    if (strength > 1.0f) strength = 1.0f;
    s_uiKind = 5;
    s_uiPos = 0;
    s_uiAmp = 0.4f + 0.6f * strength;
}

/* Jingle corto al aparecer el panel de resultados (vuelta o sprint). */
void AudioSysResultsJingle(void)
{
    if (!s_ready) return;
    s_uiKind = 7;
    s_uiPos = 0;
    s_uiAmp = 1.0f;
}

void AudioSysUiNavigate(void) { AudioSysUi(1); }
void AudioSysUiConfirm(void)  { AudioSysUi(2); }
void AudioSysUiBack(void)     { AudioSysUi(3); }
void AudioSysUiCash(void)     { AudioSysUi(4); }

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
    StopAudioStream(s_ui);
    StopAudioStream(s_amb);
    UnloadAudioStream(s_engine);
    UnloadAudioStream(s_noise);
    UnloadAudioStream(s_ui);
    UnloadAudioStream(s_amb);
    if (s_bufEngine) MemFree(s_bufEngine);
    if (s_bufNoise) MemFree(s_bufNoise);
    if (s_bufUi) MemFree(s_bufUi);
    if (s_bufAmb) MemFree(s_bufAmb);
    for (int k = 1; k <= UI_SFX_KIND_MAX; k++) {
        if (s_uiSfxOk[k]) UnloadSound(s_uiSfx[k]);
        s_uiSfxOk[k] = false;
    }
    s_bufEngine = NULL;
    s_bufNoise = NULL;
    s_bufUi = NULL;
    s_bufAmb = NULL;
    s_ready = false;
    CloseAudioDevice();
}

/* Ganchos de test (audio_sys.h): sintetizadores puros sin dispositivo. */
void AudioSysTestEngine(float rpm, float vol, float load, bool engBrake,
                        short *dst, int frames)
{
    if (dst == NULL || frames <= 0) return;
    float f0 = rpm * 2.0f / 60.0f;
    float inc = f0 / (float)SR;
    float twopi = 6.2831853f;
    float b2 = 0.22f + 0.10f * load;
    float b3 = 0.12f + 0.08f * load;
    float b4 = 0.07f + 0.06f * load;
    float bn = 0.05f + 0.10f * load;
    for (int i = 0; i < frames; i++) {
        s_phase += inc;
        if (s_phase >= 1.0f) s_phase -= 1.0f;
        float p = s_phase * twopi;
        float n = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
        float s = 0.50f * sinf(p)
                + b2 * sinf(2.0f * p + 0.6f)
                + b3 * sinf(3.0f * p + 1.8f)
                + b4 * sinf(4.0f * p + 2.6f)
                + bn * n;
        if (engBrake) {
            float sput = sinf(s_phase * twopi * 4.0f) * n;
            s *= 0.65f * (1.0f + 0.30f * sput);
        }
        s *= vol;
        s = tanhf(s);
        dst[i] = (short)(s * 32000.0f);
    }
}

void AudioSysTestNoise(float skid, float rumble, float whoosh,
                       short *dst, int frames)
{
    if (dst == NULL || frames <= 0) return;
    for (int i = 0; i < frames; i++) {
        float n = ((float)rand() / (float)RAND_MAX) * 2.0f - 1.0f;
        s_lpSkid += 0.18f * (n - s_lpSkid);
        s_lpRumble += 0.06f * (n - s_lpRumble);
        s_lpWhoosh += 0.75f * (n - s_lpWhoosh);
        s_lpGravel += 0.30f * (n - s_lpGravel);
        float whooshBand = (n - s_lpWhoosh) * 0.5f;
        float gravelBand = (n - s_lpGravel);
        float s = s_lpSkid * 0.7f * skid + s_lpRumble * 1.4f * rumble
                + gravelBand * 0.8f * rumble
                + whooshBand * 0.5f * whoosh;
        s = tanhf(s);
        dst[i] = (short)(s * 32000.0f);
    }
}
