#define _POSIX_C_SOURCE 200809L

#include "model.h"
#include "model_vd.h"
#include "save.h"
#include "raymath.h"
#include "rlgl.h"
#include "vrm_loader.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static char g_status[160] = "sin modelo";

const char *ModelStatus(void) { return g_status; }

static const char kCarVS[] =
    "#version 330                       \n"
    "in vec3 vertexPosition;            \n"
    "in vec3 vertexNormal;              \n"
    "in vec2 vertexTexCoord;            \n"
    "in vec4 vertexColor;               \n"
    "out vec2 fragTexCoord;             \n"
    "out vec4 fragColor;                \n"
    "out vec3 vNormal;                  \n"
    "uniform mat4 mvp;                  \n"
    "uniform mat4 matModel;             \n"
    "void main()                        \n"
    "{                                  \n"
    "    fragTexCoord = vertexTexCoord; \n"
    "    fragColor = vertexColor;       \n"
    "    vNormal = (matModel*vec4(vertexNormal, 0.0)).xyz; \n"
    "    gl_Position = mvp*vec4(vertexPosition, 1.0); \n"
    "}                                  \n";

static const char kCarFS[] =
    "#version 330       \n"
    "in vec2 fragTexCoord;              \n"
    "in vec4 fragColor;                 \n"
    "in vec3 vNormal;                   \n"
    "out vec4 finalColor;               \n"
    "uniform sampler2D texture0;        \n"
    "uniform vec4 colDiffuse;           \n"
    "uniform float uvFlipV;             \n"
    "void main()                        \n"
    "{                                  \n"
    "    vec2 uv = vec2(fragTexCoord.x, mix(fragTexCoord.y, 1.0 - fragTexCoord.y, uvFlipV)); \n"
    "    vec4 texelColor = texture(texture0, uv);   \n"
    "    float diff = max(dot(normalize(vNormal), normalize(vec3(0.3, 0.85, 0.42))), 0.0); \n"
    "    float shade = 0.80 + 0.28*diff; \n"
    "    finalColor = texelColor*colDiffuse*fragColor;        \n"
    "    finalColor.rgb *= shade;         \n"
    "}                                  \n";

static Shader g_carShader = { 0 };
static bool  g_carShaderReady = false;
static int   g_uvFlipLoc = -1;
static float g_uvFlipValue = 0.0f;
static bool  g_uvFlipManual = false; /* F7 override activo hasta cambiar de coche */

static bool CarShaderReady(void) {
    if (g_carShaderReady) return true;
    g_carShader = LoadShaderFromMemory(kCarVS, kCarFS);
    if (g_carShader.id != 0) {
        g_uvFlipLoc = GetShaderLocation(g_carShader, "uvFlipV");
        SetShaderValue(g_carShader, g_uvFlipLoc, &g_uvFlipValue, SHADER_UNIFORM_FLOAT);
        g_carShaderReady = true;
        TraceLog(LOG_INFO, "Shader del coche listo (uvFlipV=%d)", (int)g_uvFlipValue);
    }
    return g_carShaderReady;
}

void ModelApplyCarShader(Model *m) {
    if (!CarShaderReady()) return;
    for (int i = 0; i < m->materialCount; i++) {
        Material *mat = &m->materials[i];
        if (mat->maps != NULL)
            mat->shader = g_carShader;
    }
}

bool ModelUvFlipActive(void) { return g_uvFlipValue > 0.5f; }

void ModelToggleUvFlipV(void) {
    if (!CarShaderReady()) return;
    g_uvFlipManual = true;
    g_uvFlipValue = (g_uvFlipValue > 0.5f) ? 0.0f : 1.0f;
    SetShaderValue(g_carShader, g_uvFlipLoc, &g_uvFlipValue, SHADER_UNIFORM_FLOAT);
    snprintf(g_status, sizeof(g_status), "uvFlipV = %d (F7)", (int)g_uvFlipValue);
    TraceLog(LOG_WARNING, "uvFlipV del coche alternado a %d", (int)g_uvFlipValue);
}

