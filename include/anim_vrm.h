#ifndef ANIM_VRM_H
#define ANIM_VRM_H

#include "raylib.h"

/* M2: animaciones humanoides para modelos VRM como recurso EXTERNO.
   Los .vrm de main no se tocan: los clips (.anim, generados por
   tools/chars/vrma_convert.py desde .vrma) se cargan aparte y se aplican
   por NOMBRE de hueso humanoide estandar (hips, spine, leftUpperArm...),
   nunca por indice, para que sirvan a los 21 modelos a la vez. */

#define VRM_CLIP_BONES 22
#define VRM_CLIP_NAME 32

typedef struct {
    int fps;
    int frameCount;
    float *data;      /* frameCount x (VRM_CLIP_BONES*4 quat + 3 hips xyz) */
    char nombres[VRM_CLIP_BONES][VRM_CLIP_NAME];
} VrmClip;

typedef struct {
    VrmClip clip;
    int boneIdx[VRM_CLIP_BONES]; /* indice en model.skeleton por clip bone, -1 = sin mapear */
} VrmPlayer;

/* Carga un .anim. Devuelve false si el formato no es valido. */
bool VrmClipLoad(const char *path, VrmClip *out);

void VrmClipUnload(VrmClip *clip);

/* Prepara un reproductor para un modelo: mapea huesos por nombre.
   bonemap: archivo opcional "estandar nombreNodo" por linea (generado con
   tools/chars/vrm_bonemap.py); si es 0 se usa la heuristica J_Bip de VRoid.
   Devuelve cuantos huesos del clip quedaron mapeados (-1 si el modelo no
   tiene esqueleto). */
int VrmPlayerBind(VrmPlayer *p, const VrmClip *clip, Model *model,
                  const char *bonemap);

/* Construye un ModelAnimation de raylib (poses mundo, huesos del esqueleto
   del modelo) para el frame actual del clip. El llamador libera con
   VrmModelAnimUnload(). Los huesos sin canal conservan su bind pose. */
bool VrmPlayerBuildAnim(const VrmPlayer *p, Model *model, ModelAnimation *out);

void VrmModelAnimUnload(ModelAnimation *anim);

/* Heuristica J_Bip (VRoid): nombre estandar -> nombre de nodo del modelo.
   Devuelve 0 si no hay regla para ese hueso. */
const char *VrmBoneStdToNodeName(const char *std);

#endif /* ANIM_VRM_H */
