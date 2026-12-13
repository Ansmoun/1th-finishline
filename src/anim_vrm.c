/* anim_vrm - aplicacion de clips .anim a modelos VRM (M2).
   Formato .anim (ver tools/chars/vrma_convert.py):
     "VRMA1" | u8 res | u16 fps | u32 frames | u32 boneCount
     boneCount x 32B nombre | frames x (boneCount x 4f32 quat, 3f32 hips)
   Los quats son reemplazo de la rotacion LOCAL del hueso humanoide respecto
   a la T-pose (convencion VRMA/UniVRM); la traslacion de hips es la altura
   ABSOLUTA en espacio normalizado (T-pose = 1.0), Y arriba: se escala por
   la altura real de hips del modelo (verificado con los 3 clips).
   Aplicacion: se reconstruyen poses MUNDO por hueso (cadena de padres) y se
   genera un ModelAnimation de raylib; UpdateModelAnimation hace el skinning
   (CPU o GPU segun shader). Los huesos sin canal quedan en bind pose, asi
   los dedos/falda no se rompen. */
#include "anim_vrm.h"
#include "raymath.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool VrmClipLoad(const char *path, VrmClip *out)
{
    memset(out, 0, sizeof(*out));
    int size = 0;
    unsigned char *d = (unsigned char *)LoadFileData(path, &size);
    if (d == 0 || size < 16) {
        if (d != 0) MemFree(d);
        return false;
    }
    if (memcmp(d, "VRMA1", 5) != 0) {
        MemFree(d);
        return false;
    }
    int off = 5;
    unsigned char res = d[off]; off += 1;
    (void)res;
    unsigned short fps = 0;
    memcpy(&fps, d + off, 2); off += 2;
    unsigned int frames = 0;
    memcpy(&frames, d + off, 4); off += 4;
    unsigned int boneCount = 0;
    memcpy(&boneCount, d + off, 4); off += 4;
    if (boneCount != VRM_CLIP_BONES || frames == 0) {
        MemFree(d);
        return false;
    }
    out->fps = (int)fps;
    out->frameCount = (int)frames;
    for (unsigned int b = 0; b < boneCount; b++) {
        memcpy(out->nombres[b], d + off, VRM_CLIP_NAME);
        out->nombres[b][VRM_CLIP_NAME - 1] = '\0';
        off += VRM_CLIP_NAME;
    }
    size_t stride = (size_t)boneCount * 4 * sizeof(float) + 3 * sizeof(float);
    size_t total = (size_t)frames * stride;
    if (off + (int)total > size) {
        MemFree(d);
        return false;
    }
    out->data = (float *)MemAlloc((int)total);
    memcpy(out->data, d + off, total);
    MemFree(d);
    return true;
}

void VrmClipUnload(VrmClip *clip)
{
    if (clip->data != 0) {
        MemFree(clip->data);
        clip->data = 0;
    }
}

const char *VrmBoneStdToNodeName(const char *std)
{
    /* VRoid Hub exporta los huesos bipedos como J_Bip_<C|L|R>_<Parte>. */
    static const char *map[][2] = {
        { "hips", "J_Bip_C_Hips" },
        { "spine", "J_Bip_C_Spine" },
        { "chest", "J_Bip_C_Chest" },
        { "upperChest", "J_Bip_C_UpperChest" },
        { "neck", "J_Bip_C_Neck" },
        { "head", "J_Bip_C_Head" },
        { "leftShoulder", "J_Bip_L_Shoulder" },
        { "leftUpperArm", "J_Bip_L_UpperArm" },
        { "leftLowerArm", "J_Bip_L_LowerArm" },
        { "leftHand", "J_Bip_L_Hand" },
        { "rightShoulder", "J_Bip_R_Shoulder" },
        { "rightUpperArm", "J_Bip_R_UpperArm" },
        { "rightLowerArm", "J_Bip_R_LowerArm" },
        { "rightHand", "J_Bip_R_Hand" },
        { "leftUpperLeg", "J_Bip_L_UpperLeg" },
        { "leftLowerLeg", "J_Bip_L_LowerLeg" },
        { "leftFoot", "J_Bip_L_Foot" },
        { "leftToes", "J_Bip_L_ToeBase" },
        { "rightUpperLeg", "J_Bip_R_UpperLeg" },
        { "rightLowerLeg", "J_Bip_R_LowerLeg" },
        { "rightFoot", "J_Bip_R_Foot" },
        { "rightToes", "J_Bip_R_ToeBase" },
    };
    for (unsigned int i = 0; i < sizeof(map) / sizeof(map[0]); i++)
        if (strcmp(map[i][0], std) == 0) return map[i][1];
    return 0;
}