/* --- uvflip.txt: flag de flip V por coche (decision admin 2026-12-05) ----
   assets/cars/uvflip.txt, una linea "id=0|1" por coche (id = nombre del GLB
   sin extension). Lineas con # o vacias se ignoran; coche ausente o archivo
   ausente = 0 (sin flip, la convencion correcta segun TECNICAS 3). F7 sigue
   funcionando como override manual de diagnostico: al cambiar de coche
   vuelve el valor de la tabla. */
static int UvFlipParseFile(const char *path, const char *carId)
{
    FILE *f = fopen(path, "r");
    if (f == 0) return 0;
    char line[128];
    int flag = 0;
    while (fgets(line, sizeof(line), f) != NULL) {
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (*s == '#' || *s == '\n' || *s == '\0') continue;
        char *eq = strchr(s, '=');
        if (eq == 0) continue; /* linea sin '=': ignorada */
        *eq = '\0';
        int v = 0;
        if (sscanf(eq + 1, "%d", &v) != 1) continue; /* sin valor: ignorada */
        char *end = eq;
        while (end > s && (end[-1] == ' ' || end[-1] == '\t')) end--;
        *end = '\0';
        if (strncmp(s, carId, 64) == 0) {
            flag = (v != 0) ? 1 : 0;
            break;
        }
    }
    fclose(f);
    return flag;
}

static int UvFlipLookup(const char *glbPath)
{
    const char *base = GetFileName(glbPath);
    char id[64] = { 0 };
    snprintf(id, sizeof(id), "%s", base != 0 ? base : "");
    char *dot = strrchr(id, '.');
    if (dot != 0) *dot = '\0';
    return UvFlipParseFile("assets/cars/uvflip.txt", id);
}

static void ApplyUvFlipForSlot(const ModelSlot *slot)
{
    if (!CarShaderReady()) return;
    float v = g_uvFlipManual ? g_uvFlipValue
                             : (float)(slot != 0 ? slot->uvFlip : 0);
    if (v != g_uvFlipValue) {
        g_uvFlipValue = v;
        SetShaderValue(g_carShader, g_uvFlipLoc, &g_uvFlipValue,
                       SHADER_UNIFORM_FLOAT);
    }
}

static const char *g_modelPaths[MODEL_COUNT] = {
    "assets/cars/ae86.glb",
    "assets/cars/evo9.glb",
    "assets/cars/brz.glb",
    "assets/cars/s2000.glb",
    "assets/cars/e30m3.glb",
    "assets/cars/r32.glb",
    "assets/cars/rx7fd.glb",
    "assets/cars/sr_xz.glb",
    "assets/cars/sr_mo.glb",
    "assets/cars/sr_sz.glb",
    "assets/cars/sr_hr.glb",
    "assets/cars/sr_s8.glb",
    "assets/cars/sr_fn.glb",
    "assets/cars/sr_lk4.glb",
};

static const char *g_modelNames[MODEL_COUNT] = {
    "Toyota Levin AE86",
    "Mitsubishi Lancer Evo 9",
    "Subaru BRZ Varis",
    "Honda S2000",
    "BMW E30 M3",
    "Nissan Skyline R32",
    "Mazda RX-7 FD",
    "SR XZ",
    "SR MO",
    "SR SZ",
    "SR HR",
    "SR S8",
    "SR FN",
    "SR LK4",
};

#define PREF_COUNT 2
static const int g_prefs[PREF_COUNT] = { 0, 1 };

static const Color kTints[] = {
    { 255, 255, 255, 255 }, { 200, 30, 30, 255 },  { 230, 120, 20, 255 },
    { 235, 200, 40, 255 },  { 40, 160, 60, 255 },  { 60, 140, 220, 255 },
    { 90, 60, 200, 255 },   { 200, 60, 160, 255 }, { 40, 40, 48, 255 },
};
static const char *kTintNames[] = {
    "original", "rojo", "naranja", "amarillo", "verde",
    "azul", "violeta", "magenta", "negro",
};
#define TINT_COUNT ((int)(sizeof(kTints) / sizeof(kTints[0])))

static void ApplyTint(ModelSlot *slot, Color tint, const char *name) {
    for (int i = 0; i < slot->model.materialCount; i++) {
        Material *mat = &slot->model.materials[i];
        if (mat->maps != NULL && mat->maps[MATERIAL_MAP_ALBEDO].texture.id != 0)
            mat->maps[MATERIAL_MAP_ALBEDO].color = tint;
    }
    slot->tint = tint;
    snprintf(slot->tintName, sizeof(slot->tintName), "%s", name);
    snprintf(g_status, sizeof(g_status), "Tinte de carroceria: %s", name);
}

