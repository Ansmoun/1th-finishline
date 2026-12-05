/* anim_debug: diagnostico numerico de la aplicacion de clips .anim a un VRM.
   uso: anim_debug <modelo.vrm> <clip.anim> <t 0..1> */
#define _POSIX_C_SOURCE 200809L
#include "raylib.h"
#include "raymath.h"
#include "anim_vrm.h"
#include "vrm_loader.h"

#include <math.h>
#include <stdlib.h>
#include <stdio.h>

int main(int argc, char **argv)
{
    if (argc < 4) { printf("uso: anim_debug <vrm> <anim> <t>\n"); return 1; }
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(320, 240, "anim_debug");

    Model m = VrmLoadModel(argv[1]);
    printf("skeleton bones=%u boneMatrices=%s\n", m.skeleton.boneCount,
           m.boneMatrices ? "si" : "NO");
    if (m.skeleton.bones) {
        int printed = 0;
        for (unsigned int i = 0; i < m.skeleton.boneCount && printed < 8; i++) {
            if (strstr(m.skeleton.bones[i].name, "J_Bip")) {
                printf("  bone[%u]=%s parent=%d\n", i, m.skeleton.bones[i].name,
                       m.skeleton.bones[i].parent);
                printed++;
            }
        }
    }
    int meshConJoints = 0;
    for (int k = 0; k < m.meshCount; k++)
        if (m.meshes[k].boneIndices != 0) meshConJoints++;
    printf("meshes=%d con boneIndices=%d\n", m.meshCount, meshConJoints);

    VrmClip clip;
    if (!VrmClipLoad(argv[2], &clip)) { printf("clip ilegible\n"); return 1; }
    printf("clip frames=%d fps=%d\n", clip.frameCount, clip.fps);

    VrmPlayer p;
    int mapped = VrmPlayerBind(&p, &clip, &m, 0);
    printf("mapeados=%d\n", mapped);
    for (int b = 0; b < VRM_CLIP_BONES; b++)
        printf("  %s -> %d\n", clip.nombres[b], p.boneIdx[b]);

    ModelAnimation anim;
    if (!VrmPlayerBuildAnim(&p, &m, &anim)) { printf("build fallo\n"); return 1; }
    printf("anim keyframes=%d boneCount=%u\n", anim.keyframeCount, anim.boneCount);

    float t = (float)atof(argv[3]);
    float frame = t * (float)anim.keyframeCount;
    UpdateModelAnimation(m, anim, frame);

    /* cuanto cambiaron boneMatrices y vertices */
    float maxDelta = 0.0f;
    for (unsigned int b = 0; b < m.skeleton.boneCount; b++) {
        Matrix mm = m.boneMatrices[b];
        float d = fabsf(mm.m12) + fabsf(mm.m13) + fabsf(mm.m14);
        if (d > maxDelta) maxDelta = d;
    }
    printf("max |boneMatrices[m12..14]| = %f\n", (double)maxDelta);
    if (m.meshes[0].animVertices != 0 && m.meshes[0].vertices != 0) {
        float dv = 0.0f;
        for (int i = 0; i < m.meshes[0].vertexCount * 3; i++) {
            float d = fabsf(m.meshes[0].animVertices[i] - m.meshes[0].vertices[i]);
            if (d > dv) dv = d;
        }
        printf("mesh0 max |animVertices-vertices| = %f\n", (double)dv);
    } else {
        printf("mesh0 animVertices=%s vertices=%s\n",
               m.meshes[0].animVertices ? "si" : "NO",
               m.meshes[0].vertices ? "si" : "NO");
    }
    CloseWindow();
    return 0;
}