int VrmPlayerBind(VrmPlayer *p, const VrmClip *clip, Model *model,
                  const char *bonemap)
{
    memset(p, 0, sizeof(*p));
    if (model->skeleton.bones == 0 || model->skeleton.boneCount == 0) return -1;
    p->clip = *clip;
    for (int b = 0; b < VRM_CLIP_BONES; b++) p->boneIdx[b] = -1;

    char(*mapNames)[VRM_CLIP_NAME] = 0;
    if (bonemap != 0 && FileExists(bonemap)) {
        char *txt = LoadFileText(bonemap);
        if (txt != 0) {
            mapNames = (char(*)[VRM_CLIP_NAME])MemAlloc(
                (int)(VRM_CLIP_BONES * VRM_CLIP_NAME));
            memset(mapNames, 0, VRM_CLIP_BONES * VRM_CLIP_NAME);
            char std[48], node[64];
            int line = 0, pos = 0;
            while (txt[pos] != '\0') {
                if (sscanf(txt + pos, "%63s %63s", std, node) == 2) {
                    for (int b = 0; b < VRM_CLIP_BONES; b++) {
                        if (strcmp(clip->nombres[b], std) == 0) {
                            snprintf(mapNames[b], VRM_CLIP_NAME, "%.31s", node);
                            break;
                        }
                    }
                }
                while (txt[pos] != '\0' && txt[pos] != '\n') pos++;
                if (txt[pos] == '\n') pos++;
                line++;
            }
            UnloadFileText(txt);
        }
    }

    int mapped = 0;
    for (int b = 0; b < VRM_CLIP_BONES; b++) {
        const char *want = (mapNames != 0 && mapNames[b][0] != '\0')
                               ? mapNames[b]
                               : VrmBoneStdToNodeName(clip->nombres[b]);
        if (want == 0) continue;
        for (unsigned int k = 0; k < model->skeleton.boneCount; k++) {
            if (strcmp(model->skeleton.bones[k].name, want) == 0) {
                p->boneIdx[b] = (int)k;
                mapped++;
                break;
            }
        }
    }
    if (mapNames != 0) MemFree(mapNames);
    return mapped;
}

