#include "camera.h"
#include "save.h"
#include "input.h"
#include <math.h>
#include <stdio.h>

#define CAM_VEL_MIN      3.0f
#define CAM_NOSE_BIAS    0.25f
#define CAM_HEADING_K    5.0f
#define CAM_ZOOM_VEL     0.010f
#define CAM_ZOOM_MAX     0.5f

/* pulido de game-feel (BRAVO) */
#define CAM_FOV_BASE     60.0f
#define CAM_FOV_VEL      0.16f     /* deg por m/s */
#define CAM_FOV_MAX      14.0f     /* tope de apertura por velocidad */
#define CAM_FOV_NITRO    6.0f      /* extra con nitro activo */
#define CAM_FOV_K        4.0f      /* suavizado del FOV */
#define CAM_ROLL_G       0.035f    /* rad por g lateral */
#define CAM_ROLL_MAX     0.06f     /* ~3.4 deg, sutil */
#define CAM_ROLL_K       3.5f
#define CAM_SHAKE_DECAY  6.0f

/* G-D (game-feel): FOV punch al aterrizar. Transicion aire->contacto con
 * impacto vertical (|heaveV|) suficiente: abre el FOV un golpe breve que
 * decae exp; sutil (max +0.14 deg), nunca molesto. */
#define CAM_LAND_MIN_HEAVE 1.0f   /* m/s de heave para considerar impacto */
#define CAM_LAND_PUNCH_MIN 0.04f  /* deg con impacto justo al umbral */
#define CAM_LAND_PUNCH_MAX 0.14f  /* deg con impacto fuerte (acotado) */
#define CAM_LAND_DECAY     6.0f
/* estado del punch (uno por proceso: solo hay una ChaseCam activa) */
static bool  s_landPrevAir = false;
static float s_landFovPunch = 0.0f;
static void LandFovPunchReset(void)
{
    s_landPrevAir = false;
    s_landFovPunch = 0.0f;
}
#define CAM_VIB_OFFROAD  0.014f    /* vibracion fuera de pista a v fundo */

/* Hito 2: presets. Cada preset fija base de dist/altura/lookAhead/FOV y
 * rigidez del heading (el capo y el parachoques van RIGIDOS al coche:
 * en los clasicos la vista de capo no "nada" detras del morro). */
typedef struct {
    float dist, height, lookAhead, fovBase, headingK;
} CamPresetDef;
static const CamPresetDef kPresets[CAM_PRESET_N] = {
    /* CHASE  */ { 4.1f, 2.05f, 1.2f, CAM_FOV_BASE, 5.0f },
    /* HOOD   */ { 0.0f, 0.0f, 0.0f, 68.0f, 0.0f },
    /* BUMPER */ { 0.0f, 0.0f, 0.0f, 74.0f, 0.0f },
    /* FAR    */ { 8.0f, 3.40f, 1.6f, 52.0f, 3.5f },
    /* CINEMA */ { 6.5f, 1.00f, 5.0f, 42.0f, 2.5f },
};

/* limites del editor de la perseguida */
#define CAM_EDIT_D_MAX  4.5f    /* +/- distancia (m) */
#define CAM_EDIT_H_MAX  2.5f    /* +/- altura (m) */
#define CAM_EDIT_PITCH  0.45f   /* picada maxima (~26 deg) */
#define CAM_EDIT_LAT    2.5f    /* lateral maximo (m) */
#define CAM_EDIT_RATE   1.6f    /* m o rad por segundo manteniendo tecla */

/* persistencia (save [options], enteros): cam_preset y los deltas x1000 */
static void CamPersist(const ChaseCam *cc)
{
    SaveSetOptionInt("cam_preset", cc->preset);
    if (cc->preset == CAM_PRESET_CHASE) {
        SaveSetOptionInt("cam_dist", (int)(cc->editDist * 1000.0f));
        SaveSetOptionInt("cam_height", (int)(cc->editHeight * 1000.0f));
        SaveSetOptionInt("cam_pitch", (int)(cc->pitch * 1000.0f));
        SaveSetOptionInt("cam_lat", (int)(cc->lat * 1000.0f));
    }
}

