/*
 * Fisicas simcade "entre medio": modelo de deslizamiento de un solo
 * regimen. Neumaticos Pacejka (Magic Formula) por eje con pico sensible
 * a la carga, circulo de friccion por eje, transferencia de peso con
 * downforce, tren motriz real (curva de torque, caja automatica, sesgo
 * de traccion driveBias), frenado con reparto predictivo y freno de
 * mano como lockup trasero. Sin modos: el derrape emerge del modelo y
 * se mide para FX. Formulas de la literatura publica (Pacejka, Marco
 * Monster "Car Physics for Games").
 * Convencion local: +x adelante, +y lateral derecha.
 */
#include "car.h"
#include "model.h"
#include "japon.h"
#include "track.h"
#include "input.h"
#include "rlgl.h"
#include <math.h>
#include <stddef.h>

#define CAR_GRAVITY        9.81f
#define CAR_RPM_TO_RADPS   0.10471975f
#define CAR_MIN_VX         0.5f
#define CAR_STOP_SPEED     0.5f
#define CAR_STEER_FLOOR    0.06f
#define CAR_STEER_INPUT_K  2.0f
#define CAR_STEER_ALAT     17.0f
#define CAR_STEER_ASSIST_R 0.13f
#define CAR_STEER_ASSIST_V 2.0f
/* Queja admin 2026-12-11: 0.40 rad dejaba al trasero pasar el pico del
 * neumatico (~0.25 con B=12) sin potencia: frenar+girar caia del pico y
 * espiraba a trompo. Base cerca del pico (estable); con potencia el hold
 * lo sube hasta CAR_DRIFT_SLIP_CAP para el drift progresivo. */
#define CAR_REAR_SLIP_MAX  0.26f
#define CAR_ALIGN_BETA_MIN 0.12f
#define CAR_ALIGN_VX_MIN   4.0f
#define CAR_ALIGN_GAIN     0.8f
#define CAR_HB_YAW_MAX     2.4f
#define CAR_BRAKE_LOWSPEED 3.0f
#define CAR_LOW_VX_BLEED   6.0f
#define CAR_LOW_YAW_BLEED  4.0f
#define CAR_LOW_VX_THRESH  0.6f
#define CAR_HAND_CAP_V     2.0f
#define CAR_HAND_BRAKE_MIX 0.9f
#define CAR_DRIFT_LO_SLIP  0.20f
#define CAR_DRIFT_GAIN     2.5f
#define CAR_DRIFT_THRESH   0.15f
#define CAR_DRIFT_MIN_VX   4.0f
/* Deteccion de derrape por angulo de CUERPO con histeresis (queja admin
 * 2026-12-13: encendia a ~6 deg de cuerpo pesando el slip del neumatico).
 * ON a 12 deg sostenido 0.15 s, OFF a 7 deg sostenido el mismo hold. */
#define CAR_DRIFT_ON_DEG   20.0f
#define CAR_DRIFT_OFF_DEG  12.0f
#define CAR_DRIFT_ON_HOLD   0.20f
/* B7/#29: drift como mecanica */
/* Queja admin 2026-12-12: el drift debe ser un RECURSO (trazada mas rapida
 * en curva cerrada a sobrevelocidad, como ToCA/NFS), no una desventaja.
 * Tres piezas: (1) ZONA DE ANGULO: mientras el drift esta sostenido el
 * eje delantero conserva fuerza a angulos grandes (relief de slip frontal)
 * -> el volante sigue mandando la trayectoria; se desvanece al acercarse
 * al trompo (perdida de control coherente, no un escalon). (2) giro menos
 * exagerado: el trasero suelta menos (HOLD_GRIP 0.27->0.20) y el yawRate
 * en drift lleva techo propio. (3) menos scrub: con el morro agarrado el
 * circulo de friccion delantero no satura, el coche conserva velocidad. */
#define CAR_DRIFT_FRONT_PEAK 0.18f  /* slip del pico del neumatico (rad) */
#define CAR_DRIFT_FRONT_HOLD 0.45f  /* compresion del exceso de slip frontal */
#define CAR_DRIFT_YAW_MAX    2.8f   /* techo de yawRate en drift sostenido */
#define CAR_DRIFT_HOLD_GRIP 0.27f  /* soltura del eje trasero con potencia */
#define CAR_DRIFT_SLIP_CAP  0.55f  /* techo de slip trasero bajo potencia */
#define CAR_DRIFT_TH_KNEE   0.30f  /* gas por debajo = no sostiene nada */
#define CAR_DRIFT_CS_EXT    0.55f  /* banda extra de contra-volante en drift */
#define CAR_DRIFT_ASSIST_W  0.9f   /* escala simetrica de banda en drift */
#define CAR_DRIFT_TH_MIN    0.75f  /* acelerador que sostiene el drift al 100% */
#define CAR_DRIFT_CS_FEED   1.00f  /* contra-volante des-sostiene el drift */
#define CAR_REAR_STABILITY  1.12f  /* margen de estabilidad del eje trasero:
                                    * agarra ~12% mas que el delantero, el
                                    * limite normal es subviraje y el trasero
                                    * SOLO cede en situaciones extremas
                                    * (potencia/freno de mano/handbrake);
                                    * queja admin 2026-12-13: perdia el
                                    * control con demasiada facilidad */
#define CAR_SPIN_BETA       1.05f  /* ~60 deg: umbral de trompo */
#define CAR_SPIN_GAIN       1.1f   /* par de alineacion del salvavidas */
#define CAR_SPIN_YAW_MAX    3.2f   /* techo de yawRate en trompo */
#define CAR_NITRO_MIN_THR  0.1f
#define CAR_NITRO_MIN_VX   1.0f
#define CAR_NITRO_RESERVE  1.0f
#define CAR_BRAKE_REV_VX   0.05f
#define CAR_REV_HOLD_TIME  0.35f
#define CAR_REV_STOP_VX    0.30f
#define CAR_REV_FALL_V     9.0f
#define CAR_OFFROAD_GRIP   0.70f

/* A3: suspension quarter-car por eje (2 DOF por tren: masa suspendida
 * del cuerpo via heave+pitch, masa no suspendida por eje sobre neumatico).
 * Params tipicos de turismo: f_cuerpo ~1.15 Hz, amortiguacion zeta~0.33,
 * rigidez de neumatico 10x la del muelle (modo llanta ~10 Hz). */
#define CAR_SUS_KS      32000.0f   /* muelle por eje (N/m) */
#define CAR_SUS_CS      3000.0f    /* amortiguador por eje (N*s/m) */
#define CAR_SUS_MU      55.0f      /* masa no suspendida por eje (kg) */
#define CAR_SUS_KT      210000.0f  /* rigidez de neumatico (N/m) */
#define CAR_SUS_CT      600.0f     /* amortigacion del neumatico (N*s/m) */
#define CAR_SUS_TRAVEL  0.30f      /* tope de recorrido util (m) */
#define CAR_SUS_RIDE    0.5f       /* altura del CG sobre suelo en reposo */
#define CAR_SUS_TELEPORT 2.5f      /* salto de suelo = respawn: snap */