static int ModelTotalVerts(const Model *m) {
    int n = 0;
    const Mesh *ms = (const Mesh *)m->meshes;
    for (int i = 0; i < m->meshCount; i++) n += ms[i].vertexCount;
    return n;
}

static float ModelMaxDim(const Model *m) {
    BoundingBox bb = GetModelBoundingBox(*m);
    float dx = bb.max.x - bb.min.x;
    float dy = bb.max.y - bb.min.y;
    float dz = bb.max.z - bb.min.z;
    return fmaxf(dx, fmaxf(dy, dz));
}

static Model LoadModelAuto(const char *path);

static bool TryOneRel(const char *rel, Model *out)
{
    char exeDir[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exeDir, sizeof(exeDir) - 1);
    if (n > 0) {
        exeDir[n] = '\0';
        char *slash = strrchr(exeDir, '/');
        if (slash) *slash = '\0';
        char full[PATH_MAX + 64];
        snprintf(full, sizeof(full), "%s/%s", exeDir, rel);
        if (FileExists(full)) {
            *out = LoadModelAuto(full);
            if (out->meshCount > 0) {
                TraceLog(LOG_WARNING, "Modelo cargado: %s", full);
                return true;
            }
            TraceLog(LOG_WARNING, "Modelo ilegible (meshCount=0): %s", full);
        } else {
            TraceLog(LOG_WARNING, "Modelo no esta en: %s", full);
        }
        snprintf(full, sizeof(full), "%s/../%s", exeDir, rel);
        if (FileExists(full)) {
            *out = LoadModelAuto(full);
            if (out->meshCount > 0) {
                TraceLog(LOG_WARNING, "Modelo cargado: %s", full);
                return true;
            }
            TraceLog(LOG_WARNING, "Modelo ilegible (meshCount=0): %s", full);
        } else {
            TraceLog(LOG_WARNING, "Modelo no esta en: %s", full);
        }
    }
    if (FileExists(rel)) {
        *out = LoadModelAuto(rel);
        if (out->meshCount > 0) {
            TraceLog(LOG_WARNING, "Modelo cargado: %s", rel);
            return true;
        }
        TraceLog(LOG_WARNING, "Modelo ilegible (meshCount=0): %s", rel);
    } else {
        TraceLog(LOG_WARNING, "Modelo no esta en: %s (cwd)", rel);
    }
    return false;
}

static bool TryLoadModel(const char *rel, Model *out);

/* Carga de modelos con deteccion gzip (punto 0 de ALFA-PENDIENTES).
   La implementacion vive en tools/chars/vrm_loader.h (compartida con los
   harness de personajes): inflador propio acotado + CRC32/ISIZE, porque
   DecompressData() de raylib (sinfl) hace OOB ante streams truncados. */
static Model LoadModelAuto(const char *path)
{
    /* Plan A (backlog B3): los coches con datos VDrift nativos empaquetados
       en assets/cars/vd/<id>/ se cargan directo de los .joe (UV intactas,
       wrap REPEAT); el resto sigue por GLB. */
    Model m = { 0 };
    if (ModelVdTryLoad(path, &m)) return m;
    return VrmLoadModel(path);
}

bool ModelTryLoadRel(const char *rel, Model *out)
{
    return TryLoadModel(rel, out);
}

/* --- F0: ruedas independientes (giro + direccion visual) ----------------
   Los GLB traen los meshes wheel_* / brake_* como nodos propios y este
   raylib hornea la transformada del nodo en los vertices (no hay
   transforms por mesh). Deteccion geometrica: caja pequena, pegada a un
   costado y baja. Cada mesh de rueda se separa en un sub-Modelo de 1 mesh
   (comparte buffers y materiales con el padre) que se dibuja girando
   alrededor de su propio centro; en el cuerpo se saltan esos meshes.
   Los sub-Modelos NUNCA se pasan por UnloadModel (duplicaria frees). */

