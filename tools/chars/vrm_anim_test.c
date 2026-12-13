/* vrm_anim_test - diagnostico numerico de las animaciones VRM (queja del
   admin: "las animaciones de los .VRM estan rotas, deformando los modelos
   sin sentido").  Carga un modelo VRM + un clip .anim, construye el
   ModelAnimation con VrmPlayerBuildAnim y verifica por frame muestreado:
   1) mapeo de huesos del clip contra el esqueleto (mapped);
   2) conservacion de longitudes de hueso en espacio mundo:
      |pose[i] - pose[parent]| vs |bind[i] - bind[parent]| (desviacion max);
      una deformacion "sin sentido" rompe longitudes (estiramiento plegado);
   3) plausibilidad: head.y > hips.y y pies cerca del suelo (y >= -0.1).
   Uso: DISPLAY=:99 ./build/vrm_anim_test <modelo.vrm> <clip.anim>.
   Salida: "RESUMEN: ..." + OK o FAIL. */
#include "raylib.h"
#include "raymath.h"
#include "anim_vrm.h"
#include "model.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

int main(int argc, char **argv)
{
    const char *vrmPath = argc > 1 ? argv[1]
                                   : "assets/characters_opt/1747537329115334711__hq.vrm";
    const char *animPath = argc > 2 ? argv[2] : "assets/animations/idle.anim";

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(320, 240, "vrm_anim_test");

    Model model = { 0 };
    if (!ModelTryLoadRel(vrmPath, &model) || model.meshCount == 0) {
        printf("RESUMEN: FAIL carga modelo %s\n", vrmPath);
        return 1;
    }
    if (model.skeleton.bones == 0 || model.skeleton.boneCount == 0) {
        printf("RESUMEN: FAIL sin esqueleto\n");
        return 1;
    }
    printf("modelo: %u huesos, %d meshes\n", model.skeleton.boneCount,
           model.meshCount);

    VrmClip clip;
    if (!VrmClipLoad(animPath, &clip)) {
        printf("RESUMEN: FAIL carga clip %s\n", animPath);
        return 1;
    }
    printf("clip: %d frames @%d fps\n", clip.frameCount, clip.fps);

    VrmPlayer player;
    memset(&player, 0, sizeof(player));
    int mapped = VrmPlayerBind(&player, &clip, &model, NULL);
    printf("mapeados: %d/%d\n", mapped, VRM_CLIP_BONES);
    if (mapped <= 0) {
        printf("RESUMEN: FAIL sin mapeo de huesos\n");
        return 1;
    }

    ModelAnimation anim;
    if (!VrmPlayerBuildAnim(&player, &model, &anim)) {
        printf("RESUMEN: FAIL build anim\n");
        return 1;
    }

    /* longitudes de bind en mundo entre hueso y su padre */
    unsigned int N = model.skeleton.boneCount;
    float *bindLen = calloc(N, sizeof(float));
    for (unsigned int i = 0; i < N; i++) {
        int p = model.skeleton.bones[i].parent;
        if (p < 0) continue;
        Vector3 a = model.skeleton.bindPose[i].translation;
        Vector3 b = model.skeleton.bindPose[p].translation;
        bindLen[i] = Vector3Distance(a, b);
    }

    float maxDev = 0.0f;
    int fail = 0;
    int samples[5] = { 0, clip.frameCount / 4, clip.frameCount / 2,
                       (3 * clip.frameCount) / 4, clip.frameCount - 1 };
    for (int s = 0; s < 5; s++) {
        int f = samples[s];
        if (f < 0 || f >= anim.keyframeCount) continue;
        Transform *pose = anim.keyframePoses[f];
        float hipsY = 0, headY = -1e9f, minFootY = 1e9f;
        for (unsigned int i = 0; i < N; i++) {
            int p = model.skeleton.bones[i].parent;
            const char *nm = model.skeleton.bones[i].name;
            if (strcmp(nm, "J_Bip_C_Hips") == 0) hipsY = pose[i].translation.y;
            if (strcmp(nm, "J_Bip_C_Head") == 0) headY = pose[i].translation.y;
            if (strcmp(nm, "J_Bip_L_Foot") == 0
                || strcmp(nm, "J_Bip_R_Foot") == 0)
                minFootY = fminf(minFootY, pose[i].translation.y);
            if (p < 0 || bindLen[i] < 1e-4f) continue;
            /* el hips NO se comprueba: su "longitud" es la altura de la
               cadera y la animacion la cambia a proposito (saltos, idle) */
            if (strcmp(nm, "J_Bip_C_Hips") == 0) continue;
            float len = Vector3Distance(pose[i].translation,
                                        pose[p].translation);
            float dev = fabsf(len - bindLen[i]) / bindLen[i];
            if (dev > maxDev) maxDev = dev;
        }
        printf("frame %4d: devMax=%5.2f%% hipsY=%.3f headY=%.3f footMinY=%.3f\n",
               f, maxDev * 100.0f, hipsY, headY, minFootY);
        {   /* top-5 huesos con mayor desviacion en este frame */
            float devs[512]; int idx[512]; unsigned int nb = 0;
            for (unsigned int i = 0; i < N && nb < 512; i++) {
                int p = model.skeleton.bones[i].parent;
                if (p < 0 || bindLen[i] < 1e-4f) continue;
                float len = Vector3Distance(pose[i].translation, pose[p].translation);
                devs[nb] = fabsf(len - bindLen[i]) / bindLen[i]; idx[nb] = (int)i; nb++;
            }
            for (int a = 0; a < 5; a++)
                for (unsigned int b = a + 1; b < nb; b++)
                    if (devs[b] > devs[a]) {
                        float td = devs[a]; devs[a] = devs[b]; devs[b] = td;
                        int ti = idx[a]; idx[a] = idx[b]; idx[b] = ti;
                    }
            for (int a = 0; a < 5 && a < (int)nb; a++)
                if (devs[a] > 0.05f)
                    printf("   %2d %-24s dev=%7.2f%% bind=%.4f anim=%.4f\n", a,
                           model.skeleton.bones[idx[a]].name, devs[a]*100.0f,
                           bindLen[idx[a]],
                           Vector3Distance(pose[idx[a]].translation,
                                           pose[model.skeleton.bones[idx[a]].parent].translation));
        }
        if (headY < hipsY) {
            printf("  FAIL: cabeza debajo de la cadera\n");
            fail = 1;
        }
        if (minFootY < -0.15f) {
            printf("  FAIL: pies bajo el suelo (%.3f)\n", minFootY);
            fail = 1;
        }
    }
    printf("devMax global: %.2f%%\n", maxDev * 100.0f);
    if (maxDev > 0.05f) {
        printf("FAIL: longitudes de hueso no conservadas (>5%%)\n");
        fail = 1;
    }
    printf("RESUMEN: %s\n", fail ? "FAIL" : "OK");
    return fail;
}