static const CarSpec kDefaultSpec = {
    .mass = 1350.0f,
    .inertia = 2550.0f,
    .wheelBase = 2.62f,
    .cgFrontRatio = 0.48f,
    .cgHeight = 0.45f,
    .wheelRadius = 0.33f,
    .maxSteer = 0.62f,
    .steerRate = 3.6f,
    .steerSpeedFall = 0.015f,
    .tireB = 12.0f,
    .tireC = 1.25f,
    .tireD = 1.75f,
    .tireE = -0.33f,
    .loadSens = -0.06f,
    .maxTorque = 440.0f,
    .engineBrake = 33.0f,
    .redline = 7200.0f,
    .idle = 900.0f,
    .shiftUp = 0.95f,
    .shiftDown = 0.43f,
    .gearCount = 6,
    .gears = { 3.4f, 2.2f, 1.55f, 1.18f, 0.95f, 0.78f },
    .finalDrive = 3.45f,
    .driveEff = 0.86f,
    .driveBias = 0.0f,
    .brakeForce = 16000.0f,
    .brakeBias = 0.66f,
    .reverseForce = 6000.0f,
    .dragCoef = 0.62f,
    .downforce = 1.2f,
    .rollResist = 0.012f,
    .handbrakeGrip = 0.32f,
    .handbrakeForce = 7000.0f,
    .yawDamping = 260.0f,
    .yawFriction = 0.5f,
    .nitroBoost = 1.5f,
    .nitroDrain = 30.0f,
};

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static float signf(float v) {
    return (v > 0.0f) - (v < 0.0f);
}

static float EngineTorque(const CarSpec *sp, float rpm) {
    float x = clampf(rpm / sp->redline, 0.0f, 1.05f);
    const float peak = 0.72f;
    float t;
    if (x < peak) {
        float u = x / peak;
        t = 0.55f + 0.45f * sinf(u * 1.5707963f);
    } else {
        float u = (x - peak) / (1.05f - peak);
        t = 1.0f - 0.35f * u * u;
    }
    return sp->maxTorque * clampf(t, 0.0f, 1.2f);
}

static float PacejkaLateral(float slip, float peakForce, float B, float C, float E) {
    float Bs = B * slip;
    return -peakForce * sinf(C * atanf(Bs - E * (Bs - atanf(Bs))));
}

void CarApplySpec(Car *c, const CarSpec *sp) {
    c->spec = *sp;
    c->inertia = sp->inertia;
    c->wheelBase = sp->wheelBase;
    c->axleWeightRatioFront = 1.0f - sp->cgFrontRatio;
    c->axleWeightRatioRear = sp->cgFrontRatio;
    if (c->rpm < sp->idle) c->rpm = sp->idle;
    if (c->gear > sp->gearCount) c->gear = 1;
}

static float (*s_terrainFn)(float x, float z) = NULL;

void CarSetTerrainProvider(float (*fn)(float x, float z)) { s_terrainFn = fn; }

/* coloca los estados de suspension en el reposo sobre groundY (init y
 * respawn: sin estados heredados que lancen el coche) */
static void SusSnap(Car *c, float groundY)
{
    const CarSpec *sp = &c->spec;
    float g = CAR_GRAVITY;
    float a = sp->wheelBase * sp->cgFrontRatio;
    float b = sp->wheelBase - a;
    float wF = sp->mass * g * (b / sp->wheelBase);
    float wR = sp->mass * g * (a / sp->wheelBase);
    float ctF = (CAR_SUS_MU * g + wF) / CAR_SUS_KT;
    float ctR = (CAR_SUS_MU * g + wR) / CAR_SUS_KT;
    c->sus_groundY = groundY;
    c->sus_heave = groundY + CAR_SUS_RIDE;
    c->sus_heaveV = 0.0f;
    c->sus_pitchD = 0.0f;
    c->sus_pitchV = 0.0f;
    c->sus_rollD = 0.0f;
    c->sus_rollV = 0.0f;
    c->sus_rollA = 0.0f;
    c->sus_deflF = 0.0f;
    c->sus_deflR = 0.0f;
    c->sus_pitchS = 0.0f;
    c->sus_zwF = groundY + sp->wheelRadius - ctF;
    c->sus_zwR = groundY + sp->wheelRadius - ctR;
    c->sus_vwF = 0.0f;
    c->sus_vwR = 0.0f;
    c->sus_airborne = false;
}

void CarInit(Car *c) {
    float wb = kDefaultSpec.wheelBase;

    *c = (Car){0};
    c->spec = kDefaultSpec;
    c->position = (Vector3){ 0.0f, 0.5f, 0.0f };
    c->inertia = c->spec.inertia;
    c->wheelBase = wb;
    c->axleWeightRatioFront = 1.0f - c->spec.cgFrontRatio;
    c->axleWeightRatioRear = c->spec.cgFrontRatio;
    c->nitro = 100.0f;
    c->gear = 1;
    c->rpm = c->spec.idle;
    SusSnap(c, 0.0f);
}

Vector3 CarForward(const Car *c) { return (Vector3){ -sinf(c->yaw), 0.0f, -cosf(c->yaw) }; }
Vector3 CarRight  (const Car *c) { return (Vector3){  cosf(c->yaw), 0.0f, -sinf(c->yaw) }; }

static void AutoShift(Car *c) {
    const CarSpec *sp = &c->spec;
    float frac = c->rpm / sp->redline;
    if (frac > sp->shiftUp && c->gear < sp->gearCount) {
        c->gear++;
        c->rpm *= 0.72f;
    } else if (frac < sp->shiftDown && c->gear > 1) {
        c->gear--;
        c->rpm *= 1.25f;
    }
}

/* A3: un paso de suspension quarter-car por eje. Cuerpo = heave + pitch
 * (masa plena e inercia de cabeceo), cada eje = masa no suspendida sobre
 * el neumatico (resorte de rigidez KT contra el terreno, se separa en
 * ct<=0 = sin contacto). Integracion semi-implicita (symplectic Euler);
 * a dt=1/120 el modo llanta (w~62 rad/s) queda a omega*dt~0.52 < 2. */