bool ModelSplitWheels(ModelSlot *slot)
{
    Model *m = &slot->model;
    slot->hasWheels = false;
    slot->wheelCount = 0;
    if (m->meshCount < 5) return false;

    BoundingBox bb = GetModelBoundingBox(*m);
    Vector3 half = { 0.5f * (bb.max.x - bb.min.x),
                     0.5f * (bb.max.y - bb.min.y),
                     0.5f * (bb.max.z - bb.min.z) };
    if (half.x <= 0.0f || half.y <= 0.0f || half.z <= 0.0f) return false;

    slot->wheelMask = (bool *)MemAlloc(m->meshCount * sizeof(bool));
    slot->wheelMaskCount = m->meshCount;
    for (int i = 0; i < m->meshCount; i++) slot->wheelMask[i] = false;

    for (int i = 0; i < m->meshCount; i++) {
        if (slot->wheelCount >= CAR_MAX_WHEEL_MESHES) break;
        BoundingBox wb = GetMeshBoundingBox(m->meshes[i]);
        float ex = wb.max.x - wb.min.x, ey = wb.max.y - wb.min.y;
        float ez = wb.max.z - wb.min.z;
        float cx = 0.5f * (wb.min.x + wb.max.x);
        float cy = 0.5f * (wb.min.y + wb.max.y);
        float cz = 0.5f * (wb.min.z + wb.max.z);
        if (ex > 0.65f * half.x || ez > 0.75f * half.z) continue;
        if (ey > 1.20f * half.y) continue;
        if (fabsf(cx) < 0.35f * half.x) continue;
        if (cy > 0.10f * half.y) continue;

        int k = slot->wheelCount++;
        Model *w = &slot->wheelM[k];
        memset(w, 0, sizeof(Model));
        w->meshCount = 1;
        w->meshes = (Mesh *)MemAlloc(sizeof(Mesh));
        w->meshes[0] = m->meshes[i];
        w->materialCount = m->materialCount;
        w->materials = m->materials;
        w->meshMaterial = (int *)MemAlloc(sizeof(int));
        w->meshMaterial[0] = m->meshMaterial[i];
        w->transform = MatrixIdentity();
        slot->wheelCtr[k] = (Vector3){ cx, cy, cz };
        slot->wheelFront[k] = (cz < 0.0f);
        slot->wheelMask[i] = true;
    }
    slot->hasWheels = (slot->wheelCount > 0);
    return slot->hasWheels;
}

void ModelDrawBody(const ModelSlot *slot, Vector3 offset, Color tint)
{
    if (slot == 0 || !slot->loaded) return;
    ApplyUvFlipForSlot(slot);
    const Model *m = &slot->model;
    rlPushMatrix();
    rlTranslatef(offset.x, offset.y, offset.z);
    for (int i = 0; i < m->meshCount; i++) {
        if (slot->wheelMask != NULL && i < slot->wheelMaskCount
            && slot->wheelMask[i]) continue;
        Material mat = m->materials[m->meshMaterial[i]];
        Color colDiffuse = mat.maps[MATERIAL_MAP_DIFFUSE].color;
        mat.maps[MATERIAL_MAP_DIFFUSE].color = tint;
        DrawMesh(m->meshes[i], mat, m->transform);
        mat.maps[MATERIAL_MAP_DIFFUSE].color = colDiffuse;
    }
    rlPopMatrix();
}


/* C5: luces emisivas del coche. Se llama DENTRO de la transformacion del
 * coche (igual que ModelDrawBody) desde DrawCarSlot de main.c:
 *   ModelDrawCarLights(s, car->brakeInput > 0.5f, car->reversing,
 *                      JaponIsNight());
 * Convencion: forward = -Z -> cola en +Z (bmax.z), faros en -Z (bmin.z). */