static float WrapAngle(float a) {
    while (a >  PI) a -= 2.0f * PI;
    while (a < -PI) a += 2.0f * PI;
    return a;
}

static float MixAngle(float a, float b, float t) {
    return a + WrapAngle(b - a) * t;
}

const char *ChaseCamPresetName(int preset)
{
    static const char *kNames[CAM_PRESET_N] = {
        "PERSEGUIDA", "CAPO", "PARACHOQUES", "LEJANA", "CINEMATICA",
    };
    if (preset < 0 || preset >= CAM_PRESET_N) return "";
    return kNames[preset];
}

static float clampf2(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

void ChaseCamInit(ChaseCam *cc) {
    cc->dist = 4.1f;
    cc->height = 2.05f;
    cc->lookAhead = 1.2f;
    cc->smoothK = 8.0f;
    cc->heading = 0.0f;
    cc->fov = CAM_FOV_BASE;
    cc->roll = 0.0f;
    cc->shake = 0.0f;
    cc->preset = CAM_PRESET_CHASE;
    cc->pitch = 0.0f;
    cc->lat = 0.0f;
    cc->editDist = 0.0f;
    cc->editHeight = 0.0f;
    cc->fovUser = CAM_FOV_BASE;
    /* Hito 2: preset y edicion persistidos en save */
    cc->preset = SaveGetOptionInt("cam_preset", CAM_PRESET_CHASE);
    if (cc->preset < 0 || cc->preset >= CAM_PRESET_N)
        cc->preset = CAM_PRESET_CHASE;
    cc->editDist = (float)SaveGetOptionInt("cam_dist", 0) / 1000.0f;
    cc->editHeight = (float)SaveGetOptionInt("cam_height", 0) / 1000.0f;
    cc->pitch = (float)SaveGetOptionInt("cam_pitch", 0) / 1000.0f;
    cc->lat = (float)SaveGetOptionInt("cam_lat", 0) / 1000.0f;
    cc->cam = (Camera3D){
        .position = {0.0f, 2.05f, 4.1f},
        .target = {0.0f, 0.5f, 0.0f},
        .up = {0.0f, 1.0f, 0.0f},
        .fovy = CAM_FOV_BASE,
        .projection = CAMERA_PERSPECTIVE,
    };
}

void ChaseCamSetFovBase(ChaseCam *cc, float fovUser)
{
    if (fovUser >= 30.0f && fovUser <= 120.0f) cc->fovUser = fovUser;
}

void ChaseCamKick(ChaseCam *cc, float mag) {
    if (mag < 0.0f) mag = 0.0f;
    if (mag > 1.2f) mag = 1.2f;
    if (mag > cc->shake) cc->shake = mag;
}

void ChaseCamCycle(ChaseCam *cc)
{
    cc->preset = (cc->preset + 1) % CAM_PRESET_N;
    const CamPresetDef *pd = &kPresets[cc->preset];
    cc->fov = pd->fovBase;
    cc->cam.fovy = pd->fovBase;
    CamPersist(cc);
}

/* Hito 2: editor de la PERSEGUIDA con B mantenido:
 *   PGUP/PGDN picada   HOME/END altura   INS/DEL distancia   M/coma lateral
 * (M pasa cancion: uso COMMA/PERIOD para lateral). Preview en vivo: el
 * update de cada frame usa los valores ya modificados. */
bool ChaseCamEdit(ChaseCam *cc, float dt)
{
    if (cc->preset != CAM_PRESET_CHASE) return false;
    bool dirty = false;
    float d = CAM_EDIT_RATE * dt;
    if (IsKeyDown(KEY_B)) {
        if (IsKeyDown(KEY_PAGE_UP))   { cc->pitch += d; dirty = true; }
        if (IsKeyDown(KEY_PAGE_DOWN)) { cc->pitch -= d; dirty = true; }
        if (IsKeyDown(KEY_HOME))      { cc->editHeight += d; dirty = true; }
        if (IsKeyDown(KEY_END))       { cc->editHeight -= d; dirty = true; }
        if (IsKeyDown(KEY_INSERT))    { cc->editDist -= d; dirty = true; }
        if (IsKeyDown(KEY_DELETE))    { cc->editDist += d; dirty = true; }
        if (IsKeyDown(KEY_COMMA))     { cc->lat -= d; dirty = true; }
        if (IsKeyDown(KEY_PERIOD))    { cc->lat += d; dirty = true; }
        if (dirty) {
            cc->pitch = clampf2(cc->pitch, -CAM_EDIT_PITCH, CAM_EDIT_PITCH);
            cc->editDist = clampf2(cc->editDist, -CAM_EDIT_D_MAX, CAM_EDIT_D_MAX);
            cc->editHeight = clampf2(cc->editHeight, -CAM_EDIT_H_MAX, CAM_EDIT_H_MAX);
            cc->lat = clampf2(cc->lat, -CAM_EDIT_LAT, CAM_EDIT_LAT);
            CamPersist(cc);
        }
    }
    return dirty;
}

static float CarSpeed(const Car *car) {
    return sqrtf(car->velocity.x * car->velocity.x +
                 car->velocity.z * car->velocity.z);
}

static float DesiredHeading(const Car *car) {
    float vAbs = CarSpeed(car);
    if (vAbs < CAM_VEL_MIN) return car->yaw;
    float velAng = atan2f(-car->velocity.x, -car->velocity.z);
    return MixAngle(velAng, car->yaw, CAM_NOSE_BIAS);
}

static void Place(const ChaseCam *cc, const Car *car, Vector3 *pos, Vector3 *tgt) {
    const CamPresetDef *pd = &kPresets[cc->preset];
    Vector3 dir = { -sinf(cc->heading), 0.0f, -cosf(cc->heading) };
    Vector3 rgt = {  cosf(cc->heading), 0.0f, -sinf(cc->heading) };

    if (cc->preset == CAM_PRESET_HOOD || cc->preset == CAM_PRESET_BUMPER) {
        /* rigid mounted: pegadas al morro, sin lag ni zoom */
        float fwd = (cc->preset == CAM_PRESET_HOOD) ? 0.9f : 2.0f;
        float hgt = (cc->preset == CAM_PRESET_HOOD) ? 1.10f : 0.55f;
        *pos = (Vector3){
            car->position.x + dir.x * fwd,
            car->position.y + hgt,
            car->position.z + dir.z * fwd
        };
        *tgt = (Vector3){
            car->position.x + dir.x * 30.0f,
            car->position.y + hgt - 0.6f,
            car->position.z + dir.z * 30.0f
        };
        return;
    }

    float dist = pd->dist + cc->editDist
               + fminf(CarSpeed(car) * CAM_ZOOM_VEL, CAM_ZOOM_MAX);
    if (dist < 1.0f) dist = 1.0f;
    *pos = (Vector3){
        car->position.x - dir.x * dist + rgt.x * cc->lat,
        car->position.y + pd->height + cc->editHeight,
        car->position.z - dir.z * dist + rgt.z * cc->lat
    };
    *tgt = (Vector3){
        car->position.x + dir.x * (pd->lookAhead + cc->lat * 0.5f),
        car->position.y + 0.5f - cc->pitch * dist,
        car->position.z + dir.z * (pd->lookAhead + cc->lat * 0.5f)
    };
}

void ChaseCamUpdate(ChaseCam *cc, const Car *car, float dt) {
    const CamPresetDef *pd = &kPresets[cc->preset];
    if (pd->headingK > 0.0f) {
        float des = DesiredHeading(car);
        float ah = 1.0f - expf(-pd->headingK * dt);
        cc->heading += WrapAngle(des - cc->heading) * ah;
    } else {
        /* capo/parachoques: rumbo RIGIDO al coche */
        cc->heading = car->yaw;
    }

    Vector3 dp, dtgt;
    Place(cc, car, &dp, &dtgt);

    bool rigid = (pd->headingK <= 0.0f);
    float ay = rigid ? 1.0f : (1.0f - expf(-cc->smoothK * dt));
    if (rigid) {
        cc->cam.position = dp;
    } else {
        /* X/Z RIGIDOS: con suavizado exponencial la camara queda v/smoothK
         * metros por detras a velocidad v (a fondo el coche se alejaba de
         * la camara). El giro ya lo amortigua el heading; solo la altura
         * se suaviza (baches). */
        cc->cam.position.x = dp.x;
        cc->cam.position.z = dp.z;
        cc->cam.position.y += (dp.y - cc->cam.position.y) * ay;
    }

    /* sacudida de impacto: decae sola, ruido direccional por seno doble */
    if (cc->shake > 0.0005f) {
        float t = (float)GetTime();
        cc->shake *= expf(-CAM_SHAKE_DECAY * dt);
        cc->cam.position.x += sinf(t * 47.0f) * cc->shake * 0.35f;
        cc->cam.position.y += sinf(t * 61.0f + 1.7f) * cc->shake * 0.30f;
    }
    /* vibracion fuera de pista proporcional a velocidad */
    if (car->offroad) {
        float vAbs = CarSpeed(car);
        float vib = CAM_VIB_OFFROAD * fminf(vAbs / 40.0f, 1.0f);
        float t = (float)GetTime();
        cc->cam.position.y += sinf(t * 83.0f) * vib;
        cc->cam.position.x += sinf(t * 71.0f + 0.9f) * vib * 0.6f;
    }
    cc->cam.target = dtgt;

    /* FOV dinamico: velocidad + nitro, suavizado (los rigid empiezan mas
     * abiertos y ganan el mismo tramo de sensacion de velocidad) */
    float vAbs = CarSpeed(car);
    float fovBase = (cc->preset == CAM_PRESET_CHASE) ? cc->fovUser
                                                     : pd->fovBase;
    float fovDes = fovBase + fminf(vAbs * CAM_FOV_VEL, CAM_FOV_MAX);
    if (car->nitroActive) fovDes += CAM_FOV_NITRO;
    float af = 1.0f - expf(-CAM_FOV_K * dt);
    /* G-D: punch de aterrizaje (aire->contacto con heaveV fuerte) */
    if (s_landPrevAir && !car->sus_airborne) {
        float impact = fabsf(car->sus_heaveV);
        if (impact > CAM_LAND_MIN_HEAVE) {
            float p = CAM_LAND_PUNCH_MIN
                    + (CAM_LAND_PUNCH_MAX - CAM_LAND_PUNCH_MIN)
                    * fminf((impact - CAM_LAND_MIN_HEAVE) / 6.0f, 1.0f);
            if (p > s_landFovPunch) s_landFovPunch = p;
        }
    }
    s_landPrevAir = car->sus_airborne;
    s_landFovPunch *= expf(-CAM_LAND_DECAY * dt);
    if (s_landFovPunch < 0.001f) s_landFovPunch = 0.0f;
    cc->fov += (fovDes - cc->fov) * af;
    cc->cam.fovy = cc->fov + s_landFovPunch;

    /* roll sutil con la G lateral (inclinacion del vector up); en las
     * camaras rigid el roll es el del COCHE (el capo inclina con el) */
    float gLat = car->accelLocal.x;
    float rollDes = rigid ? -car->roll * 0.6f : -gLat * CAM_ROLL_G;
    if (rollDes >  CAM_ROLL_MAX) rollDes =  CAM_ROLL_MAX;
    if (rollDes < -CAM_ROLL_MAX) rollDes = -CAM_ROLL_MAX;
    float ar = 1.0f - expf(-CAM_ROLL_K * dt);
    cc->roll += (rollDes - cc->roll) * ar;
    Vector3 dir = { -sinf(cc->heading), 0.0f, -cosf(cc->heading) };
    float cr = cosf(cc->roll), sr = sinf(cc->roll);
    cc->cam.up = (Vector3){ -dir.z * sr, cr, dir.x * sr };
}

void ChaseCamSnap(ChaseCam *cc, const Car *car) {
    cc->heading = (kPresets[cc->preset].headingK <= 0.0f)
                ? car->yaw : DesiredHeading(car);
    Place(cc, car, &cc->cam.position, &cc->cam.target);
    cc->fov = (cc->preset == CAM_PRESET_CHASE) ? cc->fovUser
                                               : kPresets[cc->preset].fovBase;
    cc->cam.fovy = cc->fov;
    cc->roll = 0.0f;
    cc->shake = 0.0f;
    /* G-D: sin punch heredado tras un snap (reposicion de camara) */
    LandFovPunchReset();
    cc->cam.up = (Vector3){ 0.0f, 1.0f, 0.0f };
}