static void SusStep(Car *c, float dt)
{
    const CarSpec *sp = &c->spec;
    float g = CAR_GRAVITY;
    float a = sp->wheelBase * sp->cgFrontRatio;
    float b = sp->wheelBase - a;
    Vector3 fwd = CarForward(c);

    float gF, gR;
    bool haveTerrain = false;
    if (s_terrainFn) {
        gF = s_terrainFn(c->position.x + fwd.x * a, c->position.z + fwd.z * a);
        gR = s_terrainFn(c->position.x - fwd.x * b, c->position.z - fwd.z * b);
        haveTerrain = (gF > -900.0f && gF < 90000.0f &&
                       gR > -900.0f && gR < 90000.0f);
    }
    if (!haveTerrain) {
        gF = c->sus_groundY + c->slopeFwd * a;
        gR = c->sus_groundY - c->slopeFwd * b;
    }
    /* pendiente ESTATICA de la cuerda entre contactos: es el valor al que
     * equilibra sus_pitchD en rampa constante; la composicion del pitch
     * (CarUpdate) la descunta para que la rampa no se cuente dos veces */
    c->sus_pitchS = (gF - gR) / (a + b);

    /* cargas estaticas por eje (morro arriba +): a = CG->delantero */
    float wF = sp->mass * g * (b / sp->wheelBase);
    float wR = sp->mass * g * (a / sp->wheelBase);
    float ct0F = (CAR_SUS_MU * g + wF) / CAR_SUS_KT;
    float ct0R = (CAR_SUS_MU * g + wR) / CAR_SUS_KT;
    float d0F = CAR_SUS_RIDE - sp->wheelRadius + ct0F;
    float d0R = CAR_SUS_RIDE - sp->wheelRadius + ct0R;
    float ip = 0.5f * sp->mass * (a * a + b * b);

    float zBF = c->sus_heave + a * c->sus_pitchD;
    float zBR = c->sus_heave - b * c->sus_pitchD;
    float vBF = c->sus_heaveV + a * c->sus_pitchV;
    float vBR = c->sus_heaveV - b * c->sus_pitchV;

    float dF = clampf(zBF - c->sus_zwF - d0F, -CAR_SUS_TRAVEL, CAR_SUS_TRAVEL);
    float dR = clampf(zBR - c->sus_zwR - d0R, -CAR_SUS_TRAVEL, CAR_SUS_TRAVEL);
    c->sus_deflF = dF;
    c->sus_deflR = dR;
    float FF = wF - CAR_SUS_KS * dF - CAR_SUS_CS * (vBF - c->sus_vwF);
    float FR = wR - CAR_SUS_KS * dR - CAR_SUS_CS * (vBR - c->sus_vwR);

    float ctF = (gF + sp->wheelRadius) - c->sus_zwF;
    float ctR = (gR + sp->wheelRadius) - c->sus_zwR;
    float TF = 0.0f, TR = 0.0f;
    if (ctF > 0.0f) TF = CAR_SUS_KT * fminf(ctF, 0.25f) - CAR_SUS_CT * c->sus_vwF;
    if (ctR > 0.0f) TR = CAR_SUS_KT * fminf(ctR, 0.25f) - CAR_SUS_CT * c->sus_vwR;
    if (TF < 0.0f) TF = 0.0f;
    if (TR < 0.0f) TR = 0.0f;
    c->sus_airborne = (ctF <= 0.0f && ctR <= 0.0f);

    c->sus_heaveV += ((FF + FR) / sp->mass - g) * dt;
    c->sus_pitchV += ((a * FF - b * FR) / ip) * dt;
    c->sus_vwF += ((-FF + TF) / CAR_SUS_MU - g) * dt;
    c->sus_vwR += ((-FR + TR) / CAR_SUS_MU - g) * dt;
    c->sus_heaveV = clampf(c->sus_heaveV, -30.0f, 30.0f);
    c->sus_vwF = clampf(c->sus_vwF, -40.0f, 40.0f);
    c->sus_vwR = clampf(c->sus_vwR, -40.0f, 40.0f);
    c->sus_heave += c->sus_heaveV * dt;
    c->sus_pitchD += c->sus_pitchV * dt;
    c->sus_zwF += c->sus_vwF * dt;
    c->sus_zwR += c->sus_vwR * dt;
    c->sus_pitchD = clampf(c->sus_pitchD, -0.45f, 0.45f);
    c->position.y = c->sus_heave;
    c->sus_groundY = 0.5f * (gF + gR);

    /* A3b: DOF de ROLLO. 1 grado de libertad: el momento de transferencia
     * de carga lateral (m*a_y*h_cg) contra la rigidez de rotation de los
     * 4 muelles (2 por eje a +/-via/2: K = KS*via^2 total) y sus
     * amortiguadores (C = CS*via^2). Inercia de roll ~ caja de la
     * carroceria. La a_y de entrada EXCLUYE la gravedad del peralte
     * (slopeSide en forceY): en un peralte parado el cuerpo ya sigue el
     * terreno via terrainRoll y el DOF solo ve fuerzas de NEUMATICO, si
     * no se sumarian dos veces. Parametros derivados de los del eje: sin
     * constantes magicas nuevas. Turismo a 1 g: ~4.6 deg de balanceo. */
    float track = sp->wheelBase * 0.58f;
    float kRoll = CAR_SUS_KS * track * track;
    float cRoll = CAR_SUS_CS * track * track;
    float iRoll = sp->mass * (track * track
                              + 4.0f * sp->cgHeight * sp->cgHeight) / 12.0f;
    float ayDyn = c->accelLocal.y + g * c->slopeRight;
    float rollMom = sp->mass * ayDyn * sp->cgHeight;
    float rollAcc = (rollMom - kRoll * c->sus_rollD - cRoll * c->sus_rollV)
                    / iRoll;
    c->sus_rollV = clampf(c->sus_rollV + rollAcc * dt, -8.0f, 8.0f);
    c->sus_rollD = clampf(c->sus_rollD + c->sus_rollV * dt, -0.15f, 0.15f);
}