bool VrmPlayerBuildAnim(const VrmPlayer *p, Model *model, ModelAnimation *out)
{
    memset(out, 0, sizeof(*out));
    const VrmClip *clip = &p->clip;
    if (clip->data == 0 || model->skeleton.bones == 0) return false;

    unsigned int N = model->skeleton.boneCount;
    out->boneCount = N;
    out->keyframeCount = clip->frameCount;
    out->keyframePoses = (ModelAnimPose *)MemAlloc(
        (int)((size_t)clip->frameCount * sizeof(ModelAnimPose)));
    for (int f = 0; f < clip->frameCount; f++)
        out->keyframePoses[f] = (ModelAnimPose)MemAlloc((int)(N * sizeof(Transform)));
    snprintf(out->name, sizeof(out->name), "%s", "vrmclip");

    /* bind local: raymath es de vectores FILA (v*M): un punto local se
       transforma local * parent * ... , asi que el local bind es
       bindWorld[i] * inv(bindWorld[parent]) (NO inv(parent)*child, que
       mezcla convenciones y deforma el modelo animado, queja 3). */
    Transform *bindLocal = (Transform *)MemAlloc((int)(N * sizeof(Transform)));
    Matrix *bindWorld = (Matrix *)MemAlloc((int)(N * sizeof(Matrix)));
    for (unsigned int i = 0; i < N; i++) {
        Transform *bp = &model->skeleton.bindPose[i];
        bindWorld[i] = MatrixMultiply(
            MatrixScale(bp->scale.x, bp->scale.y, bp->scale.z),
            MatrixMultiply(QuaternionToMatrix(bp->rotation),
                           MatrixTranslate(bp->translation.x, bp->translation.y,
                                           bp->translation.z)));
    }
    for (unsigned int i = 0; i < N; i++) {
        int parent = model->skeleton.bones[i].parent;
        Matrix local = (parent >= 0 && (unsigned int)parent < N)
                           ? MatrixMultiply(bindWorld[i],
                                            MatrixInvert(bindWorld[parent]))
                           : bindWorld[i];
        MatrixDecompose(local, &bindLocal[i].translation, &bindLocal[i].rotation,
                        &bindLocal[i].scale);
    }

    int hipsClip = -1;
    for (int b = 0; b < VRM_CLIP_BONES; b++)
        if (strcmp(clip->nombres[b], "hips") == 0) hipsClip = b;

    /* Convencion VRMA (UniVRM): los quats son rotaciones ABSOLUTAS del hueso
       respecto a la T-pose (los huesos humanoide de un VRM normalizado tienen
       rotacion local identidad en reposo), y la traslacion de hips viene en
       espacio normalizado con la altura de T-pose = 1.0, asi que se escala
       por la altura real de hips del modelo y REEMPLAZA su posicion local.
       Verificado con thinking/idle/stretch: hips y ≈ 1.0-1.03 constante
       (altura absoluta, no delta), t*hipsH reproduce la pose correcta. */
    float hipsH = 1.0f;
    if (hipsClip >= 0 && p->boneIdx[hipsClip] >= 0) {
        float y = model->skeleton.bindPose[p->boneIdx[hipsClip]].translation.y;
        if (y > 0.001f) hipsH = y;
    }

    for (int f = 0; f < clip->frameCount; f++) {
        const float *fd = clip->data + (size_t)f * (VRM_CLIP_BONES * 4 + 3);
        Transform *pose = out->keyframePoses[f];
        for (unsigned int i = 0; i < N; i++) {
            int parent = model->skeleton.bones[i].parent;
            Transform local = bindLocal[i];
            for (int b = 0; b < VRM_CLIP_BONES; b++) {
                if (p->boneIdx[b] != (int)i) continue;
                const float *q = fd + (size_t)b * 4;
                Quaternion qr = { q[0], q[1], q[2], q[3] };
                local.rotation = qr;
                if (b == hipsClip) {
                    const float *t = fd + (size_t)VRM_CLIP_BONES * 4;
                    local.translation = (Vector3){ t[0] * hipsH, t[1] * hipsH,
                                                   t[2] * hipsH };
                }
                break;
            }
            Matrix lm = MatrixMultiply(
                MatrixScale(local.scale.x, local.scale.y, local.scale.z),
                MatrixMultiply(QuaternionToMatrix(local.rotation),
                               MatrixTranslate(local.translation.x,
                                               local.translation.y,
                                               local.translation.z)));
            if (parent >= 0 && (unsigned int)parent < N) {
                Transform *pp = &pose[parent];
                Matrix pm = MatrixMultiply(
                    MatrixScale(pp->scale.x, pp->scale.y, pp->scale.z),
                    MatrixMultiply(QuaternionToMatrix(pp->rotation),
                                   MatrixTranslate(pp->translation.x,
                                                   pp->translation.y,
                                                   pp->translation.z)));
                lm = MatrixMultiply(lm, pm);
            }
            MatrixDecompose(lm, &pose[i].translation, &pose[i].rotation,
                            &pose[i].scale);
        }
    }

    MemFree(bindLocal);
    MemFree(bindWorld);
    return true;
}

void VrmModelAnimUnload(ModelAnimation *anim)
{
    if (anim->keyframePoses != 0) {
        for (int f = 0; f < anim->keyframeCount; f++)
            if (anim->keyframePoses[f] != 0) MemFree(anim->keyframePoses[f]);
        MemFree(anim->keyframePoses);
        anim->keyframePoses = 0;
    }
}
