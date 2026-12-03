#include "decor.h"

#include "model.h"
#include "track.h"
#include "raymath.h"
#include "rlgl.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define DECOR_MAX_INST   512
#define DECOR_MAX_MODELS 32
#define DECOR_MAX_KITS   8

typedef struct {
    Model model;
    bool  loaded;
    float cx, minY, cz;
    float nativeH;
    float targetH;
} DecorModel;

typedef struct {
    Vector3 pos;
    float   yaw;
    float   scale;
    int     model;
} DecorInst;

typedef struct {
    const char *rel;
    const char *kit;
    float targetH;
    bool  skyscraper;
} DecorDef;

static const DecorDef kCityDefs[] = {
    { "3d/city-commercial/low-detail-building-a.glb", "city", 11.0f, false },
    { "3d/city-commercial/low-detail-building-b.glb", "city", 9.0f,  false },
    { "3d/city-commercial/low-detail-building-c.glb", "city", 13.0f, false },
    { "3d/city-commercial/low-detail-building-d.glb", "city", 8.0f,  false },
    { "3d/city-commercial/low-detail-building-e.glb", "city", 12.0f, false },
    { "3d/city-commercial/low-detail-building-f.glb", "city", 10.0f, false },
    { "3d/city-commercial/low-detail-building-g.glb", "city", 14.0f, false },
    { "3d/city-commercial/low-detail-building-h.glb", "city", 9.0f,  false },
    { "3d/city-commercial/low-detail-building-i.glb", "city", 12.0f, false },
    { "3d/city-commercial/low-detail-building-j.glb", "city", 10.0f, false },
    { "3d/city-commercial/low-detail-building-k.glb", "city", 13.0f, false },
    { "3d/city-commercial/low-detail-building-l.glb", "city", 11.0f, false },
    { "3d/city-commercial/low-detail-building-m.glb", "city", 8.0f,  false },
    { "3d/city-commercial/low-detail-building-n.glb", "city", 10.0f, false },
    { "3d/city-commercial/low-detail-building-wide-a.glb", "city", 9.0f,  false },
    { "3d/city-commercial/low-detail-building-wide-b.glb", "city", 9.0f,  false },
    { "3d/city-commercial/building-skyscraper-a.glb", "city", 38.0f, true },
    { "3d/city-commercial/building-skyscraper-b.glb", "city", 30.0f, true },
    { "3d/city-commercial/building-skyscraper-c.glb", "city", 44.0f, true },
    { "3d/city-commercial/building-skyscraper-d.glb", "city", 34.0f, true },
    { "3d/city-commercial/building-skyscraper-e.glb", "city", 40.0f, true },
};

static const DecorDef kTreeDefs[] = {
    { "3d/nature/tree_default.glb",    "nature", 8.0f, false },
    { "3d/nature/tree_cone.glb",       "nature", 9.0f, false },
    { "3d/nature/tree_fat.glb",        "nature", 7.0f, false },
    { "3d/nature/tree_detailed.glb",   "nature", 9.0f, false },
    { "3d/nature/tree_default_dark.glb",  "nature", 8.0f, false },
    { "3d/nature/tree_cone_dark.glb",     "nature", 9.0f, false },
};

static DecorModel s_models[DECOR_MAX_MODELS];
static int s_modelN = 0;
static DecorInst s_inst[DECOR_MAX_INST];
static int s_instN = 0;
static int s_builtSerial = -1;
static int s_kitN = 0;
static char s_kitNames[DECOR_MAX_KITS][24];
static Texture2D s_kitTex[DECOR_MAX_KITS];
static char s_status[128] = "decor: sin iniciar";
static unsigned int s_rng = 0;

const char *DecorStatus(void) { return s_status; }

int DecorInstanceCount(void) { return s_instN; }

static float Rnd01(void)
{
    s_rng = s_rng * 1664525u + 1013904223u;
    return (float)(s_rng >> 8) / 16777216.0f;
}

static int KitIndexFor(const char *kit, Texture2D tex)
{
    for (int k = 0; k < s_kitN; k++) {
        if (strncmp(s_kitNames[k], kit, sizeof(s_kitNames[k]) - 1) == 0) return k;
    }
    if (s_kitN >= DECOR_MAX_KITS || tex.id <= 1) return -1;
    snprintf(s_kitNames[s_kitN], sizeof(s_kitNames[0]), "%s", kit);
    s_kitTex[s_kitN] = tex;
    return s_kitN++;
}

static void LoadDecorDefs(const DecorDef *defs, int defN)
{
    s_modelN = 0;
    for (int i = 0; i < defN && s_modelN < DECOR_MAX_MODELS; i++) {
        char rel[512];
        snprintf(rel, sizeof(rel), "assets/kenney/%s", defs[i].rel);
        DecorModel *dm = &s_models[s_modelN];
        dm->loaded = ModelTryLoadRel(rel, &dm->model);
        if (!dm->loaded) continue;

        BoundingBox bb = GetModelBoundingBox(dm->model);
        dm->cx = 0.5f * (bb.min.x + bb.max.x);
        dm->cz = 0.5f * (bb.min.z + bb.max.z);
        dm->minY = bb.min.y;
        dm->nativeH = bb.max.y - bb.min.y;
        if (dm->nativeH < 0.01f) dm->nativeH = 1.0f;
        dm->targetH = defs[i].targetH;

        Texture2D *tex = &dm->model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture;
        int kit = KitIndexFor(defs[i].kit, *tex);
        if (kit >= 0 && tex->id != s_kitTex[kit].id) {
            UnloadTexture(*tex);
            *tex = s_kitTex[kit];
        }
        s_modelN++;
    }
}