static void CarPhysicsStep(Car *c, float dt) {
    const CarSpec *sp = &c->spec;
    Vector3 fwd = CarForward(c);
    Vector3 rgt = CarRight(c);

    float vx = c->velocity.x * fwd.x + c->velocity.z * fwd.z;
    float vy = c->velocity.x * rgt.x + c->velocity.z * rgt.z;

    float th = clampf(c->throttleInput, 0.0f, 1.0f);
    float br = clampf(c->brakeInput, 0.0f, 1.0f);
    float hb = c->ebrakeInput;

    float g = CAR_GRAVITY;
    float a = sp->wheelBase * sp->cgFrontRatio;
    float b = sp->wheelBase - a;

    float slopeAccel = 0.0f;
    if (fabsf(c->slopeFwd) > 0.0001f &&
        (fabsf(vx) > 0.3f || th > 0.0f || br > 0.0f))
        slopeAccel = -g * c->slopeFwd;

    float wheelOmega = vx / sp->wheelRadius;
    /* Front = -Z: una rotacion +X en raylib mueve la parte alta de la rueda
     * hacia +Z (atras), asi que el giro visual se niega para coincidir con la
     * marcha; en reversa vx<0 invierte el sentido solo. */
    c->wheelSpin -= wheelOmega * dt;
    float ratio = (c->gear >= 1 && c->gear <= sp->gearCount)
                ? sp->gears[c->gear - 1] * sp->finalDrive : sp->finalDrive;
    /* Hito 3: en parrilla (cuenta atras) las rpm siguen al ACELERADOR, no
     * a las ruedas (el coche esta retenido): revving en neutral. */
    if (c->revving) {
        float target = sp->idle
                     + th * (sp->redline - sp->idle) * (0.35f + 0.65f * th);
        float slew = (sp->redline - sp->idle) * 2.2f * dt;
        if (target > c->rpm) c->rpm = fminf(c->rpm + slew, target);
        else c->rpm = fmaxf(c->rpm - slew * 1.4f, target);
    } else {
        c->rpm = clampf(fmaxf(fabsf(wheelOmega) * ratio * 60.0f / 6.2831853f, sp->idle),
                        sp->idle, sp->redline * 1.05f);
    }
    AutoShift(c);
    ratio = (c->gear >= 1 && c->gear <= sp->gearCount)
          ? sp->gears[c->gear - 1] * sp->finalDrive : sp->finalDrive;

    float boost = 1.0f;
    c->nitroActive = false;
    if (c->nitroInput > 0.0f && c->nitro > CAR_NITRO_RESERVE && th > CAR_NITRO_MIN_THR
        && vx > CAR_NITRO_MIN_VX) {
        boost = sp->nitroBoost;
        c->nitro = fmaxf(c->nitro - sp->nitroDrain * dt, 0.0f);
        c->nitroActive = true;
    }

    if (br > 0.5f && fabsf(vx) < CAR_REV_STOP_VX && !c->reversing)
        c->revHoldTime += dt;
    else if (th > 0.0f || fabsf(vx) > CAR_REV_STOP_VX)
        c->revHoldTime = 0.0f;

    float driveForce = 0.0f;
    /* Hito 3: boost de la largada perfecta (2 s de empuje extra) */
    if (c->launchBoostT > 0.0f) {
        c->launchBoostT -= dt;
        boost *= 1.22f;
    }
    if (th > 0.0f) {
        driveForce = EngineTorque(sp, c->rpm) * boost * th * ratio * sp->driveEff
                   / sp->wheelRadius;
        c->reversing = false;
    } else if (br > 0.5f && (c->reversing
             || (vx < CAR_BRAKE_REV_VX && c->revHoldTime > CAR_REV_HOLD_TIME))) {
        c->reversing = true;
        float revScale = clampf(1.0f + fminf(vx, 0.0f) / CAR_REV_FALL_V, 0.0f, 1.0f);
        driveForce = -br * sp->reverseForce * revScale;
    } else {
        c->reversing = false;
    }
    /* Freno motor (queja admin 2026-12-12: sin el, la desaceleracion era
     * lenta y surrealista y no existia buena trazada). Al levantar el pie
     * el motor arrastrado frena con par creciente con RPM, multiplicado
     * por la relacion de marcha REAL: fuerte en marchas cortas, suave en
     * largas; pasa por el reparto de traccion y el circulo de friccion
     * (FWD frena de morro, RWD puede soltar trasero en corte) y desaparece
     * por debajo de ralenti. No actua en reversa ni con gas. */
    if (th <= 0.0f && !c->reversing && c->gear >= 1 && fabsf(vx) > 0.5f
        && c->rpm > sp->idle + 1.0f) {
        float ebT = sp->engineBrake
                  * (0.35f + 0.65f * clampf(c->rpm / sp->redline, 0.0f, 1.0f));
        driveForce += -signf(vx) * ebT * ratio / sp->wheelRadius;
    }
    bool reversing = c->reversing;

    float brakeForce = (br > 0.0f && !reversing) ? br * sp->brakeForce : 0.0f;
    brakeForce *= fminf(1.0f, fabsf(vx) * sp->mass / (fmaxf(brakeForce, 1.0f) * dt));

    float absVx = fmaxf(fabsf(vx), CAR_MIN_VX);
    float dir = signf(vx) != 0.0f ? signf(vx) : 1.0f;
    /* B7/#29: slip trasero se calcula antes del clamp de direccion: no
     * depende de steerEff y alimenta el drift-hold y el salvavidas. */
    float slipRear = atan2f(vy - b * c->yawRate, absVx);
    float betaDrift = atan2f(vy, absVx);
    /* A1: proyeccion de la traccion con el angulo de deriva (el neumatico
     * empuja segun su orientacion real); alimenta tambien la transferencia
     * de carga de este paso. */
    float driveProj = fmaxf(0.0f, cosf(betaDrift))
                    * clampf((CAR_SPIN_BETA - fabsf(betaDrift)) / 0.20f, 0.0f, 1.0f);

    float staticFront = sp->mass * g * (b / sp->wheelBase);
    float staticRear  = sp->mass * g * (a / sp->wheelBase);
    /* A2: transferencia por fuerza longitudinal neta REAL del paso previo
     * (incluye freno, freno de mano y drag; retardo 1 frame = 8 ms). Con
     * el washout de volante eliminado y el soltado por freno parcial, la
     * carga extra del morro si se traduce en rotacion de entrada. */
    float transfer = -sp->mass * c->accelLocal.x * sp->cgHeight / sp->wheelBase;
    float loadFront = staticFront + transfer;
    float loadRear  = staticRear  - transfer;
    float aeroLoad = sp->downforce * vx * fabsf(vx);
    loadFront += aeroLoad * (b / sp->wheelBase);
    loadRear  += aeroLoad * (a / sp->wheelBase);
    loadFront = fmaxf(loadFront, sp->mass * g * 0.05f);
    loadRear  = fmaxf(loadRear,  sp->mass * g * 0.05f);

    /* A2: la ganancia de giro sigue a la carga delantera instantanea, no
     * solo a vx: con el morro cargado (frenada) el eje delantero aguanta
     * mas angulo util. Sin carga extra el factor es 1 (sin cambios). El
     * washout fijo de volante con freno se elimino: era lo que impedía
     * rotar en entrada de curva (trail-braking). */
    float speedFactor = 1.0f / (1.0f + sp->steerSpeedFall * fabsf(vx));
    float inputCap = CAR_STEER_FLOOR
                   + CAR_STEER_INPUT_K * atanf(sp->wheelBase * CAR_STEER_ALAT
                                               / (vx * vx + 1.0f));
    float frontLoadF = clampf(loadFront / staticFront, 0.6f, 1.5f);
    inputCap *= fmaxf(1.0f, 0.85f + 0.15f * frontLoadF);
    float targetSteer = c->steer * fminf(sp->maxSteer * speedFactor, inputCap);
    /* Queja admin 2026-12-12: mas tiempo en el cambio de angulo de las
       ruedas (menos sensibilidad). Escala global sobre el steerRate de la
       pieza de direccion: un solo knob para afinar. */
    float steerSlew = sp->steerRate * 0.8f * fmaxf(0.40f, speedFactor);
    float dSteer = clampf(targetSteer - c->steerRad, -steerSlew * dt, steerSlew * dt);
    c->steerRad += dSteer;
    float steerEff = c->steerRad;
    c->steerCurrent = c->steerRad;
    c->steerAngle = steerEff;

    /* A1: el drift es EQUILIBRIO CONTINUO, no un modo con gate. El
     * soltado del eje trasero es un producto de saturaciones suaves
     * (angulo de deriva, slip del eje, potencia, velocidad): toda
     * transicion es una rampa, nunca un escalon. El acelerador SOSTIENE
     * el angulo asentado (power-over); el freno parcial tambien suelta
     * trasero en entrada de curva (A2: trail-braking, constante propia).
     * El techo anti-donut es la rampa betaOut (llena hasta ~49 deg, cero
     * en ~60 deg donde toma el mando el salvavidas), no un corte.
     * A4: el soltado escala con el reparto de traccion (1-driveBias):
     * RWD suelta entero (power-over), AWD a medias, FWD nada (alli el
     * subviraje de potencia sale del circulo de friccion delantero). */
    /* QUEJA ADMIN 2026-12-10: con th/TH_MIN lineal, un gas parcial de 0.35
       alcanzaba thFactor=0.7 y sostenia derrapes de 67 deg (derrapa por
       todo). Curva con rodilla: bajo CAR_DRIFT_TH_MIN*0.55 no sostiene
       nada; a fondo sigue sosteniendo al 100%. */
    float thFactor   = clampf((th - CAR_DRIFT_TH_KNEE)
                            / (CAR_DRIFT_TH_MIN - CAR_DRIFT_TH_KNEE), 0.0f, 1.0f);
    thFactor *= thFactor;
    float vxFactor   = clampf((fabsf(vx) - CAR_DRIFT_MIN_VX) / 3.0f, 0.0f, 1.0f);
    float betaIn     = clampf((fabsf(betaDrift) - 0.08f) / 0.10f, 0.0f, 1.0f);
    float betaOut    = clampf((CAR_SPIN_BETA - fabsf(betaDrift)) / 0.20f, 0.0f, 1.0f);
    float slipIn     = clampf((fabsf(slipRear) - CAR_DRIFT_LO_SLIP) * CAR_DRIFT_GAIN,
                              0.0f, 1.0f);
    float slipOut    = clampf((CAR_SPIN_BETA * 1.10f - fabsf(slipRear)) / 0.25f,
                              0.0f, 1.0f);
    /* QUEJA ADMIN 2026-12-12: "no puedo frenar". Con trail-braking en el
     * paquete (antes fmaxf(thFactor, trailFactor*0.5)), frenar abria el
     * soltado completo (techo de slip 0.55, -27% FyR) en CUALQUIER
     * traccion en cuanto existia slip inicial, y el drift se iniciaba
     * "de cualquier forma". El derrape ahora es SOLO de acelerador
     * (power-over) o freno de mano: bajo freno driftHold=0, el techo de
     * slip queda en 0.26, el agarre trasero no se reduce y el par de
     * alineacion vuelve completo -> el coche frena en linea y la rotacion
     * de entrada (trail) sale de la transferencia de carga y del circulo
     * de friccion del eje trasero, que son fisica real del modelo, no un
     * paquete extra. */
    float powerIn    = thFactor;
    float driveSide  = 1.0f - sp->driveBias;
    /* Contra-volante activo des-sostiene el derrape: con el volante en el
       sentido del derrape (mismo signo que betaDrift: girar a derecha deja
       beta<0 y el contra-volante es steerEff<0) el power-over se disipa;
       con el volante del lado del giro no afecta (power-over intacto).
       Con puerta por |beta|: en oscilaciones cerca de 0 el signo de beta
       flipea y mataria el power-over de un drift recien asentado. */
    /* Queja admin 2026-12-12: en drift, aunque sea de poco angulo, el
     * coche era incorregible con contra-volante (todo lo contrario a un
     * drift real). Causa: la puerta del contra-volante no abria hasta
     * ~9 deg de deriva (csGate 0.15/0.10) y con 3.0 de escala nunca
     * llegaba a 1.0 dentro del inputCap de alta velocidad -> el power-over
     * seguia sosteniendo el eje trasero con el volante dado la vuelta.
     * Ahora la puerta abre desde ~3.5 deg (llena a ~11) y la escala 4.0
     * + CS_FEED 1.0 sueltan el trasero COMPLETO con contra-volante a
     * fondo: el morro tira, el eje vuelve y el drift se corrige como en
     * un coche de verdad (y sostener el volante hacia el lado del giro
     * sigue manteniendo el derrape). */
    float csGate = clampf((fabsf(betaDrift) - 0.06f) / 0.08f, 0.0f, 1.0f);
    float csFeedback = clampf(steerEff * copysignf(1.0f, betaDrift) * 4.0f,
                              0.0f, 1.0f) * csGate;
    float driftHold  = powerIn * vxFactor * betaIn * betaOut * slipIn * slipOut
                     * driveSide * clampf(1.0f - hb * 4.0f, 0.0f, 1.0f)
                     * (1.0f - CAR_DRIFT_CS_FEED * csFeedback);
    if (vx > CAR_STEER_ASSIST_V) {
        float velAligned = atan2f(vy + a * c->yawRate, absVx);
        /* Banda escalada con v: el slip que exige el agarre maximo cae con
         * v^2 (atan(L*g*D/v^2)); a alta velocidad converge en ASSIST_R y a
         * baja/media deja usar la agilidad real. Antes era un tope fijo de
         * +-0.13 rad a toda velocidad: estrangulaba a baja y tras un choque
         * (vx<2) el coche giraba "de repente" mejor. */
        float assistR = fmaxf(CAR_STEER_ASSIST_R,
                              atanf(sp->wheelBase * CAR_GRAVITY * sp->tireD
                                    / (vx * vx)));
        /* B7/#29: en drift el conductor necesita CONTRA-VOLANTE (girar
         * hacia fuera de la deriva) para modular el angulo: la banda se
         * extiende en esa direccion en vez de escalar simetricamente.
         * La banda vive con el DERRAPE establecido (csGate), no con el
         * hold: el contra-volante reduce el hold y se estrangularia a si
         * mismo si la banda dependiera de el. */
        float slideAmt = fmaxf(driftHold, csGate);
        float band = assistR * (1.0f + CAR_DRIFT_ASSIST_W * slideAmt);
        float csLo = velAligned - band;
        float csHi = velAligned + band;
        if (slideAmt > 0.0f) {
            float ext = CAR_DRIFT_CS_EXT * slideAmt;
            if (betaDrift > 0.0f) csLo -= ext;
            else csHi += ext;
        }
        /* Solo se LIMITA el exceso de volante (csHi); la abrazadera baja
         * forzaba la rueda a perseguir la direccion del movimiento en
         * cuanto el coche deslizaba (traza 2026-12-11: slipR -> -1.4 rad,
         * grip 1.00 constante): mantenian el morro a maximo slip y
         * completaban el trompo. Sin ella, el slip delantero crece con
         * beta, el neumatico pasa su pico y el morro deja de tirar:
         * el trompo se auto-limita. El contra-volante queda libre. */
        if (steerEff > csHi) steerEff = csHi;
        c->steerAngle = steerEff;
    }
    /* ZONA DE ANGULO (queja admin 2026-12-12): con drift sostenido el
     * neumatico delantero conserva fuerza a angulos grandes: el volante
     * sigue mandando la trayectoria en vez de lavarse. SOLO comprime el
     * exceso de slip sobre el pico del neumatico (el slip moderado que
     * sostiene el power-over no se toca). El relief se desvanece entre 34
     * y 53 deg de deriva: pasado ese punto el morro pierde fuerza de
     * forma progresiva y coherente (salvavidas de trompo en ~60 deg). */
    float frontFade = 1.0f - clampf((fabsf(betaDrift) - 0.60f) / 0.25f, 0.0f, 1.0f);
    float sfRaw = atan2f(vy + a * c->yawRate, absVx) - dir * steerEff;
    float sfAbs = fabsf(sfRaw);
    float sfExcess = fmaxf(sfAbs - CAR_DRIFT_FRONT_PEAK, 0.0f);
    sfExcess *= 1.0f - CAR_DRIFT_FRONT_HOLD * driftHold * frontFade;
    float slipFront = copysignf(fminf(sfAbs, CAR_DRIFT_FRONT_PEAK) + sfExcess, sfRaw);
    c->slipRear = slipRear;

    float surface = c->offroad ? CAR_OFFROAD_GRIP : 1.0f;
    float halfWeight = sp->mass * g * 0.5f;
    float Df = sp->tireD * surface * powf(loadFront / halfWeight, sp->loadSens);
    /* El margen trasero es de COAST/freno (el caso 'girar y desacelerar');
     * a plena potencia se anula para que el power-over siga soltando el
     * eje trasero como siempre. */
    float rearMargin = 1.0f + (CAR_REAR_STABILITY - 1.0f) * (1.0f - th);
    float Dr = sp->tireD * surface * rearMargin
             * powf(loadRear / halfWeight, sp->loadSens);
    float maxFF = Df * loadFront;
    float maxFR = Dr * loadRear;
    /* Techo alto (solo estabilidad numerica): el neumatico ya puede pasar
     * su pico y caer del otro lado, que es lo que sostiene un drift
     * progresivo. Antes 0.15 lo impedia y el drift solo vivia con freno
     * de mano. */
    float slipRearRaw = slipRear;
    /* B7/#29: bajo potencia el techo de slip trasero se relaja: el angulo
     * puede pasar el pico del neumatico y asentarse (drift progresivo). */
    /* A1: techo de slip trasero continuo con el soltado (antes: escalon
     * binario driftHold>0.4). */
    float rearSlipCap = CAR_REAR_SLIP_MAX
                      + (CAR_DRIFT_SLIP_CAP - CAR_REAR_SLIP_MAX) * driftHold;
    if (hb <= 0.0f && fabsf(slipRear) > rearSlipCap && fabsf(vx) > CAR_STEER_ASSIST_V)
        slipRear = copysignf(rearSlipCap, slipRear);
    float FyF = PacejkaLateral(slipFront, Df * loadFront, sp->tireB, sp->tireC, sp->tireE);
    float FyR = PacejkaLateral(slipRear,  Dr * loadRear,  sp->tireB, sp->tireC, sp->tireE);
    if (driftHold > 0.0f) FyR *= 1.0f - CAR_DRIFT_HOLD_GRIP * driftHold;
    /* Hito 3: largada QUEMADA — 1.5 s de rueda trasera patinando: el eje
     * trasero pierde agarre y parte del empuje (ni burnout infinito ni
     * castigo artificial: es fisica del neumatico sobrepasado). */
    if (c->wheelspinT > 0.0f) {
        c->wheelspinT -= dt;
        FyR *= 0.55f;
        driveForce *= 0.65f;
    }
    if (hb > 0.0f) {
        FyR = -signf(slipRearRaw) * sp->handbrakeGrip * loadRear;
        c->yawRate = clampf(c->yawRate, -CAR_HB_YAW_MAX, CAR_HB_YAW_MAX);
    }

    float Fx_driveF = driveForce * sp->driveBias * driveProj;
    float Fx_driveR = driveForce * (1.0f - sp->driveBias) * driveProj;

    float tfPredict = brakeForce * sp->cgHeight / sp->wheelBase;
    float predFront = fmaxf(staticFront + tfPredict, sp->mass * g * 0.05f);
    float predRear  = fmaxf(staticRear  - tfPredict, sp->mass * g * 0.05f);
    float predRatio = predFront / (predFront + predRear);
    float brakeSplit = clampf(predRatio, sp->brakeBias - 0.10f, 0.93f);
    float wantF = brakeForce * brakeSplit;
    float wantR = brakeForce * (1.0f - brakeSplit);
    if (hb > 0.0f)
        wantR = fminf(brakeForce * CAR_HAND_BRAKE_MIX + sp->handbrakeForce,
                      fabsf(vx) * sp->mass * CAR_HAND_CAP_V);
    float capF = sqrtf(fmaxf(0.0f, maxFF * maxFF - FyF * FyF));
    float capR = sqrtf(fmaxf(0.0f, maxFR * maxFR - FyR * FyR));
    bool lowSpeed = fabsf(vx) < CAR_BRAKE_LOWSPEED;
    float Fx_brakeF = -signf(vx) * (lowSpeed ? wantF : fminf(wantF, capF));
    float Fx_brakeR = -signf(vx) * (lowSpeed ? wantR : fminf(wantR, capR));

    float Fx_F = Fx_driveF + Fx_brakeF;
    float Fx_R = Fx_driveR + Fx_brakeR;
    float combF = sqrtf(Fx_F * Fx_F + FyF * FyF);
    if (combF > maxFF && combF > 1e-3f) {
        float s = maxFF / combF;
        Fx_F *= s;
        FyF *= s;
    }
    float combR = sqrtf(Fx_R * Fx_R + FyR * FyR);
    if (combR > maxFR && combR > 1e-3f) {
        float s = maxFR / combR;
        Fx_R *= s;
        FyR *= s;
    }
    c->currentGrip = (maxFR > 1.0f) ? clampf(combR / maxFR, 0.0f, 1.0f) : 1.0f;

    float rollRes = -signf(vx) * sp->rollResist * sp->mass * g;
    if (c->offroad && fabsf(vx) > 1.0f)
        rollRes += -signf(vx) * sp->mass * 4.0f;
    float aeroDrag = -sp->dragCoef * vx * fabsf(vx);
    float slopeSide = -g * sp->mass * c->slopeRight;

    float forceX = Fx_F + Fx_R + rollRes + aeroDrag + slopeAccel * sp->mass;
    float forceY = FyF + FyR + slopeSide;

    float yawTorque = a * FyF - b * FyR;
    yawTorque -= sp->yawDamping * (1.0f + 0.8f * br) * c->yawRate;
    float beta = atan2f(vy, absVx);
    /* B7/#29: el torque de alineacion se desvanece con driftHold: con
     * potencia el conductor SOSTIENE el angulo de deriva; al levantar el
     * pie el torque completo vuelve y el coche se alinea solo. */
    if (hb <= 0.0f && fabsf(beta) > CAR_ALIGN_BETA_MIN && fabsf(vx) > CAR_ALIGN_VX_MIN)
        yawTorque += CAR_ALIGN_GAIN * beta * sp->inertia
                     * (1.0f - 0.40f * driftHold);
    /* B7/#29: salvavidas de trompo. Pasado ~60 deg de deriva con velocidad,
     * par de alineacion fuerte + techo de yawRate: el trompo SIEMPRE vuelve
     * controlable sin input perfecto (soltar volante y esperar recupera). */
    if (hb <= 0.0f && fabsf(beta) > CAR_SPIN_BETA && fabsf(vx) > 4.0f) {
        yawTorque += CAR_SPIN_GAIN * beta * sp->inertia;
        c->yawRate = clampf(c->yawRate, -CAR_SPIN_YAW_MAX, CAR_SPIN_YAW_MAX);
    }

    c->accelLocal.x = forceX / sp->mass;
    c->accelLocal.y = forceY / sp->mass;

    if (c->absVel < CAR_STOP_SPEED && th <= 0.0f && br <= 0.0f && hb <= 0.0f
        && fabsf(c->slopeFwd) < 0.02f && fabsf(c->slopeRight) < 0.02f) {
        c->velocity.x = 0.0f;
        c->velocity.z = 0.0f;
        c->velocityLocal.x = 0.0f;
        c->velocityLocal.y = 0.0f;
        c->accelLocal.x = 0.0f;
        c->accelLocal.y = 0.0f;
        c->absVel = 0.0f;
        c->yawRate = 0.0f;
        c->rpm = sp->idle;
    } else {
        c->velocity.x += (c->accelLocal.x * fwd.x + c->accelLocal.y * rgt.x) * dt;
        c->velocity.z += (c->accelLocal.x * fwd.z + c->accelLocal.y * rgt.z) * dt;
        c->yawRate += (yawTorque / sp->inertia) * dt;
        c->yawRate *= fmaxf(0.0f, 1.0f - sp->yawFriction * dt);
        /* giros menos exagerados en drift sostenido: techo propio entre el
         * normal y el del trompo (CAR_SPIN_YAW_MAX 3.2) */
        if (driftHold > 0.0f)
            c->yawRate = clampf(c->yawRate, -CAR_DRIFT_YAW_MAX,
                                CAR_DRIFT_YAW_MAX);
        c->yaw -= c->yawRate * dt;
        c->position.x += c->velocity.x * dt;
        c->position.z += c->velocity.z * dt;
    }
    SusStep(c, dt);

    float nvx = c->velocity.x * fwd.x + c->velocity.z * fwd.z;
    float nvy = c->velocity.x * rgt.x + c->velocity.z * rgt.z;
    /* El desangre mata jitter en parado, pero su componente longitudinal
     * pelea con la traccion: punto fijo vx = a/CAR_LOW_VX_BLEED, y todo
     * coche con arranque < 0.6*6 = 3.6 m/s^2 queda clavado para siempre
     * (coche 10: a=3.40 -> vx=0.53 km/h eterno). Separado: el longitudinal
     * solo actua sin fuerza de motor (cubre gas y reversa, cuyo pedal es
     * br); el lateral y el de yaw se quedan SIEMPRE porque estabilizan
     * derrapes a baja velocidad (banco de agarre de stats_h7) y no luchan
     * contra la traccion. */
    if (fabsf(nvx) < CAR_LOW_VX_THRESH) {
        float bleed = fmaxf(0.0f, 1.0f - CAR_LOW_VX_BLEED * dt);
        float yawBleed = fmaxf(0.0f, 1.0f - CAR_LOW_YAW_BLEED * dt);
        float dvy = nvy * bleed - nvy;
        c->velocity.x += dvy * rgt.x;
        c->velocity.z += dvy * rgt.z;
        c->yawRate *= yawBleed;
        if (driveForce == 0.0f) {
            float dvx = nvx * bleed - nvx;
            c->velocity.x += dvx * fwd.x;
            c->velocity.z += dvx * fwd.z;
        }
        nvy = c->velocity.x * rgt.x + c->velocity.z * rgt.z;
    }

    c->velocityLocal.x = nvx;
    c->velocityLocal.y = nvy;
    c->t_vF = nvx;
    c->t_vR = nvy;
    c->absVel = sqrtf(c->velocity.x * c->velocity.x + c->velocity.z * c->velocity.z);
    c->t_slipDeg = atan2f(nvy, fmaxf(fabsf(nvx), 0.01f)) * 57.2957795f;

    beta = atan2f(nvy, fmaxf(fabsf(nvx), 0.01f));
    float slipMag = fabsf(slipRearRaw) + fabsf(beta) * 0.5f;
    c->driftAmount = clampf((slipMag - CAR_DRIFT_LO_SLIP) * CAR_DRIFT_GAIN, 0.0f, 1.0f);
    /* QUEJA ADMIN 2026-12-13 (analisis con sondas headless): la bandera
     * encendia con el cuerpo a solo ~6 deg porque slipMag pesa el slip del
     * NEUMATICO (que llega a 12-13 deg en transitorios de freno/baden sin
     * que el coche se ponga de lado): el HUD y los puntos contaban
     * derrapes invisibles. Deteccion por ANGULO DE CUERPO con histeresis.
     * QUEJA ADMIN (ronda visual): a 12 deg aun contaba derrapes leves y
     * el indicador resultaba engañoso: ahora ON a 20 deg sostenidos
     * 0.20 s, OFF a 12 deg (un derrape REALmente visible). */
    float betaDeg = fabsf(beta) * 57.2957795f;
    c->driftBetaDeg = betaDeg;
    if (c->drifting) {
        if (betaDeg >= CAR_DRIFT_OFF_DEG) c->driftDetT = CAR_DRIFT_ON_HOLD;
        else c->driftDetT -= dt;
    } else {
        if (betaDeg >= CAR_DRIFT_ON_DEG) c->driftDetT += dt;
        else c->driftDetT = 0.0f;
        if (c->driftDetT > CAR_DRIFT_ON_HOLD) c->driftDetT = CAR_DRIFT_ON_HOLD;
    }
    c->drifting = c->driftDetT >= CAR_DRIFT_ON_HOLD && c->absVel > CAR_DRIFT_MIN_VX;
}