void ModelDrawCarLights(const ModelSlot *slot, bool braking, bool reversing,
                        bool headlights)
{
    if (slot == 0 || !slot->loaded || !slot->tuning.dimsValid) return;
    const Vector3 bmin = slot->tuning.bmin;
    const Vector3 bmax = slot->tuning.bmax;
    float halfX = 0.5f * (bmax.x - bmin.x);
    float hgt = bmax.y - bmin.y;
    float zr = bmax.z + 0.01f;
    float zf = bmin.z - 0.01f;
    float lx = 0.52f * halfX;
    float y = bmin.y + 0.70f * hgt;
    Color tail = reversing ? (Color) { 250, 250, 240, 255 }
                           : (braking ? (Color) { 255, 36, 26, 255 }
                                      : (Color) { 130, 22, 18, 255 });
    float lw = braking || reversing ? 0.30f : 0.26f;
    DrawCube((Vector3) { lx, y, zr }, lw, 0.10f, 0.04f, tail);
    DrawCube((Vector3) { -lx, y, zr }, lw, 0.10f, 0.04f, tail);
    if (headlights) {
        Color beam = { 255, 244, 200, 255 };
        DrawCube((Vector3) { lx, y, zf }, 0.26f, 0.09f, 0.04f, beam);
        DrawCube((Vector3) { -lx, y, zf }, 0.26f, 0.09f, 0.04f, beam);
    }
}

void ModelDrawWheels(ModelSlot *slot, Vector3 offset, float steerAngle, float spinAngle)
{
    if (!slot->loaded || !slot->hasWheels) return;
    ApplyUvFlipForSlot(slot);
    for (int k = 0; k < slot->wheelCount; k++) {
        Model *w = &slot->wheelM[k];
        Vector3 ctr = slot->wheelCtr[k];
        /* convencion raylib: Multiply(A,B) aplica A primero, luego B.
           Pivote en ctr: alejar del pivote -> girar -> volver. */
        Matrix t = MatrixTranslate(-ctr.x, -ctr.y, -ctr.z);
        t = MatrixMultiply(t, MatrixRotateX(spinAngle));
        if (slot->wheelFront[k] && fabsf(steerAngle) > 0.0001f)
            t = MatrixMultiply(t, MatrixRotateY(steerAngle));
        t = MatrixMultiply(t, MatrixTranslate(ctr.x, ctr.y, ctr.z));
        w->transform = t;
        DrawModel(*w, offset, 1.0f, WHITE);
    }
}

static bool TryLoadModel(const char *rel, Model *out)
{
    return TryOneRel(rel, out);
}

static bool LoadSlotModel(int i, ModelSlot *slot) {
    slot->attempted = true;
    slot->loaded = false;
    if (TryLoadModel(g_modelPaths[i], &slot->model)) {
        ModelApplyCarShader(&slot->model);
        slot->uvFlip = UvFlipLookup(g_modelPaths[i]);
        float dim = ModelMaxDim(&slot->model);
        slot->scale = (dim > 0.001f) ? 4.4f / dim : 1.5f;
        BoundingBox bb = GetModelBoundingBox(slot->model);
        slot->ox = -0.5f * (bb.min.x + bb.max.x);
        slot->oz = -0.5f * (bb.min.z + bb.max.z);
        slot->oy = -bb.min.y - 0.5f / slot->scale;
        snprintf(g_status, sizeof(g_status), "Modelo %d OK (%d mallas, %d verts, tam %.1fm, esc %.3f, uvFlipV=%d auto)",
                 i, slot->model.meshCount, ModelTotalVerts(&slot->model), dim, slot->scale,
                 slot->uvFlip);
        slot->loaded = true;
        if (slot->tint.r != 255 || slot->tint.g != 255 || slot->tint.b != 255)
            ApplyTint(slot, slot->tint, slot->tintName);
        else {
            int ti = SaveGetCarColor(g_modelPaths[i]);
            if (ti > 0 && ti < TINT_COUNT)
                ApplyTint(slot, kTints[ti], kTintNames[ti]);
        }
        TuningResetWheels(slot);
        ModelSplitWheels(slot);
        TuningRestore(slot, g_modelPaths[i]);
        VinylRestore(&slot->vinyl, &slot->model, g_modelPaths[i]);
        return true;
    }
    snprintf(g_status, sizeof(g_status), "no encontrado: %s", g_modelPaths[i]);
    TraceLog(LOG_WARNING, "NINGUNA ruta funciono para: %s", g_modelPaths[i]);
    return false;
}

void ModelInitSlots(ModelSlot *slots) {
    for (int i = 0; i < MODEL_COUNT; i++) {
        slots[i].scale     = 1.5f;
        slots[i].uvFlip    = 0;
        slots[i].yOffset   = 0.0f;
        slots[i].yawOffset = 0.0f;
        slots[i].tint      = WHITE;
        snprintf(slots[i].tintName, sizeof(slots[i].tintName), "original");
        VinylInit(&slots[i].vinyl);
        TuningInit(&slots[i].tuning);
    }
}