static void UnloadDecorModels(void)
{
    for (int i = 0; i < s_modelN; i++) {
        if (!s_models[i].loaded) continue;
        s_models[i].model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture.id = 0;
        UnloadModel(s_models[i].model);
        s_models[i].loaded = false;
    }
    for (int k = 0; k < s_kitN; k++) UnloadTexture(s_kitTex[k]);
    s_kitN = 0;
    s_modelN = 0;
}

void DecorBuild(void)
{
    int serial = TrackBuildSerial();
    if (serial == s_builtSerial) return;
    s_builtSerial = serial;
    s_instN = 0;
    UnloadDecorModels();
    if (TrackIsModelTrack()) return;

    const DecorDef *defs;
    int defN, lowN, step;
    float baseLat, latVar, skipP;
    bool city = (TrackCurrent() == 0 || TrackCurrent() == 2);

    if (city) {
        defs = kCityDefs;
        defN = (int)(sizeof(kCityDefs) / sizeof(kCityDefs[0]));
        lowN = defN;
        for (int i = 0; i < defN; i++) if (kCityDefs[i].skyscraper) lowN--;
        step = (TrackCurrent() == 2) ? 2 : 3;
        baseLat = 4.0f;
        latVar = 6.0f;
        skipP = (TrackCurrent() == 2) ? 0.05f : 0.10f;
    } else {
        defs = kTreeDefs;
        defN = (int)(sizeof(kTreeDefs) / sizeof(kTreeDefs[0]));
        lowN = defN;
        step = 4;
        baseLat = 2.0f;
        latVar = 3.5f;
        skipP = 0.35f;
    }

    LoadDecorDefs(defs, defN);
    if (s_modelN == 0) {
        snprintf(s_status, sizeof(s_status), "decor: Kenney no encontrado (assets/kenney)");
        TraceLog(LOG_WARNING, "DecorBuild: %s", s_status);
        return;
    }

    s_rng = 0xC0FFEEu ^ (0x9E3779B9u * (unsigned int)(TrackCurrent() + 1));
    int n = TrackSampleCount();
    float halfW = TrackHalfWidth();

    for (int i = 0; i < n && s_instN < DECOR_MAX_INST; i += step) {
        Vector3 p = TrackSamplePoint(i);
        Vector3 q = TrackSamplePoint((i + 1) % n);
        float dx = q.x - p.x, dz = q.z - p.z;
        float len = sqrtf(dx * dx + dz * dz);
        if (len < 1e-4f) continue;
        dx /= len;
        dz /= len;
        float px = -dz, pz = dx;
        float yaw = atan2f(dz, dx);

        for (int side = -1; side <= 1; side += 2) {
            if (s_instN >= DECOR_MAX_INST) break;
            if (Rnd01() < skipP) continue;

            int mi;
            if (lowN < defN && Rnd01() < 0.18f) {
                mi = lowN + (int)(Rnd01() * (float)(defN - lowN));
            } else {
                mi = (int)(Rnd01() * (float)lowN);
            }
            if (mi >= defN) mi = defN - 1;

            float lat = halfW + baseLat + Rnd01() * latVar;
            DecorModel *dm = &s_models[mi];
            DecorInst *di = &s_inst[s_instN];
            di->pos.x = p.x + px * (float)side * lat;
            di->pos.y = p.y;
            di->pos.z = p.z + pz * (float)side * lat;
            di->yaw = yaw + (Rnd01() - 0.5f) * 0.3f;
            di->scale = dm->targetH / dm->nativeH;
            di->model = mi;
            s_instN++;
        }
    }

    snprintf(s_status, sizeof(s_status), "decor: %d instancias, %d modelos", s_instN, s_modelN);
    TraceLog(LOG_WARNING, "DecorBuild: %s", s_status);
}

void DecorDraw(Vector3 camPos)
{
    DecorBuild();
    if (s_instN <= 0) return;

    float cull2 = (TrackCurrent() == 1) ? 240.0f * 240.0f : 320.0f * 320.0f;

    for (int i = 0; i < s_instN; i++) {
        DecorInst *di = &s_inst[i];
        float ddx = di->pos.x - camPos.x, ddz = di->pos.z - camPos.z;
        if (ddx * ddx + ddz * ddz > cull2) continue;

        DecorModel *dm = &s_models[di->model];
        if (!dm->loaded) continue;

        rlPushMatrix();
        rlTranslatef(di->pos.x, di->pos.y, di->pos.z);
        rlRotatef(di->yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
        rlScalef(di->scale, di->scale, di->scale);
        DrawModel(dm->model, (Vector3){ -dm->cx, -dm->minY, -dm->cz }, 1.0f, WHITE);
        rlPopMatrix();
    }
}

void DecorUnload(void)
{
    s_instN = 0;
    s_builtSerial = -1;
    UnloadDecorModels();
    snprintf(s_status, sizeof(s_status), "decor: descargado");
}