/* ganchos para el harness de regresion de fisica (C9): inyectan inputs
 * sin pasar por IsActionDown (headless) */
void CarTestSetInputs(Car *c, float steer, float throttle, float brake,
                      float ebrake)
{
    c->steer = steer;
    c->throttleInput = throttle;
    c->brakeInput = brake;
    c->ebrakeInput = ebrake;
}

void CarTestStep(Car *c, float dt)
{
    const float h = 1.0f / 120.0f;
    int steps = (int)ceilf(dt / h);
    if (steps < 1) steps = 1;
    if (steps > 8) steps = 8;
    float sub = dt / (float)steps;
    for (int i = 0; i < steps; i++) CarPhysicsStep(c, sub);
}

/* Hito 3: veredicto de la largada al caer el verde. */
void CarApplyLaunch(Car *c, int verdict)
{
    if (verdict == 1) {        /* ARRANQUE_V_PERFECTA */
        c->launchBoostT = 2.0f;
        c->wheelspinT = 0.0f;
    } else if (verdict == 2) { /* ARRANQUE_V_QUEMADA */
        c->launchBoostT = 0.0f;
        c->wheelspinT = 1.5f;
    } else {
        c->launchBoostT = 0.0f;
        c->wheelspinT = 0.0f;
    }
}