bool ModelLoadPreferred(ModelSlot *slots, int *curSlot) {
    for (int k = 0; k < PREF_COUNT; k++) {
        int i = g_prefs[k];
        if (LoadSlotModel(i, &slots[i])) {
            *curSlot = i;
            g_uvFlipManual = false;
            return true;
        }
    }
    return false;
}

void ModelCycle(ModelSlot *slots, int *curSlot) {
    int next = *curSlot;
    for (int k = 0; k <= MODEL_COUNT; k++) {
        next = next + 1;
        if (next >= MODEL_COUNT) next = -1;
        if (next < 0) { *curSlot = -1; return; }
        if (!slots[next].attempted)
            slots[next].loaded = LoadSlotModel(next, &slots[next]);
        if (slots[next].loaded) {
            *curSlot = next;
            g_uvFlipManual = false;
            return;
        }
    }
    *curSlot = -1;
}

void ModelCycleBack(ModelSlot *slots, int *curSlot) {
    int next = *curSlot;
    for (int k = 0; k <= MODEL_COUNT; k++) {
        next = next - 1;
        if (next < -1) next = MODEL_COUNT - 1;
        if (next < 0) { *curSlot = -1; return; }
        if (!slots[next].attempted)
            slots[next].loaded = LoadSlotModel(next, &slots[next]);
        if (slots[next].loaded) {
            *curSlot = next;
            g_uvFlipManual = false;
            return;
        }
    }
    *curSlot = -1;
}

const char *ModelPathOf(int i) {
    if (i < 0 || i >= MODEL_COUNT) return NULL;
    return g_modelPaths[i];
}

const char *ModelDisplayName(int i) {
    if (i < 0 || i >= MODEL_COUNT) return NULL;
    return g_modelNames[i];
}

void ModelCycleTint(ModelSlot *slots, int curSlot) {
    if (curSlot < 0 || !slots[curSlot].loaded) return;
    ModelSlot *s = &slots[curSlot];
    int idx = 0;
    for (int i = 0; i < TINT_COUNT; i++) {
        if (s->tint.r == kTints[i].r && s->tint.g == kTints[i].g
            && s->tint.b == kTints[i].b && s->tint.a == kTints[i].a) {
            idx = (i + 1) % TINT_COUNT;
            break;
        }
    }
    ApplyTint(s, kTints[idx], kTintNames[idx]);
    SaveSetCarColor(g_modelPaths[curSlot], idx);
}

void ModelHandleAdjust(ModelSlot *slots, int curSlot, float dt) {
    if (curSlot < 0 || !slots[curSlot].loaded) return;
    ModelSlot *s = &slots[curSlot];
    float mul = 1.0f + 1.5f * dt;
    if (IsKeyDown(KEY_PAGE_UP))   s->scale *= mul;
    if (IsKeyDown(KEY_PAGE_DOWN)) s->scale /= mul;
    if (IsKeyDown(KEY_HOME))      s->yOffset   -= 1.0f * dt;
    if (IsKeyDown(KEY_END))       s->yOffset   += 1.0f * dt;
    if (IsKeyDown(KEY_INSERT))    s->yawOffset -= 1.0f * dt;
    if (IsKeyDown(KEY_DELETE))    s->yawOffset += 1.0f * dt;
}

void ModelUnloadAll(ModelSlot *slots) {
    for (int i = 0; i < MODEL_COUNT; i++) {
        if (!slots[i].loaded) continue;
        TuningResetWheels(&slots[i]);
        for (int k = 0; k < slots[i].wheelCount; k++) {
            MemFree(slots[i].wheelM[k].meshes);
            MemFree(slots[i].wheelM[k].meshMaterial);
        }
        if (slots[i].wheelMask != NULL) {
            MemFree(slots[i].wheelMask);
            slots[i].wheelMask = NULL;
        }
        slots[i].wheelCount = 0;
        slots[i].hasWheels = false;
        VinylUnload(&slots[i].vinyl);
        TuningUnload(&slots[i].tuning);
        UnloadModel(slots[i].model);
    }
}
