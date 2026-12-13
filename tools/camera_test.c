/* Hito 2: editor de camara y presets (persistencia y A/B de matriz).
 * - los 3 parametros del editor (distancia, altura, picada) + lateral
 *   cambian la vista de forma medible (posicion/target de la camara)
 * - el preset ciclado y los valores editados SOBREVIVEN a un reinicio
 *   (save -> ChaseCamInit)
 * - el ciclo ChaseCamCycle recorre los 5 presets en orden y persiste
 */
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include "../include/camera.h"
#include "../include/save.h"

extern void SaveResetForTest(void);

static int g_fails = 0;
static void Check(const char *name, int ok, const char *detail) {
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static Car MakeCar(void)
{
    Car c;
    CarInit(&c);
    c.position = (Vector3){ 0.0f, 0.5f, 0.0f };
    c.velocity = (Vector3){ 0.0f, 0.0f, -20.0f };
    c.yaw = 0.0f;
    CarSetTerrain(&c, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, true);
    return c;
}

static void StepCam(ChaseCam *cc, Car *c)
{
    for (int i = 0; i < 30; i++)
        ChaseCamUpdate(cc, c, 1.0f / 60.0f);
}

int main(void)
{
    char buf[160];
    remove("build/save.ini");
    remove("build/save.1.ini");
    remove("build/save.meta");
    SaveResetForTest();
    SaveInit();

    Car car = MakeCar();

    /* base: perseguida sin edicion */
    ChaseCam base; ChaseCamInit(&base);
    StepCam(&base, &car);
    Vector3 p0 = base.cam.position, t0 = base.cam.target;

    /* A/B: cada parametro del editor mueve la camara */
    float dDist = 0.0f, dHeight = 0.0f, dPitch = 0.0f, dLat = 0.0f;
    {
        ChaseCam cc; ChaseCamInit(&cc);
        cc.editDist = 2.0f; StepCam(&cc, &car);
        dDist = fabsf(cc.cam.position.z - p0.z);
    }
    {
        ChaseCam cc; ChaseCamInit(&cc);
        cc.editHeight = 1.5f; StepCam(&cc, &car);
        dHeight = fabsf(cc.cam.position.y - p0.y);
    }
    {
        ChaseCam cc; ChaseCamInit(&cc);
        cc.pitch = 0.30f; StepCam(&cc, &car);
        dPitch = fabsf(cc.cam.target.y - t0.y);
    }
    {
        ChaseCam cc; ChaseCamInit(&cc);
        cc.lat = 1.5f; StepCam(&cc, &car);
        dLat = fabsf(cc.cam.position.x - p0.x);
    }
    snprintf(buf, sizeof(buf), "ddist=%.2f dheight=%.2f dpitch=%.2f dlat=%.2f m",
             dDist, dHeight, dPitch, dLat);
    Check("H2: los 4 parametros del editor cambian la vista (A/B)",
          dDist > 0.5f && dHeight > 0.5f && dPitch > 0.05f && dLat > 0.5f, buf);

    /* persistencia: valores editados + preset sobreviven a reinicio */
    SaveSetOptionInt("cam_dist", 2500);
    SaveSetOptionInt("cam_height", -800);
    SaveSetOptionInt("cam_pitch", 150);
    SaveSetOptionInt("cam_lat", -600);
    SaveSetOptionInt("cam_preset", CAM_PRESET_FAR);
    SavePersist();

    ChaseCam cc2; ChaseCamInit(&cc2);
    snprintf(buf, sizeof(buf), "dist=%.2f height=%.2f pitch=%.2f lat=%.2f preset=%d",
             cc2.editDist, cc2.editHeight, cc2.pitch, cc2.lat, cc2.preset);
    Check("H2: el editor y el preset sobreviven el reinicio (save)",
          fabsf(cc2.editDist - 2.5f) < 0.01f
          && fabsf(cc2.editHeight + 0.8f) < 0.01f
          && fabsf(cc2.pitch - 0.15f) < 0.01f
          && fabsf(cc2.lat + 0.6f) < 0.01f
          && cc2.preset == CAM_PRESET_FAR, buf);

    /* ciclo de presets: arranca en PERSEGUIDA, recorre los 5 en orden
     * y deja el ultimo persistido */
    SaveSetOptionInt("cam_preset", CAM_PRESET_CHASE);
    SavePersist();
    ChaseCam cc3; ChaseCamInit(&cc3);
    int seqOk = (cc3.preset == CAM_PRESET_CHASE);
    for (int i = 1; i < CAM_PRESET_N; i++) {
        ChaseCamCycle(&cc3);
        if (cc3.preset != i) seqOk = 0;
    }
    Check("H2: el ciclo recorre los 5 presets en orden y persiste",
          seqOk && SaveGetOptionInt("cam_preset", -1) == CAM_PRESET_CINEMA,
          ChaseCamPresetName(SaveGetOptionInt("cam_preset", 0)));

    /* capo/parachoques rigidos: la camara va pegada al morro */
    ChaseCam cc4; ChaseCamInit(&cc4);
    cc4.preset = CAM_PRESET_HOOD;
    StepCam(&cc4, &car);
    float dxCap = fabsf(cc4.cam.position.x - car.position.x);
    snprintf(buf, sizeof(buf), "|pos-car|=(%.2f,%.2f) (capo)",
             dxCap, fabsf(cc4.cam.position.y - (car.position.y + 1.10f)));
    Check("H2: el capo va rigido al morro (sin lag)",
          dxCap < 0.2f
          && fabsf(cc4.cam.position.y - (car.position.y + 1.10f)) < 0.1f, buf);

    /* G-D: FOV punch al aterrizar (aire->contacto con impacto vertical).
     * A/B: aterrizaje duro (heaveV -6 m/s) abre el FOV por encima del
     * crucero; aterrizaje suave (heaveV -0.2) no lo mueve. */
    {
        ChaseCam cl; ChaseCamInit(&cl);
        cl.fovUser = 60.0f;
        for (int i = 0; i < 60; i++) {
            car.sus_airborne = true;
            car.sus_heaveV = -6.0f;
            ChaseCamUpdate(&cl, &car, 1.0f / 60.0f);
        }
        float fovCrucero = cl.cam.fovy;
        car.sus_airborne = false;
        car.sus_heaveV = -6.0f;
        ChaseCamUpdate(&cl, &car, 1.0f / 60.0f);
        float fovAterrizaje = cl.cam.fovy;
        float punchDuro = fovAterrizaje - fovCrucero;

        ChaseCam cs; ChaseCamInit(&cs);
        cs.fovUser = 60.0f;
        for (int i = 0; i < 60; i++) {
            car.sus_airborne = true;
            car.sus_heaveV = -0.2f;
            ChaseCamUpdate(&cs, &car, 1.0f / 60.0f);
        }
        float baseSuave = cs.cam.fovy;
        car.sus_airborne = false;
        car.sus_heaveV = -0.2f;
        ChaseCamUpdate(&cs, &car, 1.0f / 60.0f);
        float punchSuave = cs.cam.fovy - baseSuave;

        snprintf(buf, sizeof(buf), "punch duro=%.3f deg suave=%.3f deg (max 0.15)",
                 punchDuro, punchSuave);
        Check("G-D: el aterrizaje duro abre el FOV (punch 0.04-0.15 deg)",
              punchDuro > 0.03f && punchDuro <= 0.15f, buf);
        Check("G-D: el aterrizaje suave no abre el FOV (sutil)",
              punchSuave < 0.005f, buf);

        float fovDecay = cl.cam.fovy;
        for (int i = 0; i < 90; i++)
            ChaseCamUpdate(&cl, &car, 1.0f / 60.0f);
        snprintf(buf, sizeof(buf), "fov 1.5 s tras aterrizar: %.3f -> %.3f",
                 fovAterrizaje, cl.cam.fovy);
        Check("G-D: el punch decae en ~1.5 s (vuelve al crucero)",
              fabsf(cl.cam.fovy - fovCrucero) < 0.5f
              && cl.cam.fovy < fovAterrizaje - 0.01f, buf);
        (void)fovDecay;
        car.sus_heaveV = 0.0f;
    }

    printf("%s\n", g_fails == 0 ? "CAMERA_TEST OK" : "CAMERA_TEST FAIL");
    return g_fails;
}