/* T5: coche clavado en parrilla durante la cinematica de salida: sin
   velocidad, sin yawRate, rpm en ralentí. No toca position/yaw. */
void CarFreeze(Car *c) {
    if (c == NULL) return;
    c->velocity.x = 0.0f;
    c->velocity.y = 0.0f;
    c->velocity.z = 0.0f;
    c->yawRate = 0.0f;
    c->absVel = 0.0f;
    c->revving = false;
    c->steer = 0.0f;
    c->throttleInput = 0.0f;
    c->brakeInput = 0.0f;
    c->ebrakeInput = 0.0f;
    c->nitroInput = 0.0f;
}

void CarUpdate(Car *c, float dt) {
    float steerInput = 0.0f;
    if (IsActionDown(INPUT_RIGHT)) steerInput += 1.0f;
    if (IsActionDown(INPUT_LEFT))  steerInput -= 1.0f;
    c->steer = steerInput;

    c->throttleInput = IsActionDown(INPUT_ACCELERATE) ? 1.0f : 0.0f;
    c->brakeInput    = IsActionDown(INPUT_BRAKE)      ? 1.0f : 0.0f;
    c->ebrakeInput   = IsActionDown(INPUT_HANDBRAKE)  ? 1.0f : 0.0f;
    c->nitroInput    = IsActionDown(INPUT_NITRO)      ? 1.0f : 0.0f;

    const float h = 1.0f / 120.0f;
    int steps = (int)ceilf(dt / h);
    if (steps < 1) steps = 1;
    if (steps > 8) steps = 8;
    float sub = dt / (float)steps;
    for (int i = 0; i < steps; i++) CarPhysicsStep(c, sub);

    if (c->drifting) c->driftTime += dt; else c->driftTime = 0.0f;

    /* A3b: el balanceo por aceleracion lateral ya NO es kinematico: vive
     * en el DOF de roll de la suspension (sus_rollD, integrado en SusStep
     * con la transferencia de carga real). Aqui queda solo el lean
     * estetico de derrape (el angulo de deriva no produce transferencia
     * de carga en este modelo) y el terreno. Historia: la version
     * kinematica se recorto dos veces por quejas del admin (0.24 rad ->
     * 0.15); el DOF fisico da ~4.6 deg a 1 g sin constantes a mano. */
    float leanTarget = clampf(-c->slipRear * 0.06f * c->driftAmount,
                              -0.10f, 0.10f);
    float pitchAccel = clampf(c->accelLocal.x * 0.009f, -0.12f, 0.12f);
    float bodyBlend = 1.0f - expf(-6.0f * dt);
    c->sus_rollA += (leanTarget - c->sus_rollA) * bodyBlend;
    c->sus_pitchA += (pitchAccel - c->sus_pitchA) * bodyBlend;
    c->roll = clampf(c->terrainRoll + c->sus_rollD + c->sus_rollA,
                     -0.60f, 0.60f);
    /* A3: cabeceo total = via + suspension dinamica + carga (aceleracion);
     * la suspension ya es un oscilador de 2o orden, no se re-suaviza.
     * FIX subidas: la pendiente ESTATICA se contaba DOS VECES (en
     * terrainPitch y en el equilibrio de sus_pitchD, que en rampa
     * constante vale la pendiente de la cuerda entre ejes): el morro
     * apuntaba al doble de la rampa y la trasera atravesaba el suelo.
     * Se descuenta sus_pitchS (la parte no-oscilatoria medida por la
     * propia suspension entre sus dos contactos). */
    c->pitch = clampf(c->terrainPitch + c->sus_pitchD - c->sus_pitchS
                      + c->sus_pitchA, -0.50f, 0.50f);
}

void CarSetTerrain(Car *c, float groundY, float slopeFwd, float slopeRight,
                   float terrainPitch, float terrainRoll, bool onRoad) {
    c->slopeFwd = slopeFwd;
    c->slopeRight = slopeRight;
    c->terrainPitch = terrainPitch;
    c->terrainRoll = terrainRoll;
    c->offroad = !onRoad;
    if (fabsf(groundY - c->sus_groundY) > CAR_SUS_TELEPORT)
        SusSnap(c, groundY);
}

/* Hito 7 (b): colision con muros por sondas. El unico circulo central
 * (r=1.15) dejaba hasta ~1 m de morro DENTRO del muro en choque frontal
 * (media longitud del coche 2.2 m > radio 1.15). Tres sondas cubren los
 * 4.4 m del coche; el golpe en morro/cola aplica ademas un par
 * excentrico (delta-yaw = J*palanca/masa... via impulso lateral). */
bool CarWallResolve(Car *c, CarWallInfo *out) {
    static const float probeOff[3] = { 0.0f, 1.35f, -1.35f };
    static const float probeR[3]   = { 1.15f, 0.90f, 0.90f };
    const Vector3 fwd = CarForward(c);
    const Vector3 rgt = CarRight(c);
    CarWallInfo best = { false, 0.0f, (Vector2){ 0.0f, 0.0f },
                         (Vector3){ 0.0f, 0.0f, 0.0f }, -1 };
    bool any = false;

    for (int i = 0; i < 3; i++) {
        Vector3 p = { c->position.x + fwd.x * probeOff[i], c->position.y,
                      c->position.z + fwd.z * probeOff[i] };
        Vector2 n;
        float pen;
        if (!TrackWallHit(p, probeR[i], &n, &pen)) continue;
        any = true;
        c->position.x += n.x * pen;
        c->position.z += n.y * pen;

        float vn = c->velocity.x * n.x + c->velocity.z * n.y;
        if (vn < 0.0f) {
            float imp = -vn;
            c->velocity.x -= 1.35f * vn * n.x;
            c->velocity.z -= 1.35f * vn * n.y;
            c->yawRate *= 0.80f;
            /* par excentrico: impulso lateral jt en la sonda con palanca
             * probeOff: dYaw = lever * jt * masa / inercia (J = jt*masa) */
            float jt = -(1.35f * vn) * (n.x * rgt.x + n.y * rgt.z);
            float inertia = c->spec.inertia > 100.0f ? c->spec.inertia : 1500.0f;
            float dYaw = -probeOff[i] * jt * c->spec.mass / inertia;
            c->yawRate += clampf(dYaw, -2.5f, 2.5f);
            if (imp > best.impulse) {
                best.hit = true; best.impulse = imp;
                best.normal = n; best.probe = i;
                best.hitPos = p;
            }
        } else if (!best.hit) {
            best.hit = true; best.impulse = 0.0f;
            best.normal = n; best.probe = i;
            best.hitPos = p;
        }
    }
    if (out) *out = best;
    return any;
}

void CarDraw(const Car *car) {

    rlPushMatrix();
    rlTranslatef(car->position.x, car->position.y, car->position.z);
    rlRotatef(car->yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
    rlRotatef(car->pitch * RAD2DEG, 1.0f, 0.0f, 0.0f);
    rlRotatef(car->roll * RAD2DEG, 0.0f, 0.0f, 1.0f);

    /* placeholder low-poly (mismo anclaje que el GLB) en vez de la caja
       roja de raylib que el admin veia como "coche 2D" */
    ModelDrawPlaceholder((Color){ 168, 32, 32, 255 });

    rlPopMatrix();
    /* B8/#30: las luces del jugador se activaban con nightF=0 fijo
     * (sistema implementado pero invisible, patron del FEEDBACK); ahora
     * CarDraw deriva nightF de la hora de Japon como el resto de escenas */
    float nightF = 0.0f;
    JaponSkyPalette(JaponGetTimeOfDay(), NULL, NULL, &nightF);
    CarLightsDraw(car, nightF);
}

/* B8/#30: charco de luz del faro de noche. UN quad alargado sobre el
 * suelo (presupuesto Celeron), teñido por nightF. Los emisivos del coche
 * (pilotos/faros) viven horneados en el GLB; prohibido dibujar formas de
 * raylib sobre el modelo. */
/* Hito 6 (INVEST-ATMOSFERA, recomendacion 2): flare aditivo de faro.
 * Textura radial 32x32 generada una vez; 2 billboards con blend aditivo
 * en los anclajes de faro (local: x=+-0.62, y=0.05, z=-1.90, morro=-Z).
 * DrawBillboard y no quads rlgl manuales: RLSW no rasteriza quads
 * inmediatos con textura (sonda numerica: solido 484 px vs textura 2 px). */
static Texture2D s_flareTex;
static bool     s_flareTexReady = false;

static Texture2D CarFlareTex(void)
{
    if (s_flareTexReady) return s_flareTex;
    Image img = GenImageColor(32, 32, BLANK);
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++) {
            float dx = (float)x - 15.5f, dy = (float)y - 15.5f;
            float d = sqrtf(dx * dx + dy * dy) / 15.5f;
            if (d > 1.0f) continue;
            unsigned char a =
                (unsigned char)(255.0f * (1.0f - d) * (1.0f - d));
            ImageDrawPixel(&img, x, y, (Color){ 255, 224, 170, a });
        }
    s_flareTex = LoadTextureFromImage(img);
    UnloadImage(img);
    s_flareTexReady = true;
    return s_flareTex;
}

void CarFlaresDraw(const Car *c, float nightF, Camera3D cam)
{
    if (nightF <= 0.35f) return;
    Texture2D tex = CarFlareTex();
    float size = 0.55f + 0.75f * nightF;
    Color col = { 255, 224, 170, (unsigned char)(230.0f * nightF) };
    float cy = cosf(c->yaw), sy = sinf(c->yaw);
    float cp = cosf(c->pitch), sp = sinf(c->pitch);
    float cr = cosf(c->roll), sr = sinf(c->roll);
    rlSetBlendMode(RL_BLEND_ADDITIVE);
    for (int side = -1; side <= 1; side += 2) {
        /* local (x,y,z) -> mundo con yaw/pitch/roll del coche */
        float lx = 0.62f * (float)side, ly = 0.05f, lz = -1.90f;
        float x1 = lx, y1 = ly * cp - lz * sp, z1 = ly * sp + lz * cp;
        float x2 = x1 * cr - y1 * sr, y2 = x1 * sr + y1 * cr;
        Vector3 p = { c->position.x + x2 * cy - z1 * sy,
                      c->position.y + y2,
                      c->position.z + x2 * sy + z1 * cy };
        DrawBillboard(cam, tex, p, size, col);
    }
    rlSetBlendMode(RL_BLEND_ALPHA);
}

void CarLightsDraw(const Car *c, float nightF) {
    if (nightF <= 0.35f) return;

    /* Queja admin 2026-12-12 (luces que giran sin seguir la malla): el
     * charco de luz es LUZ SOBRE EL ASFALTO: solo sigue el yaw del
     * coche; con pitch/roll de la suspension se inclinaba y se hundia
     * en cuestas. Los emisivos del coche viven horneados en el GLB. */
    rlPushMatrix();
    rlTranslatef(c->position.x, c->position.y, c->position.z);
    rlRotatef(c->yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);

    Color pool = { 255, 232, 176,
                   (unsigned char)(74.0f * nightF + 18.0f) };
    DrawPlane((Vector3) { 0.0f, -0.42f, -8.5f }, (Vector2) { 5.2f, 13.0f },
              pool);
    rlPopMatrix();
}
