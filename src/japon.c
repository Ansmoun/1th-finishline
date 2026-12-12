#define _POSIX_C_SOURCE 200809L
#include "japon.h"
#include "parts.h"
#include "rlgl.h"
#include "raymath.h"
#include "model.h"
#include "../assets/mundo_japon/japon_meta.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define JPN_CHUNK_SIZE 256.0f
#define JPN_STEP JPN_HM_PX
#define JPN_DIM 33
#define JPN_WALL_LIMIT (JPN_ROAD_HALF + JPN_WALL_MARGIN)
#define JPN_RIBBON_LIFT 0.08f
#define JPN_HASH_CELL 32.0f
#define JPN_PLAZA_COS_GATE 0.57f
#define JPN_SLOT_N (JPN_CHUNK_N * JPN_CHUNK_N)

#define JPN_ASSET_DIR "assets/mundo_japon/"

static const char *JPN_BLD_FS =
    "#version 330                       \n"
    "in vec2 fragTexCoord;              \n"
    "in vec4 fragColor;                 \n"
    "out vec4 finalColor;               \n"
    "uniform sampler2D texture0;        \n"
    "uniform vec4 colDiffuse;           \n"
    "uniform float uNight;              \n"
    "void main()                        \n"
    "{                                  \n"
    "    vec4 texelColor = texture(texture0, fragTexCoord); \n"
    "    finalColor = texelColor*colDiffuse*fragColor; \n"
    "    if (fragColor.a > 0.990 && fragColor.a < 0.9999) { \n"
    "        finalColor.rgb += vec3(1.0, 0.78, 0.45) * uNight; \n"
    "    }                                \n"
    "}                                  \n";

static const char *JPN_CUTOUT_FS =
    "#version 330                       \n"
    "in vec2 fragTexCoord;              \n"
    "in vec4 fragColor;                 \n"
    "out vec4 finalColor;               \n"
    "uniform sampler2D texture0;        \n"
    "uniform vec4 colDiffuse;           \n"
    "void main()                        \n"
    "{                                  \n"
    "    vec4 texelColor = texture(texture0, fragTexCoord); \n"
    "    if (texelColor.a < 0.5) discard; \n"
    "    finalColor = texelColor*colDiffuse*fragColor; \n"
    "}                                  \n";

typedef struct {
    float x, z, y;
    float yaw;
    int kind;
    int dir;
} SignDef;

typedef struct {
    float x, z, y;
    float yaw;  /* solo kind 6 (paso de cebra): orientacion de la via */
    int kind;   /* 0 = farola, 1 = tienda/kiosco, 2 = basura, 3 = aviso,
                 * 4 = marquesina de bus, 5 = semaforo, 6 = paso de cebra */
    int var;
} FurnDef;

/* M10: semaforos urbanos. El poste/caja van horneados en el chunk; las
 * lamparas son dinamicas (ciclo rojo/amarillo/verde) en s_signals */
typedef struct {
    float x, y, z;
    float yaw;
    int dir;
} SignalDef;

#define JPN_SIGNAL_MAX 32
static SignalDef s_signals[JPN_SIGNAL_MAX];
static int s_signalN = 0;

/* fase del semaforo para un sentido: 0 = rojo, 1 = amarillo, 2 = verde.
 * Ciclo de 16 s con fases complementarias por sentido (dir +1 / -1) */
int JaponSignalPhase(float t, int dir)
{
    float ph = fmodf(t, 16.0f);
    if (ph < 0.0f) ph += 16.0f;
    if (dir >= 0) {
        if (ph < 7.0f) return 2;
        if (ph < 8.5f) return 1;
        return 0;
    }
    if (ph < 8.5f) return 0;
    if (ph < 15.0f) return 2;
    return 1;
}

int JaponSignalCount(void)
{
    return s_signalN;
}

typedef struct {
    float *verts;
    float *uvs;
    unsigned char *colors;
    unsigned short *indices;
    int vCount, iCount, vCap, iCap;
} MeshBuilder;

typedef struct {
    float base;
    float h;
    int n;
    float *poly;
    float cx, cz, rad;
} BldDef;

/* alpha de vertice con marcador: 0 = 255 opaco; 254 = ventana (glow de noche,
 * ver JPN_BLD_FS). MB_VertUV lo consume y lo restaura el emisor */
static int s_mbAlpha = 0;
/* P22b: budget de cajas de servicio en techos por chunk (AC/tanque) */
static int s_roofBoxBudget = 0;
/* P22a: atlas de fachadas de los chunks de edificios */
static Texture2D s_bldTex;
static bool s_bldTexLoaded = false;
static int s_winBudget = 0;

static unsigned short *s_hm = NULL;
static bool s_dataLoaded = false;

/* ---- capa multi-tile (T1): grilla regular de tiles con apron de 1 nodo,
 * LRU de slots residentes y overview global de fallback. El formato lo
 * escribe tools/mundo_japon/build_japon.py:write_tiles/write_overview.
 * Convencion de nodos COMPARTIDA con el pipeline: el nodo real (i,j) de un
 * tile esta en mundo (x0+(i+0.5)*px, z0+(j+0.5)*px) y en el archivo en
 * (i+1,j+1) por el apron; el apron duplica el nodo del vecino que cae fuera
 * (x0-px/2 y x0+dim*px+px/2) para que el stencil de 4 nodos nunca cruce tile.
 * Cuantizacion GLOBAL hmin/hmax: los tiles son intercambiables. ---- */
#define JPN_TILE_APRON 1
#define JPN_TILE_SLOTS 8

typedef struct {
    int tx, tz;
    float x0, z0;
    float hmin, hmax;
    int dim;
    int slot;
} JpnTileDef;

typedef struct {
    int defIdx;
    unsigned short *full;
    unsigned short *mip1;
    unsigned short *mip2;
    int m1Side, m2Side;
    long long lastUse;
} JpnTileSlot;

static JpnTileDef *s_tiles = NULL;
static int s_tileN = 0;
static int s_tileGridN = 0;
static float s_worldX0 = 0.0f, s_worldZ0 = 0.0f, s_worldSize = 0.0f;
static float s_tileSize = 0.0f;
static unsigned short *s_overview = NULL;
static int s_ovDim = 0;
static float s_ovPx = 64.0f;
static float s_wHmin = 0.0f, s_wHmax = 1.0f;
static JpnTileSlot s_tileSlots[JPN_TILE_SLOTS];
static long long s_hmClock = 0;
static bool s_multi = false;
static char s_worldDir[192] = {0};

static double s_perfHmMs = 0.0;
static double s_perfBuildMs = 0.0;
static double s_perfTilesMs = 0.0;
static double s_perfDrawMs = 0.0;
static char s_perfBuf[128] = {0};

static float *s_fine = NULL;
static int s_fineNs = 0, s_fineNt = 0;
static float s_fineDs = 4.0f, s_fineT0 = -96.0f, s_fineDt = 4.0f, s_fineScale = 0.01f;
static float s_fineMinX = 0.0f, s_fineMaxX = 0.0f, s_fineMinZ = 0.0f, s_fineMaxZ = 0.0f;
static bool s_fineChunk[JPN_SLOT_N];
static bool s_fineOn = false;

static double PerfMsSince(double t0)
{
    return (GetTime() - t0) * 1000.0;
}

static Vector2 *s_routeP = NULL;
static float *s_routeY = NULL;
static float *s_routeS = NULL;
static unsigned char *s_routeWall = NULL;
static float *s_routeHalfL = NULL;
static float *s_routeHalfR = NULL;
static unsigned char *s_routeFlags = NULL;
static int s_secRoadN = 0;
static int s_secN = 0;
static int *s_secRoadStart = NULL;
static float *s_secHalf = NULL;
static Vector2 *s_secP = NULL;
static unsigned char *s_secMask = NULL;
static int s_secHashStart[JPN_HASH_DIM * JPN_HASH_DIM + 1];
static int *s_secHashItems = NULL;
static int s_routeN = 0;
static float s_routeLen = 0.0f;

static void QaFlagsInit(void); /* Hito 3: hooks JPN_NO_BUSH3D/JPN_NO_RAILS */

static int s_hashStart[JPN_HASH_DIM * JPN_HASH_DIM + 1];
static int *s_hashItems = NULL;
static int s_hashItemCount = 0;

static BldDef *s_blds = NULL;
static int s_bldN = 0;

static SignDef *s_signs = NULL;
static int s_signN = 0;
static int *s_signChunkStart = NULL;
static int *s_signChunkItems = NULL;
static FurnDef *s_furn = NULL;
static int s_furnN = 0;
static int *s_furnChunkStart = NULL;
static int *s_furnChunkItems = NULL;
static Model s_furnC[JPN_SLOT_N];

static Model s_chunks[JPN_SLOT_N];
static Model s_chunksMid[JPN_SLOT_N];
static Model s_chunksFar[JPN_SLOT_N];
static Model s_decor[JPN_SLOT_N];
/* B2/#21: arboles 3D low-poly (Quaternius CC0, assets/decor/nature) en el
 * campo cercano; el far sigue siendo billboard. Posicion DATA-DRIVEN:
 * altitud + pendiente + distancia a via + clusters de ruido (bosques). */
#define JPN_TREE3D_MODELS 14
#define JPN_TREE3D_PER_CHUNK 6
typedef struct {
    float x, y, z;
    float scale;
    float yaw;
    unsigned char model;
} Tree3DInst;
static Model s_tree3d[JPN_TREE3D_MODELS];
static Color s_tree3dBase[JPN_TREE3D_MODELS];
static float s_tree3dScale[JPN_TREE3D_MODELS];
static bool s_tree3dLoaded = false;
static Tree3DInst s_trees3d[JPN_SLOT_N][JPN_TREE3D_PER_CHUNK];
static unsigned char s_tree3dN[JPN_SLOT_N];
static int s_tree3dTotal = 0;
/* M9: arbustos y rocas near-field (mismo pipeline que los arboles B2);
 * modelos con licencia ya en assets/decor/nature */
#define JPN_BUSH3D_MODELS 11
#define JPN_BUSH3D_PER_CHUNK 10
static Model s_bush3d[JPN_BUSH3D_MODELS];
static Color s_bush3dBase[JPN_BUSH3D_MODELS];
static float s_bush3dScale[JPN_BUSH3D_MODELS];
static bool s_bush3dLoaded = false;
static Tree3DInst s_bushes3d[JPN_SLOT_N][JPN_BUSH3D_PER_CHUNK];
static unsigned char s_bush3dN[JPN_SLOT_N];
static int s_bush3dTotal = 0;
/* M9: vallas rurales (panel Kenney CC0 a lo largo de la ruta en region
 * rural, tramos contiguos con descansos; solo visual, fuera del lecho) */
#define JPN_FENCE3D_PER_CHUNK 64
static Model s_fence3d;
static Color s_fence3dBase;
static float s_fence3dScale;
static bool s_fence3dLoaded = false;
static Tree3DInst s_fences3d[JPN_SLOT_N][JPN_FENCE3D_PER_CHUNK];
static unsigned char s_fence3dN[JPN_SLOT_N];
static int s_fence3dTotal = 0;
/* M9: campos de hierba en el valle rural (manchas con campo de ruido
 * propio, rejilla de 8 m; usa el modelo Grass del pipeline de arbustos) */
#define JPN_FIELD3D_PER_CHUNK 36
static Tree3DInst s_fields3d[JPN_SLOT_N][JPN_FIELD3D_PER_CHUNK];
static unsigned char s_field3dN[JPN_SLOT_N];
static int s_field3dTotal = 0;
static bool s_chunkBuilt[JPN_SLOT_N];
static bool s_chunkMidBuilt[JPN_SLOT_N];
static bool s_chunkFarBuilt[JPN_SLOT_N];
static bool s_extrasBuilt[JPN_SLOT_N];
static Model s_ribbonC[JPN_SLOT_N];
static Model s_railsC[JPN_SLOT_N];
static Model s_secRailsC[JPN_SLOT_N];
static Model s_bldsC[JPN_SLOT_N];
static Model s_curbsC[JPN_SLOT_N];
static Model s_signsC[JPN_SLOT_N];
static Model s_earthC[JPN_SLOT_N];
static Model s_chevC[JPN_SLOT_N];
static Model s_hairC[JPN_SLOT_N];
static float s_chunkMinY[JPN_SLOT_N];
static float s_chunkMaxY[JPN_SLOT_N];
static float s_chunkBakeX[JPN_SLOT_N];
static float s_chunkBakeZ[JPN_SLOT_N];
static int *s_bldChunkStart = NULL;
static int *s_bldChunkItems = NULL;
static float s_drawDist = 1200.0f;
static float s_fogDist = 750.0f;
static float s_frustum[6][4];
static float s_plazaY = 0.0f;
static Texture2D s_groundTex;
static bool s_groundTexLoaded = false;
static Texture2D s_groundTownTex;
static bool s_groundTownLoaded = false;
static Texture2D s_roadTex;
static bool s_roadTexLoaded = false;
static Texture2D s_wallTex;
static bool s_wallTexLoaded = false;
static Texture2D s_treeTex;
static bool s_treeTexLoaded = false;
static Texture2D s_vegTex;
static bool s_vegTexLoaded = false;
static Texture2D s_signTex;
static bool s_signTexLoaded = false;
static Shader s_cutout;
static bool s_cutoutLoaded = false;
static Shader s_bldShader;
static bool s_bldShaderLoaded = false;
static int s_bldNightLoc = -1;

/* ---- ciclo dia/noche (M5): la identidad del juego es nocturna. La paleta
 * (cielo, luz ambiental, factor noche) es funcion de la hora; la niebla va
 * horneada en vertex color con el cielo del momento, asi que un cambio de
 * hora bumpa s_envVersion y los chunks se rebakean con el presupuesto de 2
 * por frame (mismo camino que el rebake por movimiento del listener). */
/* 20.5h = anochecer casi cerrado (nightF ~0.9): con la hora fija el juego
 * entero leia como noche perpetua con LOD nocturno — veredicto del admin
 * "mundo muerto / no hay niebla / la iluminacion no se percibe" (#20).
 * C5: partida corta siempre de dia con salida 15h. Salida 17.5h (tarde
 * dorada, nightF ~0.23): el tono calido se percibe desde el arranque y con
 * el reloj a 12x una corrida de 10-15 min atraviesa dorado -> anochecer ->
 * noche (19.5h nf 0.80, 21h nf 1.0) sin empezar de noche. */
static float s_timeOfDay = 17.5f;
/* el reloj del mundo AVANZA solo (1 h de juego cada 5 min reales, 12x):
 * estaba congelado porque nadie llamaba JaponAdvanceTime en partida y el
 * admin leia "siempre es de dia" (C5). Con 17.5h de salida, una corrida de
 * 10-15 min atraviesa tarde dorada -> anochecer -> noche: progresion
 * perceptible sin empezar de noche (veredicto "noche perpetua" #20).
 * La carrera rapida puede congelarlo con JaponSetClockAuto(false) o fijar
 * hora con JaponSetTimeOfDay (API en include/japon.h). */
static bool s_clockAuto = true;
static unsigned int s_envVersion = 1u;
static unsigned int s_chunkEnvVer[JPN_SLOT_N];

static Vector3 s_start;
static float s_startYaw;
static float s_sectionFrac = -1.0f;
static float s_progressHint;
static Vector3 s_listener;
static float s_listenerSpd = 0.0f;

static float HmDecode(unsigned short v)
{
    return JPN_HMIN + ((float)v / 65535.0f) * (JPN_HMAX - JPN_HMIN);
}

static float HmNode(int ix, int iz)
{
    if (ix < 0) ix = 0;
    if (iz < 0) iz = 0;
    if (ix > JPN_HM_DIM - 1) ix = JPN_HM_DIM - 1;
    if (iz > JPN_HM_DIM - 1) iz = JPN_HM_DIM - 1;
    return HmDecode(s_hm[iz * JPN_HM_DIM + ix]);
}

static float JapHeightRaw(float x, float z);
static float JapHeightBase(float x, float z);
static float JapRoadDelta(float x, float z);
static float JapFineDelta(float x, float z);
static float JapHeightMulti(float x, float z);
static float WOverviewHeight(float x, float z);

static float JapHeightRaw(float x, float z)
{
    float h = JapHeightBase(x, z);
    if (s_fineOn) h += JapFineDelta(x, z);
    h += JapRoadDelta(x, z);
    return h;
}

static float JapHeightBase(float x, float z)
{
    if (!s_dataLoaded && !s_multi) return 0.0f;
    if (s_multi) return JapHeightMulti(x, z);
    float fx = (x - JPN_WIN_X0) / JPN_HM_PX - 0.5f;
    float fz = (z - JPN_WIN_Z0) / JPN_HM_PX - 0.5f;
    if (fx < 0.0f) fx = 0.0f;
    if (fz < 0.0f) fz = 0.0f;
    if (fx > JPN_HM_DIM - 1.001f) fx = JPN_HM_DIM - 1.001f;
    if (fz > JPN_HM_DIM - 1.001f) fz = JPN_HM_DIM - 1.001f;
    int ix = (int)fx;
    int iz = (int)fz;
    float tx = fx - ix;
    float tz = fz - iz;
    float h00 = HmNode(ix, iz);
    float h10 = HmNode(ix + 1, iz);
    float h01 = HmNode(ix, iz + 1);
    float h11 = HmNode(ix + 1, iz + 1);
    if (tx + tz <= 1.0f) {
        return h00 + (h10 - h00) * tx + (h01 - h00) * tz;
    }
    return h11 + (h01 - h11) * (1.0f - tx) + (h10 - h11) * (1.0f - tz);
}

/* ---- multi-tile: implementacion ---- */

static float WDecode(const JpnTileDef *t, unsigned short v)
{
    return t->hmin + ((float)v / 65535.0f) * (t->hmax - t->hmin);
}

static float WNode(const unsigned short *arr, int side, int ix, int iz,
                   const JpnTileDef *t)
{
    if (ix < 0) ix = 0;
    if (iz < 0) iz = 0;
    if (ix > side - 1) ix = side - 1;
    if (iz > side - 1) iz = side - 1;
    return WDecode(t, arr[iz * side + ix]);
}

static unsigned short *WDownsample(const unsigned short *src, int side)
{
    int ds = side / 2;
    unsigned short *out = (unsigned short *)malloc(sizeof(unsigned short) * (size_t)(ds * ds));
    if (!out) return NULL;
    for (int z = 0; z < ds; z++) {
        for (int x = 0; x < ds; x++) {
            unsigned int acc = (unsigned int)src[(z * 2) * side + x * 2]
                             + src[(z * 2) * side + x * 2 + 1]
                             + src[(z * 2 + 1) * side + x * 2]
                             + src[(z * 2 + 1) * side + x * 2 + 1];
            out[z * ds + x] = (unsigned short)(acc / 4u);
        }
    }
    return out;
}

static int WTileIdx(float x, float z)
{
    int tx = (int)((x - s_worldX0) / s_tileSize);
    int tz = (int)((z - s_worldZ0) / s_tileSize);
    if (tx < 0) tx = 0;
    if (tz < 0) tz = 0;
    if (tx >= s_tileGridN) tx = s_tileGridN - 1;
    if (tz >= s_tileGridN) tz = s_tileGridN - 1;
    return tz * s_tileGridN + tx;
}

static int WLoadTile(int defIdx)
{
    JpnTileDef *t = &s_tiles[defIdx];
    if (t->slot >= 0) {
        s_tileSlots[t->slot].lastUse = ++s_hmClock;
        return t->slot;
    }
    int victim = 0;
    for (int k = 1; k < JPN_TILE_SLOTS; k++) {
        if (s_tileSlots[k].lastUse < s_tileSlots[victim].lastUse) victim = k;
    }
    JpnTileSlot *s = &s_tileSlots[victim];
    if (s->full) {
        s_tiles[s->defIdx].slot = -1;
        free(s->full);
        free(s->mip1);
        free(s->mip2);
        s->full = s->mip1 = s->mip2 = NULL;
    }
    int side = t->dim + 2 * JPN_TILE_APRON;
    unsigned short *full = (unsigned short *)malloc(sizeof(unsigned short) * (size_t)side * side);
    if (!full) return -1;
    char path[256];
    snprintf(path, sizeof(path), "%s/tiles/tile_%d_%d.u16", s_worldDir, t->tx, t->tz);
    FILE *f = fopen(path, "rb");
    if (!f || fread(full, sizeof(unsigned short), (size_t)side * side, f) != (size_t)side * side) {
        if (f) fclose(f);
        free(full);
        return -1;
    }
    fclose(f);
    s->full = full;
    int dim = t->dim;
    unsigned short *inner = (unsigned short *)malloc(sizeof(unsigned short) * (size_t)dim * dim);
    if (inner) {
        for (int z = 0; z < dim; z++) {
            for (int x = 0; x < dim; x++) {
                inner[z * dim + x] = full[(z + JPN_TILE_APRON) * side + (x + JPN_TILE_APRON)];
            }
        }
        s->m1Side = dim / 2;
        s->mip1 = WDownsample(inner, dim);
        s->m2Side = s->m1Side / 2;
        s->mip2 = (s->mip1 && s->m2Side >= 1) ? WDownsample(s->mip1, s->m1Side) : NULL;
        free(inner);
    }
    s->defIdx = defIdx;
    s->lastUse = ++s_hmClock;
    t->slot = victim;
    return victim;
}

void JaponEnsureTiles(float x, float z, float radius)
{
    if (!s_multi) return;
    double t0 = GetTime();
    int r = (int)(radius / s_tileSize) + 1;
    int ctx = (int)((x - s_worldX0) / s_tileSize);
    int ctz = (int)((z - s_worldZ0) / s_tileSize);
    if (ctx < 0) ctx = 0;
    if (ctz < 0) ctz = 0;
    if (ctx >= s_tileGridN) ctx = s_tileGridN - 1;
    if (ctz >= s_tileGridN) ctz = s_tileGridN - 1;
    float r2 = radius * radius;
    for (int tz = ctz - r; tz <= ctz + r; tz++) {
        for (int tx = ctx - r; tx <= ctx + r; tx++) {
            if (tx < 0 || tz < 0 || tx >= s_tileGridN || tz >= s_tileGridN) continue;
            float ccx = s_worldX0 + ((float)tx + 0.5f) * s_tileSize;
            float ccz = s_worldZ0 + ((float)tz + 0.5f) * s_tileSize;
            float dx = ccx - x, dz = ccz - z;
            if (radius > 0.0f && dx * dx + dz * dz > r2) continue;
            WLoadTile(tz * s_tileGridN + tx);
        }
    }
    s_perfTilesMs += PerfMsSince(t0);
}

static float WOverviewHeight(float x, float z)
{
    JpnTileDef ov;
    ov.hmin = s_wHmin;
    ov.hmax = s_wHmax;
    float fx = (x - s_worldX0) / s_ovPx - 0.5f;
    float fz = (z - s_worldZ0) / s_ovPx - 0.5f;
    if (fx < 0.0f) fx = 0.0f;
    if (fz < 0.0f) fz = 0.0f;
    if (fx > (float)s_ovDim - 1.001f) fx = (float)s_ovDim - 1.001f;
    if (fz > (float)s_ovDim - 1.001f) fz = (float)s_ovDim - 1.001f;
    int ix = (int)fx, iz = (int)fz;
    float tx = fx - ix, tz = fz - iz;
    float h00 = WDecode(&ov, s_overview[iz * s_ovDim + ix]);
    float h10 = WDecode(&ov, s_overview[iz * s_ovDim + ix + 1]);
    float h01 = WDecode(&ov, s_overview[(iz + 1) * s_ovDim + ix]);
    float h11 = WDecode(&ov, s_overview[(iz + 1) * s_ovDim + ix + 1]);
    if (tx + tz <= 1.0f) return h00 + (h10 - h00) * tx + (h01 - h00) * tz;
    return h11 + (h01 - h11) * (1.0f - tx) + (h10 - h11) * (1.0f - tz);
}

static float WHeightResident(int slot, float x, float z)
{
    const JpnTileDef *t = &s_tiles[s_tileSlots[slot].defIdx];
    int side = t->dim + 2 * JPN_TILE_APRON;
    float fx = (x - t->x0) / JPN_HM_PX + 0.5f;
    float fz = (z - t->z0) / JPN_HM_PX + 0.5f;
    if (fx < 0.0f) fx = 0.0f;
    if (fz < 0.0f) fz = 0.0f;
    if (fx > (float)(side - 1) - 0.001f) fx = (float)(side - 1) - 0.001f;
    if (fz > (float)(side - 1) - 0.001f) fz = (float)(side - 1) - 0.001f;
    int ix = (int)fx, iz = (int)fz;
    float tx = fx - ix, tz = fz - iz;
    const unsigned short *arr = s_tileSlots[slot].full;
    float h00 = WNode(arr, side, ix, iz, t);
    float h10 = WNode(arr, side, ix + 1, iz, t);
    float h01 = WNode(arr, side, ix, iz + 1, t);
    float h11 = WNode(arr, side, ix + 1, iz + 1, t);
    if (tx + tz <= 1.0f) return h00 + (h10 - h00) * tx + (h01 - h00) * tz;
    return h11 + (h01 - h11) * (1.0f - tx) + (h10 - h11) * (1.0f - tz);
}

static float JapHeightMulti(float x, float z)
{
    int defIdx = WTileIdx(x, z);
    int slot = WLoadTile(defIdx);
    if (slot >= 0) return WHeightResident(slot, x, z);
    return WOverviewHeight(x, z);
}

float JaponHeightFar(float x, float z)
{
    if (!s_multi || !s_overview) return JapHeightRaw(x, z);
    int defIdx = WTileIdx(x, z);
    const JpnTileDef *t = &s_tiles[defIdx];
    if (t->slot >= 0 && s_tileSlots[t->slot].mip2) {
        int side = s_tileSlots[t->slot].m2Side;
        float fx = (x - t->x0) / (JPN_HM_PX * 4.0f) - 0.5f;
        float fz = (z - t->z0) / (JPN_HM_PX * 4.0f) - 0.5f;
        if (fx < 0.0f) fx = 0.0f;
        if (fz < 0.0f) fz = 0.0f;
        if (fx > (float)(side - 1) - 0.001f) fx = (float)(side - 1) - 0.001f;
        if (fz > (float)(side - 1) - 0.001f) fz = (float)(side - 1) - 0.001f;
        int ix = (int)fx, iz = (int)fz;
        float tx = fx - ix, tz = fz - iz;
        const unsigned short *m2 = s_tileSlots[t->slot].mip2;
        float h00 = WNode(m2, side, ix, iz, t);
        float h10 = WNode(m2, side, ix + 1, iz, t);
        float h01 = WNode(m2, side, ix, iz + 1, t);
        float h11 = WNode(m2, side, ix + 1, iz + 1, t);
        if (tx + tz <= 1.0f) return h00 + (h10 - h00) * tx + (h01 - h00) * tz;
        return h11 + (h01 - h11) * (1.0f - tx) + (h10 - h11) * (1.0f - tz);
    }
    return WOverviewHeight(x, z);
}

int JaponWorldTileCount(void)
{
    return s_tileN;
}

int JaponWorldResidentCount(void)
{
    int n = 0;
    for (int k = 0; k < JPN_TILE_SLOTS; k++) {
        if (s_tileSlots[k].full) n++;
    }
    return n;
}

bool JaponLoadWorld(const char *dir)
{
    snprintf(s_worldDir, sizeof(s_worldDir), "%s", dir);
    char path[256];
    snprintf(path, sizeof(path), "%s/tiles.bin", dir);
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    unsigned int hdr[5];
    if (fread(hdr, 4, 5, f) != 5 || hdr[0] == 0 || hdr[0] > 4096u) {
        fclose(f);
        return false;
    }
    s_tileN = (int)hdr[0];
    s_tileSize = (float)hdr[1];
    int tdim = (int)hdr[2];
    s_ovPx = (float)hdr[3];
    s_ovDim = (int)hdr[4];
    s_tiles = (JpnTileDef *)calloc((size_t)s_tileN, sizeof(JpnTileDef));
    if (!s_tiles) {
        fclose(f);
        return false;
    }
    int maxTx = 0, maxTz = 0;
    for (int i = 0; i < s_tileN; i++) {
        int rec[2];
        float orig[2];
        if (fread(rec, 4, 2, f) != 2 || fread(orig, 4, 2, f) != 2) {
            fclose(f);
            return false;
        }
        s_tiles[i].tx = rec[0];
        s_tiles[i].tz = rec[1];
        s_tiles[i].x0 = orig[0];
        s_tiles[i].z0 = orig[1];
        s_tiles[i].dim = tdim;
        s_tiles[i].slot = -1;
        if (rec[0] > maxTx) maxTx = rec[0];
        if (rec[1] > maxTz) maxTz = rec[1];
    }
    float orig[4];
    if (fread(orig, 4, 4, f) != 4) {
        fclose(f);
        return false;
    }
    fclose(f);
    s_worldX0 = orig[0];
    s_worldZ0 = orig[1];
    s_wHmin = orig[2];
    s_wHmax = orig[3];
    for (int i = 0; i < s_tileN; i++) {
        s_tiles[i].hmin = s_wHmin;
        s_tiles[i].hmax = s_wHmax;
    }
    s_tileGridN = (maxTx > maxTz ? maxTx : maxTz) + 1;
    if (s_tileN != s_tileGridN * s_tileGridN) {
        free(s_tiles);
        s_tiles = NULL;
        return false;
    }
    s_worldSize = s_tileSize * (float)s_tileGridN;
    snprintf(path, sizeof(path), "%s/overview.u16", dir);
    f = fopen(path, "rb");
    if (!f || (size_t)s_ovDim * s_ovDim > 1u << 26) {
        if (f) fclose(f);
        return false;
    }
    s_overview = (unsigned short *)malloc(sizeof(unsigned short) * (size_t)s_ovDim * s_ovDim);
    if (!s_overview || fread(s_overview, sizeof(unsigned short),
                             (size_t)s_ovDim * s_ovDim, f) != (size_t)s_ovDim * s_ovDim) {
        fclose(f);
        free(s_overview);
        s_overview = NULL;
        return false;
    }
    fclose(f);
    for (int k = 0; k < JPN_TILE_SLOTS; k++) {
        s_tileSlots[k].defIdx = -1;
        s_tileSlots[k].full = NULL;
        s_tileSlots[k].mip1 = NULL;
        s_tileSlots[k].mip2 = NULL;
        s_tileSlots[k].lastUse = 0;
    }
    s_hmClock = 0;
    s_multi = true;
    return true;
}

void JaponWorldUnload(void)
{
    if (!s_multi) return;
    for (int k = 0; k < JPN_TILE_SLOTS; k++) {
        free(s_tileSlots[k].full);
        free(s_tileSlots[k].mip1);
        free(s_tileSlots[k].mip2);
        s_tileSlots[k].full = s_tileSlots[k].mip1 = s_tileSlots[k].mip2 = NULL;
        s_tileSlots[k].defIdx = -1;
    }
    free(s_tiles);
    s_tiles = NULL;
    free(s_overview);
    s_overview = NULL;
    s_tileN = 0;
    s_tileGridN = 0;
    s_worldDir[0] = 0;
    s_multi = false;
}

static int HashIdx(float x, float z)
{
    int cx = (int)((x - JPN_WIN_X0) / JPN_HASH_CELL);
    int cz = (int)((z - JPN_WIN_Z0) / JPN_HASH_CELL);
    if (cx < 0) cx = 0;
    if (cz < 0) cz = 0;
    if (cx >= JPN_HASH_DIM) cx = JPN_HASH_DIM - 1;
    if (cz >= JPN_HASH_DIM) cz = JPN_HASH_DIM - 1;
    return cz * JPN_HASH_DIM + cx;
}

static void BuildHash(void)
{
    for (int i = 0; i <= JPN_HASH_DIM * JPN_HASH_DIM; i++) s_hashStart[i] = 0;
    for (int i = 0; i < s_routeN; i++) {
        s_hashStart[HashIdx(s_routeP[i].x, s_routeP[i].y) + 1]++;
    }
    for (int i = 0; i < JPN_HASH_DIM * JPN_HASH_DIM; i++) {
        s_hashStart[i + 1] += s_hashStart[i];
    }
    if (s_hashItems) free(s_hashItems);
    s_hashItems = (int *)malloc(sizeof(int) * (size_t)(s_routeN > 0 ? s_routeN : 1));
    s_hashItemCount = s_routeN;
    int *cursor = (int *)malloc(sizeof(int) * (size_t)(JPN_HASH_DIM * JPN_HASH_DIM));
    for (int i = 0; i < JPN_HASH_DIM * JPN_HASH_DIM; i++) cursor[i] = s_hashStart[i];
    for (int i = 0; i < s_routeN; i++) {
        int c = HashIdx(s_routeP[i].x, s_routeP[i].y);
        s_hashItems[cursor[c]++] = i;
    }
    free(cursor);
}

typedef struct {
    int idx;
    float dist;
    float lateral;
    float along;
} RoadHit;

static void RoadQuery(float x, float z, RoadHit *out)
{
    out->idx = -1;
    out->dist = 1e9f;
    out->lateral = 0.0f;
    out->along = 0.0f;
    if (!s_dataLoaded || s_routeN < 2) return;
    int cx = (int)((x - JPN_WIN_X0) / JPN_HASH_CELL);
    int cz = (int)((z - JPN_WIN_Z0) / JPN_HASH_CELL);
    int best = -1;
    float bestD2 = 1e18f;
    for (int nz = cz - 1; nz <= cz + 1; nz++) {
        for (int nx = cx - 1; nx <= cx + 1; nx++) {
            if (nx < 0 || nz < 0 || nx >= JPN_HASH_DIM || nz >= JPN_HASH_DIM) continue;
            int cell = nz * JPN_HASH_DIM + nx;
            for (int k = s_hashStart[cell]; k < s_hashStart[cell + 1]; k++) {
                int i = s_hashItems[k];
                float dx = s_routeP[i].x - x;
                float dz = s_routeP[i].y - z;
                float d2 = dx * dx + dz * dz;
                if (d2 < bestD2) {
                    bestD2 = d2;
                    best = i;
                }
            }
        }
    }
    if (best < 0) return;
    float bestSegD2 = bestD2;
    int bestSegA = -1;
    for (int s = best - 1; s <= best; s++) {
        if (s < 0 || s >= s_routeN - 1) continue;
        float ax = s_routeP[s].x, az = s_routeP[s].y;
        float bx = s_routeP[s + 1].x, bz = s_routeP[s + 1].y;
        float ex = bx - ax, ez = bz - az;
        float len2 = ex * ex + ez * ez;
        if (len2 < 1e-9f) continue;
        float t = ((x - ax) * ex + (z - az) * ez) / len2;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        float px = ax + ex * t;
        float pz = az + ez * t;
        float dx = x - px, dz = z - pz;
        float d2 = dx * dx + dz * dz;
        if (d2 < bestSegD2) {
            bestSegD2 = d2;
            bestSegA = s;
            out->along = s_routeS[s] + t * (s_routeS[s + 1] - s_routeS[s]);
            float cross = ex * (z - az) - ez * (x - ax);
            out->lateral = sqrtf(d2) * ((cross > 0.0f) ? 1.0f : -1.0f);
        }
    }
    if (bestSegA < 0) {
        out->idx = best;
        out->dist = sqrtf(bestD2);
        out->along = s_routeS[best];
        int a = best > 0 ? best - 1 : best;
        int b = best < s_routeN - 1 ? best + 1 : best;
        float ex = s_routeP[b].x - s_routeP[a].x;
        float ez = s_routeP[b].y - s_routeP[a].y;
        float cross = ex * (z - s_routeP[a].y) - ez * (x - s_routeP[a].x);
        out->lateral = sqrtf(bestD2) * ((cross > 0.0f) ? 1.0f : -1.0f);
        return;
    }
    out->idx = bestSegA;
    out->dist = sqrtf(bestSegD2);
}

/* ---- B4/#27: peralte transversal variable + imperfecciones del lecho.
 * Ambos son terminos deterministas calculados desde roads.bin en carga
 * (sin regenerar el asset): el peralte es antisimetrico en el lateral y las
 * imperfecciones arrancan a 1.2 m del eje, asi que el lecho (t=0) conserva
 * la tautologia bit a bit. Clamp +-0.26 DESPUES del suavizado (el apice de
 * horquilla llega entero; FEEDBACK admin: peralte mas marcado, antes 0.22)
 * y cap de borde 1.45/lat (antes 0.95: con la superficie disenada el limite
 * del gate ribbon ya no liga). FIX orden 2026-12-09: BankBuild se llamaba
 * antes de s_dataLoaded (return temprano silencioso) y nunca se copiaba e[]
 * a s_bank[]; el peralte llevaba meses inactivo. ---- */
static float *s_bank = NULL;

static float GNoise2(float x, float z);

static void BankBuild(void)
{
    free(s_bank);
    s_bank = NULL;
    int n = s_routeN;
    if (!s_dataLoaded || n < 8) return;
    float *hd = (float *)malloc(sizeof(float) * (size_t)n);
    float *kk = (float *)malloc(sizeof(float) * (size_t)n);
    float *e = (float *)malloc(sizeof(float) * (size_t)n);
    s_bank = (float *)malloc(sizeof(float) * (size_t)n);
    if (!hd || !kk || !e || !s_bank) {
        free(hd); free(kk); free(e);
        free(s_bank); s_bank = NULL;
        return;
    }
    /* ventanas en METROS (no en puntos): con la trazada remuestreada a
     * 2 m los indices puros encogian las ventanas 4x y cambiaban el
     * perfil del peralte. Con paso 8 m esto da exactamente las ventanas
     * originales (heading +-1 pt = 8 m, curvatura +-2 = 16 m, ancha
     * +-15 pts = 120 m) */
    float step = s_routeS[n - 1] / (float)(n - 1);
    int wH = (int)(8.0f / step + 0.5f);
    int wC = (int)(16.0f / step + 0.5f);
    int wW = (int)(120.0f / step + 0.5f);
    if (wH < 1) wH = 1;
    if (wC < 1) wC = 1;
    if (wW < 1) wW = 1;
    for (int i = 0; i < n; i++) {
        int a = i > wH ? i - wH : 0;
        int b = i < n - 1 - wH ? i + wH : n - 1;
        hd[i] = atan2f(s_routeP[b].x - s_routeP[a].x,
                       s_routeP[b].y - s_routeP[a].y);
    }
    for (int i = 0; i < n; i++) {
        int a = i > wC ? i - wC : 0;
        int b = i < n - 1 - wC ? i + wC : n - 1;
        float dh = hd[b] - hd[a];
        while (dh > 3.14159f) dh -= 6.28318f;
        while (dh < -3.14159f) dh += 6.28318f;
        float ds = s_routeS[b] - s_routeS[a];
        kk[i] = dh / (ds > 1e-6f ? ds : 1e-6f);
    }
    /* ventanas de suavizado equivalentes al replay numpy (3 y 31 pts con
     * paso 8 m = +-8 m y +-120 m) */
    int wN = wH;
    for (int i = 0; i < n; i++) {
        float acc = 0.0f;
        int w = 0;
        for (int j = i - wN; j <= i + wN; j++) {
            if (j < 0 || j >= n) continue;
            acc += kk[j];
            w++;
        }
        e[i] = acc / (float)w;
    }
    for (int i = 0; i < n; i++) {
        float v = sqrtf(3.4f / (fabsf(e[i]) > 1e-6f ? fabsf(e[i]) : 1e-6f));
        if (v < 8.0f) v = 8.0f;
        if (v > 33.0f) v = 33.0f;
        e[i] = v * v * e[i] / 9.81f;
    }
    for (int i = 0; i < n; i++) {
        float acc = 0.0f;
        int w = 0;
        for (int j = i - wW; j <= i + wW; j++) {
            if (j < 0 || j >= n) continue;
            acc += e[j];
            w++;
        }
        e[i] = acc / (float)w;
        /* FEEDBACK admin (peralte mas marcado en horquillas): el clamp
         * sube de +-0.22 a +-0.26 y el cap de borde de 0.95 a 1.45 m (con
         * la superficie disenada el ribbon sigue el peralte exacto y el
         * terreno se satura bajo el, asi el limite antiguo del gate
         * ribbon ya no liga) */
        if (e[i] > 0.26f) e[i] = 0.26f;
        if (e[i] < -0.26f) e[i] = -0.26f;
        float lat = s_routeHalfL[i] > s_routeHalfR[i] ? s_routeHalfL[i]
                                                      : s_routeHalfR[i];
        /* B4/#27 A/B (orden 2026-12-09): el clamp +-0.22 ANTES del suavizado
         * aplastaba el apice de las horquillas (la meseta de e~0.35 se
         * promediaba con las rectas vecinas); clampedo DESPUES el apice
         * llega entero. Cap de borde 0.95 m: sigue bajo el gate ribbon
         * de 1.0 m con margen. */
        float cap = 1.45f / (lat > 1.0f ? lat : 1.0f);
        if (e[i] > cap) e[i] = cap;
        if (e[i] < -cap) e[i] = -cap;
        s_bank[i] = e[i];
    }
    free(hd);
    free(kk);
    free(e);
}

static float JapRoadDeltaHit(const RoadHit *hit, bool noise)
{
    if (!s_bank || hit->idx < 0) return 0.0f;
    float hl = s_routeHalfL[hit->idx];
    float hr = s_routeHalfR[hit->idx];
    float t = hit->lateral;
    float at = fabsf(t);
    /* peralte: lineal dentro de la calzada, rampa a 0 en 8 m fuera */
    float tc = t;
    float ramp = 1.0f;
    float half = t > 0.0f ? hr : hl;
    if (at > half) {
        tc = (t > 0.0f) ? half : -half;
        ramp = 1.0f - (at - half) / 8.0f;
        if (ramp < 0.0f) ramp = 0.0f;
    }
    float d = s_bank[hit->idx] * tc * ramp;
    if (!noise) return d;
    /* imperfecciones cm-dm: dos octavas de valor noise en (s, t) */
    float in = (at - 1.2f) / 2.5f;
    if (in < 0.0f) in = 0.0f;
    if (in > 1.0f) in = 1.0f;
    float outF = 1.0f - (at - half - 2.0f) / 6.0f;
    if (outF < 0.0f) outF = 0.0f;
    if (outF > 1.0f) outF = 1.0f;
    if (in <= 0.0f || outF <= 0.0f) return d;
    float n1 = GNoise2(hit->along * (1.0f / 3.0f), t * (1.0f / 1.6f));
    float n2 = GNoise2(hit->along * 0.96f + 17.0f, t * 1.7f - 9.0f);
    d += ((n1 - 0.5f) * 0.07f + (n2 - 0.5f) * 0.024f) * in * outF;
    return d;
}

static float JapRoadDelta(float x, float z)
{
    RoadHit hit;
    RoadQuery(x, z, &hit);
    return JapRoadDeltaHit(&hit, true);
}

static float JapFineDelta(float x, float z)
{
    if (!s_fine || x < s_fineMinX || x > s_fineMaxX ||
        z < s_fineMinZ || z > s_fineMaxZ) return 0.0f;
    RoadHit hit;
    RoadQuery(x, z, &hit);
    if (hit.idx < 0) return 0.0f;
    float t = hit.lateral;
    if (t < s_fineT0 || t > s_fineT0 + (float)(s_fineNt - 1) * s_fineDt) return 0.0f;
    float fs = hit.along / s_fineDs;
    if (fs < 0.0f) fs = 0.0f;
    if (fs > (float)(s_fineNs - 1) - 0.001f) fs = (float)(s_fineNs - 1) - 0.001f;
    float ft = (t - s_fineT0) / s_fineDt;
    int is = (int)fs, it = (int)ft;
    if (is > s_fineNs - 2) is = s_fineNs - 2;
    if (it > s_fineNt - 2) it = s_fineNt - 2;
    if (is < 0) is = 0;
    if (it < 0) it = 0;
    float us = fs - (float)is, ut = ft - (float)it;
    const float *row = &s_fine[is * s_fineNt + it];
    float d00 = row[0], d10 = row[1], d01 = row[s_fineNt], d11 = row[s_fineNt + 1];
    if (us + ut <= 1.0f) return d00 + (d10 - d00) * us + (d01 - d00) * ut;
    return d11 + (d01 - d11) * (1.0f - us) + (d10 - d11) * (1.0f - ut);
}

static void JaponFineLoad(void)
{
    s_fineOn = false;
    free(s_fine);
    s_fine = NULL;
    s_fineNs = s_fineNt = 0;
    char path[256];
    snprintf(path, sizeof(path), JPN_ASSET_DIR "fine.bin");
    FILE *f = fopen(path, "rb");
    if (!f) return;
    unsigned int hdr[4] = { 0 };
    float prm[4] = { 0 };
    if (fread(hdr, 4, 4, f) == 4 && hdr[0] == 0x314E4946u &&
        fread(prm, 4, 4, f) == 4 &&
        hdr[1] > 0 && hdr[1] <= 200000u && hdr[2] > 0 && hdr[2] <= 1024u) {
        s_fineNs = (int)hdr[1];
        s_fineNt = (int)hdr[2];
        s_fineDs = prm[0];
        s_fineT0 = prm[1];
        s_fineDt = prm[2];
        s_fineScale = prm[3];
        short *q = (short *)malloc(sizeof(short) * (size_t)s_fineNs * (size_t)s_fineNt);
        s_fine = (float *)malloc(sizeof(float) * (size_t)s_fineNs * (size_t)s_fineNt);
        if (q && s_fine &&
            fread(q, 2, (size_t)s_fineNs * (size_t)s_fineNt, f) ==
            (size_t)s_fineNs * (size_t)s_fineNt) {
            for (int i = 0; i < s_fineNs * s_fineNt; i++) {
                s_fine[i] = (float)q[i] * s_fineScale;
            }
        } else {
            free(s_fine);
            s_fine = NULL;
            s_fineNs = s_fineNt = 0;
        }
        free(q);
    }
    fclose(f);
    if (!s_fine) return;
    float half = -s_fineT0;
    s_fineMinX = s_fineMaxX = s_routeP[0].x;
    s_fineMinZ = s_fineMaxZ = s_routeP[0].y;
    for (int i = 1; i < s_routeN; i++) {
        float x = s_routeP[i].x, z = s_routeP[i].y;
        if (x < s_fineMinX) s_fineMinX = x;
        if (x > s_fineMaxX) s_fineMaxX = x;
        if (z < s_fineMinZ) s_fineMinZ = z;
        if (z > s_fineMaxZ) s_fineMaxZ = z;
    }
    s_fineMinX -= half;
    s_fineMaxX += half;
    s_fineMinZ -= half;
    s_fineMaxZ += half;
    memset(s_fineChunk, 0, sizeof(s_fineChunk));
    for (int i = 0; i < s_routeN; i++) {
        int ci = (int)((s_routeP[i].x - JPN_WIN_X0) / JPN_CHUNK_SIZE);
        int cj = (int)((s_routeP[i].y - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
        for (int dj = -1; dj <= 1; dj++) {
            for (int di = -1; di <= 1; di++) {
                int a = ci + di, b = cj + dj;
                if (a < 0 || b < 0 || a >= JPN_CHUNK_N || b >= JPN_CHUNK_N) continue;
                s_fineChunk[b * JPN_CHUNK_N + a] = true;
            }
        }
    }
    s_fineOn = true;
    printf("japon: capa fina cargada (%dx%d, %.1f KB)\n",
           s_fineNs, s_fineNt,
           (float)s_fineNs * (float)s_fineNt * 4.0f / 1024.0f);
}

/* ---- M7: trafico NPC (dos sentidos, mano japonesa) ---- */
#define JPN_TRAFFIC_N 14
#define JPN_TRAFFIC_VARIANTS 4
#define JPN_TRAFFIC_R 1.25f
#define JPN_TRAFFIC_RECYCLE 900.0f

typedef struct {
    float s;
    int   rev;
    float lane;
    float base;
    float spd;
    int   variant;
    Vector3 pos;
    float yaw;
    bool  parked;
} TrafficCar;

static TrafficCar s_traffic[JPN_TRAFFIC_N];
static bool s_trafficOn = false;
static bool s_trafficGhost = false;
/* F2 (carrera rapida configurable): palanca on/off y densidad manual del
 * trafico NPC. Parche sugerido por ALFA (ENTREGA-ALFA-2026-12-09 §17). */
static bool s_trafficEnabled = true;
static float s_trafficDensity = -1.0f;

static bool TrafficRunning(void)
{
    return s_trafficOn && s_trafficEnabled;
}
static Model s_trafficModel[JPN_TRAFFIC_VARIANTS];
static bool s_trafficMeshMade = false;
static void EffectsTick(float dt);
static void RivalInit(void);
static void RivalTick(float dt);
static float SpWrapGap(float playerS, float rivalS);
static void RainTick(float dt);
static void TimeTick(float dt);
static void SprintGateDraw(void);
static void SignalDraw(void);
static void LampGlowDraw(void);
static void SprayDraw(void);
static void SpTick(float dt, float playerS, float playerSpd);
static bool s_rivalOn;
static int RivalCollide(float x, float z, float radius, Vector2 *normal,
                        float *pen);

static float WrapS(float s)
{
    if (s_routeLen <= 1.0f) return 0.0f;
    s = fmodf(s, s_routeLen);
    if (s < 0.0f) s += s_routeLen;
    return s;
}

static int SegAtS(float s)
{
    int lo = 0, hi = s_routeN - 1;
    while (lo + 1 < hi) {
        int mid = (lo + hi) / 2;
        if (s_routeS[mid] <= s) lo = mid; else hi = mid;
    }
    return lo;
}

/* Ancho variable de la ruta principal (roads.bin v2): side -1 = lado -n,
 * +1 = lado +n. Especial 0 = media de ambos lados. */
static float RouteHalfIdx(int i, int side)
{
    if (i < 0 || i >= s_routeN) return JPN_ROAD_HALF;
    if (side == 0) return 0.5f * (s_routeHalfL[i] + s_routeHalfR[i]);
    return side > 0 ? s_routeHalfR[i] : s_routeHalfL[i];
}

static float RouteHalfIP(int i, int j, float t, int side)
{
    float a = RouteHalfIdx(i, side);
    float b = RouteHalfIdx(j, side);
    return a + (b - a) * t;
}

static void SideNormal(int i, float *nx, float *nz);

/* ---- criterio (b) C3: superficie de calzada DISENADA ----
 * El asfalto (ribbon) y todo anclaje de la via (marcas viales, rodadas,
 * guardarraya, props) se ancla a la superficie disenada: s_routeY de
 * roads.bin interpolada en el segmento + peralte/imperfecciones. Anclar al
 * heightmap raw de 8 m era el defecto de raiz: en horquillas con cortes el
 * campo raw se despena junto al lecho tallado (1407->1386 m en 6 m en el
 * idx 1994) y arrastraba el asfalto consigo ("cascada de asfalto"), ademas
 * de hundirse bajo la malla fina de 4 m en lechos coronados. El terreno
 * fino se satura bajo la calzada con JapTerrainClamp, asi ninguna malla de
 * terreno puede atravesar el asfalto dentro del corredor. */

#define RIBBON_BANDS 6

/* Elevacion disenada de la via para un hit: s_routeY interpolado en el
 * segmento + peralte/imperfecciones. noise=false omite las imperfecciones
 * (cota de saturacion del terreno, inmune a la interpolacion); clampLat
 * satura el lateral al corredor (cota constante y concava en los hombros:
 * el bilinear de la malla nunca la supera). Sin lift. */
static float JapRoadYHitQ(const RoadHit *hit, bool noise, bool clampLat)
{
    int i = hit->idx;
    if (i < 0 || i >= s_routeN) return 0.0f;
    RoadHit h2 = *hit;
    if (clampLat) {
        float hl = s_routeHalfL[i], hr = s_routeHalfR[i];
        if (h2.lateral < -hl) h2.lateral = -hl;
        if (h2.lateral > hr) h2.lateral = hr;
    }
    int j = i + 1 < s_routeN ? i + 1 : i;
    float segLen = s_routeS[j] - s_routeS[i];
    float u = segLen > 1e-6f ? (h2.along - s_routeS[i]) / segLen : 0.0f;
    if (u < 0.0f) u = 0.0f;
    if (u > 1.0f) u = 1.0f;
    return s_routeY[i] + (s_routeY[j] - s_routeY[i]) * u
         + JapRoadDeltaHit(&h2, noise);
}

static float JapRoadYHit(const RoadHit *hit)
{
    return JapRoadYHitQ(hit, true, false);
}

/* Saturacion del terreno bajo la calzada (criterio b C3): dentro del
 * corredor mas un anillo de 'margin' metros (>= el paso de rejilla del lod,
 * para cubrir los nodos que influyen en la calzada por interpolacion) la
 * malla no puede superar la cota disenada SIN ruido + lift - pad. El pad
 * (> amplitud del ruido + error de interpolacion del asfalto) garantiza
 * poke imposible por construccion en TODOS los lods; en hombros de terraplen
 * (raw por debajo de la cota) el terreno no se toca. */
static bool JapSegProject(int i, float x, float z, RoadHit *out)
{
    if (i < 0 || i >= s_routeN - 1) return false;
    int j = i + 1;
    float ax = s_routeP[i].x, az = s_routeP[i].y;
    float bx = s_routeP[j].x, bz = s_routeP[j].y;
    float ex = bx - ax, ez = bz - az;
    float len2 = ex * ex + ez * ez;
    if (len2 < 1e-9f) return false;
    float t = ((x - ax) * ex + (z - az) * ez) / len2;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    float px = ax + ex * t, pz = az + ez * t;
    float dx = x - px, dz = z - pz;
    float cross = ex * (z - az) - ez * (x - ax);
    out->idx = i;
    out->dist = sqrtf(dx * dx + dz * dz);
    out->along = s_routeS[i] + t * (s_routeS[j] - s_routeS[i]);
    out->lateral = out->dist * ((cross > 0.0f) ? 1.0f : -1.0f);
    return true;
}

/* Saturacion MULTI-PIERNA: en solapes de horquilla el nodo puede caer en
 * el corredor de varias piernas a cotas distintas; RoadQuery solo devuelve
 * la mas cercana y el clamp contra la otra se perdio (poke +1.0 m en el
 * idx 2429). Se aplica el bound de TODAS las piernas cuyo corredor cubre
 * el nodo (y <= min de las cotas - pad). */
static float JapTerrainClamp(float x, float z, float y, float margin, float pad)
{
    if (!s_dataLoaded || s_routeN < 2) return y;
    float reach = JPN_ROAD_HALF + margin;
    int r = (int)(reach / JPN_HASH_CELL) + 1;
    int cx = (int)((x - JPN_WIN_X0) / JPN_HASH_CELL);
    int cz = (int)((z - JPN_WIN_Z0) / JPN_HASH_CELL);
    for (int nz = cz - r; nz <= cz + r; nz++) {
        for (int nx = cx - r; nx <= cx + r; nx++) {
            if (nx < 0 || nz < 0 || nx >= JPN_HASH_DIM || nz >= JPN_HASH_DIM)
                continue;
            int cell = nz * JPN_HASH_DIM + nx;
            for (int k = s_hashStart[cell]; k < s_hashStart[cell + 1]; k++) {
                int i = s_hashItems[k];
                RoadHit hit;
                if (!JapSegProject(i, x, z, &hit)) continue;
                float hl = s_routeHalfL[i], hr = s_routeHalfR[i];
                float half = hl > hr ? hl : hr;
                if (fabsf(hit.lateral) > half + margin) continue;
                float road = JapRoadYHitQ(&hit, false, true)
                           + JPN_RIBBON_LIFT - pad;
                if (y > road) y = road;
            }
        }
    }
    return y;
}

/* Superficie EXACTA del asfalto renderizado: los vertices del ribbon
 * (sub-filas cada 1/4 de segmento x RIBBON_BANDS bandas) estan a
 * JapRoadYHit + JPN_RIBBON_LIFT, superficie lineal entre filas y bandas,
 * asi la evaluacion directa en (x,z) coincide con el ribbon. Fuera del
 * corredor (margen 1.5 m) cae a raw + lift, la altura de anclaje
 * historica de props fuera de via. */
static float JapRoadSurf(float x, float z)
{
    RoadHit hit;
    RoadQuery(x, z, &hit);
    if (hit.idx < 0) return JapHeightRaw(x, z) + JPN_RIBBON_LIFT;
    float hl = s_routeHalfL[hit.idx], hr = s_routeHalfR[hit.idx];
    float half = hl > hr ? hl : hr;
    if (fabsf(hit.lateral) > half + 1.5f)
        return JapHeightRaw(x, z) + JPN_RIBBON_LIFT;
    return JapRoadYHit(&hit) + JPN_RIBBON_LIFT;
}

/* Asfalto MAS ALTO que cubre (x,z): en solapes de horquilla el terreno
 * bajo ambos asfaltos solo es visible respecto del superior; el walktest
 * compara contra esta referencia (si ninguna pierna cubre, raw + lift). */
static float JapRoadSurfMax(float x, float z)
{
    if (!s_dataLoaded || s_routeN < 2) return JapHeightRaw(x, z) + JPN_RIBBON_LIFT;
    int cx = (int)((x - JPN_WIN_X0) / JPN_HASH_CELL);
    int cz = (int)((z - JPN_WIN_Z0) / JPN_HASH_CELL);
    float best = -1e9f;
    bool any = false;
    for (int nz = cz - 1; nz <= cz + 1; nz++) {
        for (int nx = cx - 1; nx <= cx + 1; nx++) {
            if (nx < 0 || nz < 0 || nx >= JPN_HASH_DIM || nz >= JPN_HASH_DIM)
                continue;
            int cell = nz * JPN_HASH_DIM + nx;
            for (int k = s_hashStart[cell]; k < s_hashStart[cell + 1]; k++) {
                int i = s_hashItems[k];
                RoadHit hit;
                if (!JapSegProject(i, x, z, &hit)) continue;
                if (hit.lateral < -s_routeHalfL[i]) continue;
                if (hit.lateral > s_routeHalfR[i]) continue;
                float y = JapRoadYHitQ(&hit, true, false) + JPN_RIBBON_LIFT;
                if (y > best) best = y;
                any = true;
            }
        }
    }
    if (!any) return JapHeightRaw(x, z) + JPN_RIBBON_LIFT;
    return best;
}

/* Superficie RODABLE para gameplay: la disenada dentro del corredor
 * (identica a la fisica y al asfalto renderizado), raw fuera. */
static float JapGroundY(float x, float z)
{
    RoadHit hit;
    RoadQuery(x, z, &hit);
    if (hit.idx >= 0) {
        float hl = s_routeHalfL[hit.idx], hr = s_routeHalfR[hit.idx];
        float half = hl > hr ? hl : hr;
        if (fabsf(hit.lateral) <= half + 0.2f)
            return JapRoadYHit(&hit) + JPN_RIBBON_LIFT;
    }
    return JapHeightRaw(x, z);
}

/* Anclaje sobre el terreno RENDERIZADO (malla fina saturada por
 * JapTerrainClamp): postes de guardarraya, senales, farolas y demas
 * mobiliario del borde no flota sobre el hombro presionado en cortes. */
static float JapShoulderY(float x, float z)
{
    return JapTerrainClamp(x, z, JapHeightRaw(x, z), 7.0f, 0.35f);
}

static float RouteHalfAtS(float s, int side)
{
    if (!s_dataLoaded || s_routeN < 2) return JPN_ROAD_HALF;
    s = WrapS(s);
    int i = SegAtS(s);
    int j = i + 1 < s_routeN ? i + 1 : i;
    float segLen = s_routeS[j] - s_routeS[i];
    float t = segLen > 1e-6f ? (s - s_routeS[i]) / segLen : 0.0f;
    return RouteHalfIP(i, j, t, side);
}

static void TrafficSample(float s, int rev, float lane, Vector3 *pos, float *yaw)
{
    s = WrapS(s);
    int i = SegAtS(s);
    int j = i + 1 < s_routeN ? i + 1 : i;
    float segLen = s_routeS[j] - s_routeS[i];
    float t = segLen > 1e-6f ? (s - s_routeS[i]) / segLen : 0.0f;
    float px = s_routeP[i].x + (s_routeP[j].x - s_routeP[i].x) * t;
    float pz = s_routeP[i].y + (s_routeP[j].y - s_routeP[i].y) * t;
    int a = i > 0 ? i - 1 : i;
    int b = j < s_routeN - 1 ? j + 1 : j;
    float tx = s_routeP[b].x - s_routeP[a].x;
    float tz = s_routeP[b].y - s_routeP[a].y;
    float tl = sqrtf(tx * tx + tz * tz);
    if (tl > 1e-6f) { tx /= tl; tz /= tl; }
    float d = rev ? -1.0f : 1.0f;
    float dirx = tx * d, dirz = tz * d;
    /* lateral>0 en RoadQuery = lado derecho del sentido de la ruta;
     * mano japonesa: cada sentido circula por su izquierda. El carril
     * escala con el ancho variable (los lane estaban afinados a half 4). */
    float laneScale = RouteHalfAtS(s, 0) * (1.0f / 4.0f);
    px += d * tz * lane * laneScale;
    pz -= d * tx * lane * laneScale;
    pos->x = px;
    pos->y = JapGroundY(px, pz) + 0.5f;
    pos->z = pz;
    if (yaw) *yaw = atan2f(-dirx, -dirz);
}

static void TrafficAddBox(float *v, float *n, float *c, unsigned short *idx,
                          int *nv, int *ni,
                          float cx, float cy, float cz,
                          float sx, float sy, float sz,
                          float r, float g, float b)
{
    float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
    static const float FACES[6][4][3] = {
        { { -1, 0, 0 }, { -1, 0, 0 }, { -1, 0, 0 }, { -1, 0, 0 } },
        { { 1, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 }, { 1, 0, 0 } },
        { { 0, -1, 0 }, { 0, -1, 0 }, { 0, -1, 0 }, { 0, -1, 0 } },
        { { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 }, { 0, 1, 0 } },
        { { 0, 0, -1 }, { 0, 0, -1 }, { 0, 0, -1 }, { 0, 0, -1 } },
        { { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 } }
    };
    static const float CORNERS[6][4][3] = {
        { { -1, -1, -1 }, { -1, -1, 1 }, { -1, 1, 1 }, { -1, 1, -1 } },
        { { 1, -1, 1 }, { 1, -1, -1 }, { 1, 1, -1 }, { 1, 1, 1 } },
        { { -1, -1, 1 }, { 1, -1, 1 }, { 1, -1, -1 }, { -1, -1, -1 } },
        { { -1, 1, -1 }, { 1, 1, -1 }, { 1, 1, 1 }, { -1, 1, 1 } },
        { { 1, -1, -1 }, { -1, -1, -1 }, { -1, 1, -1 }, { 1, 1, -1 } },
        { { -1, -1, 1 }, { 1, -1, 1 }, { 1, 1, 1 }, { -1, 1, 1 } }
    };
    int base = *nv;
    for (int f = 0; f < 6; f++) {
        for (int k = 0; k < 4; k++) {
            int vi = *nv;
            v[vi * 3 + 0] = cx + CORNERS[f][k][0] * hx;
            v[vi * 3 + 1] = cy + CORNERS[f][k][1] * hy;
            v[vi * 3 + 2] = cz + CORNERS[f][k][2] * hz;
            n[vi * 3 + 0] = FACES[f][k][0];
            n[vi * 3 + 1] = FACES[f][k][1];
            n[vi * 3 + 2] = FACES[f][k][2];
            c[vi * 3 + 0] = r;
            c[vi * 3 + 1] = g;
            c[vi * 3 + 2] = b;
            (*nv)++;
        }
        idx[(*ni)++] = (unsigned short)(base + f * 4 + 0);
        idx[(*ni)++] = (unsigned short)(base + f * 4 + 1);
        idx[(*ni)++] = (unsigned short)(base + f * 4 + 2);
        idx[(*ni)++] = (unsigned short)(base + f * 4 + 0);
        idx[(*ni)++] = (unsigned short)(base + f * 4 + 2);
        idx[(*ni)++] = (unsigned short)(base + f * 4 + 3);
    }
}

static void TrafficBuildMeshes(void)
{
    if (s_trafficMeshMade) return;
    static const unsigned char BODY[JPN_TRAFFIC_VARIANTS][3] = {
        { 232, 232, 228 }, { 178, 182, 188 }, { 168, 44, 40 }, { 44, 74, 148 }
    };
    for (int v = 0; v < JPN_TRAFFIC_VARIANTS; v++) {
        const int MAXV = 6 * 24;
        const int MAXI = 6 * 36;
        float *vt = (float *)malloc(sizeof(float) * 3 * MAXV);
        float *nt = (float *)malloc(sizeof(float) * 3 * MAXV);
        float *ct = (float *)malloc(sizeof(float) * 3 * MAXV);
        unsigned short *it = (unsigned short *)malloc(sizeof(unsigned short) * MAXI);
        int nv = 0, ni = 0;
        float r = (float)BODY[v][0] / 255.0f;
        float g = (float)BODY[v][1] / 255.0f;
        float b = (float)BODY[v][2] / 255.0f;
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      0.0f, 0.42f, 0.0f, 1.66f, 0.52f, 3.94f, r, g, b);
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      0.0f, 0.94f, 0.25f, 1.50f, 0.46f, 1.90f,
                      0.14f, 0.16f, 0.20f);
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      -0.72f, 0.20f, -1.25f, 0.22f, 0.40f, 0.62f,
                      0.10f, 0.10f, 0.11f);
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      0.72f, 0.20f, -1.25f, 0.22f, 0.40f, 0.62f,
                      0.10f, 0.10f, 0.11f);
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      -0.72f, 0.20f, 1.25f, 0.22f, 0.40f, 0.62f,
                      0.10f, 0.10f, 0.11f);
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      0.72f, 0.20f, 1.25f, 0.22f, 0.40f, 0.62f,
                      0.10f, 0.10f, 0.11f);
        Mesh m = { 0 };
        m.vertexCount = nv;
        m.triangleCount = ni / 3;
        m.vertices = vt;
        m.normals = nt;
        m.colors = (unsigned char *)malloc((size_t)nv * 4);
        for (int i = 0; i < nv; i++) {
            m.colors[i * 4 + 0] = (unsigned char)(ct[i * 3 + 0] * 255.0f + 0.5f);
            m.colors[i * 4 + 1] = (unsigned char)(ct[i * 3 + 1] * 255.0f + 0.5f);
            m.colors[i * 4 + 2] = (unsigned char)(ct[i * 3 + 2] * 255.0f + 0.5f);
            m.colors[i * 4 + 3] = 255;
        }
        m.indices = it;
        UploadMesh(&m, false);
        s_trafficModel[v] = LoadModelFromMesh(m);
        free(ct);
    }
    s_trafficMeshMade = true;
}

/* B5: region urbana (pueblo del pie o ciudad grande) para el sentido y la
 * mezcla de direcciones del trafico */
static bool TrafficUrbanAt(float x, float z)
{
    float dx = x - JPN_TOWN_X, dz = z - JPN_TOWN_Z;
    if (dx * dx + dz * dz < JPN_TOWN_R * JPN_TOWN_R * 1.44f) return true;
    dx = x - JPN_TOWN2_X;
    dz = z - JPN_TOWN2_Z;
    return dx * dx + dz * dz < JPN_TOWN2_R * JPN_TOWN2_R * 1.44f;
}

/* B5: sentido por region — ciudad 50/50, rural mayoritario en el sentido
 * principal (rev=0), determinista */
static int TrafficRevFor(unsigned int seed, float x, float z)
{
    unsigned int h = seed * 2654435761u;
    h ^= h >> 13;
    h *= 1274126177u;
    h ^= h >> 16;
    if (TrafficUrbanAt(x, z)) return (int)(h & 1u);
    return (h % 100u) < 72u ? 0 : 1;
}

/* B5: presencia por hora del dia — fraccion de la bateria que circula
 * (noche tranquila, dia lleno); el resto queda aparcado */
static float TrafficDensityByHour(float h)
{
    if (h >= 9.0f && h < 18.0f) return 1.0f;
    if (h >= 7.0f && h < 9.0f) return 0.85f;
    if (h >= 18.0f && h < 20.0f) return 0.8f;
    if (h >= 20.0f && h < 22.0f) return 0.55f;
    if (h >= 5.0f && h < 7.0f) return 0.6f;
    return 0.35f;
}

static int TrafficActiveN(void)
{
    if (!s_trafficEnabled) return 0;
    float d;
    if (s_trafficDensity >= 0.0f) {
        d = s_trafficDensity;
        if (d > 1.0f) d = 1.0f;
    } else {
        d = TrafficDensityByHour(JaponGetTimeOfDay());
    }
    int n = (int)(JPN_TRAFFIC_N * d + 0.5f);
    /* el piso de 4 coches solo aplica al modo auto por hora; con densidad
     * manual 0 (OFF/LIGERO) la flota activa puede ser 0 */
    if (s_trafficDensity < 0.0f && n < 4) n = 4;
    if (n > JPN_TRAFFIC_N) n = JPN_TRAFFIC_N;
    return n;
}

int JaponTrafficActiveCount(void)
{
    return (TrafficRunning() && s_dataLoaded) ? TrafficActiveN() : 0;
}

void JaponTrafficSetEnabled(bool on)
{
    s_trafficEnabled = on;
}

bool JaponTrafficEnabled(void)
{
    return s_trafficEnabled;
}

void JaponTrafficSetDensity(float d)
{
    s_trafficDensity = d;
}

float JaponTrafficDensity(void)
{
    return s_trafficDensity;
}

static void TrafficInit(void)
{
    s_trafficOn = false;
    if (!s_dataLoaded || s_routeN < 8 || s_routeLen < 500.0f) return;
    for (int i = 0; i < JPN_TRAFFIC_N; i++) {
        TrafficCar *tc = &s_traffic[i];
        tc->s = WrapS((float)i / (float)JPN_TRAFFIC_N * s_routeLen + 137.0f);
        tc->lane = 1.9f;
        tc->base = (tc->rev ? 8.5f : 11.0f) + 2.5f * ((float)((i * 37) % 10) / 9.0f);
        tc->spd = tc->base;
        tc->variant = i % JPN_TRAFFIC_VARIANTS;
        tc->yaw = 0.0f;
        tc->parked = false;
        TrafficSample(tc->s, 0, tc->lane, &tc->pos, &tc->yaw);
        tc->rev = TrafficRevFor((unsigned int)i * 31u + 17u, tc->pos.x,
                                tc->pos.z);
        TrafficSample(tc->s, tc->rev, tc->lane, &tc->pos, &tc->yaw);
    }
    TrafficBuildMeshes();
    s_trafficOn = true;
    RivalInit();
}

void JaponTrafficSetGhost(bool ghost)
{
    s_trafficGhost = ghost;
}

bool JaponTrafficGhost(void)
{
    return s_trafficGhost;
}

int JaponFurnitureCount(void)
{
    return (s_furn && s_dataLoaded) ? s_furnN : 0;
}

Vector3 JaponFurniturePos(int i, int *kindOut)
{
    Vector3 out = { 0.0f, 0.0f, 0.0f };
    if (!s_furn || !s_dataLoaded || i < 0 || i >= s_furnN) return out;
    out.x = s_furn[i].x;
    out.y = s_furn[i].y;
    out.z = s_furn[i].z;
    if (kindOut) *kindOut = s_furn[i].kind;
    return out;
}

int JaponTrafficCount(void)
{
    return (TrafficRunning() && s_dataLoaded) ? JPN_TRAFFIC_N : 0;
}

Vector3 JaponTrafficPos(int i)
{
    Vector3 out = { 0.0f, 0.0f, 0.0f };
    if (!TrafficRunning() || !s_dataLoaded || i < 0 || i >= JPN_TRAFFIC_N)
        return out;
    return s_traffic[i].pos;
}

void JaponTrafficTick(float dt)
{
    if (!TrafficRunning() || !s_dataLoaded || !s_routeP || s_routeN < 2 ||
        dt <= 0.0f) return;
    if (dt > 0.1f) dt = 0.1f;
    RoadHit lh;
    RoadQuery(s_listener.x, s_listener.z, &lh);
    float ls = (lh.idx >= 0) ? lh.along : -1.0f;
    int actN = TrafficActiveN();
    for (int i = 0; i < JPN_TRAFFIC_N; i++) {
        TrafficCar *tc = &s_traffic[i];
        /* B7: los coches inactivos por hora quedan aparcados en el borde
         * de la calzada (visibles, sin faros, sin colision) */
        if (i >= actN) {
            if (!tc->parked) {
                tc->parked = true;
                tc->spd = 0.0f;
                tc->lane = 3.1f;
                TrafficSample(tc->s, tc->rev, tc->lane, &tc->pos, &tc->yaw);
            }
            continue;
        }
        if (tc->parked) {
            tc->parked = false;
            tc->lane = 1.9f;
            tc->spd = tc->base;
            TrafficSample(tc->s, tc->rev, tc->lane, &tc->pos, &tc->yaw);
        }
        /* reciclado: mantener la bateria cerca del oyente */
        if (ls >= 0.0f) {
            float delta = tc->s - ls;
            float half = s_routeLen * 0.5f;
            if (delta > half) delta -= s_routeLen;
            if (delta < -half) delta += s_routeLen;
            if (fabsf(delta) > JPN_TRAFFIC_RECYCLE) {
                float sign = (delta > 0.0f) ? 1.0f : -1.0f;
                tc->s = WrapS(ls + sign * (350.0f + 450.0f *
                          (float)((i * 53 + (int)(GetTime() * 7.0)) % 10) / 9.0f));
                tc->spd = tc->base;
                /* B5: al reciclar se re-sortea el sentido segun la region
                 * del nuevo tramo (ciudad 50/50, rural sesgado) */
                TrafficSample(tc->s, tc->rev, tc->lane, &tc->pos, NULL);
                tc->rev = TrafficRevFor((unsigned int)(i * 53 +
                                        (int)(GetTime() * 7.0)) * 31u + 5u,
                                        tc->pos.x, tc->pos.z);
            }
        }
        /* velocidad por curvatura local */
        float sA = WrapS(tc->s - 14.0f);
        float sB = WrapS(tc->s + 14.0f);
        Vector3 pa, pb;
        TrafficSample(sA, tc->rev, tc->lane, &pa, NULL);
        TrafficSample(sB, tc->rev, tc->lane, &pb, NULL);
        Vector3 pc;
        TrafficSample(tc->s, tc->rev, tc->lane, &pc, NULL);
        float v1x = pc.x - pa.x, v1z = pc.z - pa.z;
        float v2x = pb.x - pc.x, v2z = pb.z - pc.z;
        float l1 = sqrtf(v1x * v1x + v1z * v1z);
        float l2 = sqrtf(v2x * v2x + v2z * v2z);
        float target = tc->base;
        if (l1 > 1e-4f && l2 > 1e-4f) {
            float dot = (v1x / l1) * (v2x / l2) + (v1z / l1) * (v2z / l2);
            if (dot < -1.0f) dot = -1.0f;
            if (dot > 1.0f) dot = 1.0f;
            float ang = acosf(dot);
            target = tc->base * (1.0f - 0.6f * (ang / 0.55f < 1.0f ? ang / 0.55f : 1.0f));
        }
        /* M7xM12: con lluvia el trafico modera la marcha (prudencia NPC) */
        target *= 1.0f - 0.22f * JaponRainLevel();
        /* mantener hueco con el coche de delante en el mismo sentido */
        for (int k = 0; k < JPN_TRAFFIC_N; k++) {
            if (k == i || s_traffic[k].rev != tc->rev) continue;
            float gap = s_traffic[k].s - tc->s;
            if (tc->rev) gap = -gap;
            if (gap <= 0.0f) gap += s_routeLen;
            if (gap < 5.5f) target = 0.0f;
            else if (gap < 14.0f && target > s_traffic[k].spd * 0.9f)
                target = s_traffic[k].spd * 0.9f;
        }
        if (tc->spd < target) {
            tc->spd += 4.5f * dt;
            if (tc->spd > target) tc->spd = target;
        } else {
            tc->spd -= 9.0f * dt;
            if (tc->spd < target) tc->spd = target;
        }
        tc->s = WrapS(tc->s + (tc->rev ? -1.0f : 1.0f) * tc->spd * dt);
        TrafficSample(tc->s, tc->rev, tc->lane, &tc->pos, &tc->yaw);
    }
    EffectsTick(dt);
    RivalTick(dt);
    TimeTick(dt);
    RainTick(dt);
    if (s_rivalOn && s_dataLoaded) {
        RoadHit spq;
        RoadQuery(s_listener.x, s_listener.z, &spq);
        float pS = (spq.idx >= 0) ? spq.along : 0.0f;
        float pSpd = s_listenerSpd;
        SpTick(dt, pS, pSpd);
    }
}

typedef struct {
    int   urban;
    float s0;
    float s1;
} UrbanRange;

static UrbanRange *s_urban = NULL;
static int s_urbanN = 0;

static void UrbanBuild(void)
{
    free(s_urban);
    s_urban = NULL;
    s_urbanN = 0;
    if (s_bldN <= 0 || s_routeN < 8) return;
    int cellSz = 64;
    int dim = 1;
    while (dim * cellSz < 40000) dim++;
    int cells = dim * dim;
    int *start = (int *)calloc((size_t)cells + 1, sizeof(int));
    int *items = (int *)malloc(sizeof(int) * (size_t)s_bldN);
    float *cx = (float *)malloc(sizeof(float) * (size_t)s_bldN);
    float *cz = (float *)malloc(sizeof(float) * (size_t)s_bldN);
    if (!start || !items || !cx || !cz) {
        free(start); free(items); free(cx); free(cz);
        return;
    }
    for (int b = 0; b < s_bldN; b++) {
        float mx = 0.0f, mz = 0.0f;
        for (int k = 0; k < s_blds[b].n; k++) {
            mx += s_blds[b].poly[k * 2 + 0];
            mz += s_blds[b].poly[k * 2 + 1];
        }
        cx[b] = mx / (float)s_blds[b].n;
        cz[b] = mz / (float)s_blds[b].n;
        int ix = (int)(cx[b] / (float)cellSz);
        int iz = (int)(cz[b] / (float)cellSz);
        if (ix < 0) ix = 0;
        if (iz < 0) iz = 0;
        if (ix >= dim) ix = dim - 1;
        if (iz >= dim) iz = dim - 1;
        start[iz * dim + ix + 1]++;
    }
    for (int c = 0; c < cells; c++) start[c + 1] += start[c];
    int *cur = (int *)malloc(sizeof(int) * (size_t)cells);
    memcpy(cur, start, sizeof(int) * (size_t)cells);
    for (int b = 0; b < s_bldN; b++) {
        int ix = (int)(cx[b] / (float)cellSz);
        int iz = (int)(cz[b] / (float)cellSz);
        if (ix < 0) ix = 0;
        if (iz < 0) iz = 0;
        if (ix >= dim) ix = dim - 1;
        if (iz >= dim) iz = dim - 1;
        items[cur[iz * dim + ix]++] = b;
    }
    free(cur);
    int step = 6;
    int m = s_routeN / step + 1;
    unsigned char *urb = (unsigned char *)calloc((size_t)m, 1);
    if (urb) {
        for (int i = 0; i < s_routeN; i += step) {
            int ix = (int)(s_routeP[i].x / (float)cellSz);
            int iz = (int)(s_routeP[i].y / (float)cellSz);
            int cnt = 0;
            for (int dz = iz - 1; dz <= iz + 1 && cnt < 10; dz++) {
                for (int dx = ix - 1; dx <= ix + 1 && cnt < 10; dx++) {
                    if (dx < 0 || dz < 0 || dx >= dim || dz >= dim) continue;
                    for (int k = start[dz * dim + dx]; k < start[dz * dim + dx + 1]; k++) {
                        int b = items[k];
                        float ddx = cx[b] - s_routeP[i].x;
                        float ddz = cz[b] - s_routeP[i].y;
                        if (ddx * ddx + ddz * ddz < 55.0f * 55.0f) cnt++;
                    }
                }
            }
            urb[i / step] = cnt >= 8;
        }
        /* el pueblo del pie (JPN_TOWN) no tiene edificios en OSM pero es el
         * nucleo que la ruta atraviesa: marcarlo urbano tambien */
        for (int i = 0; i < s_routeN; i += step) {
            float ddx = s_routeP[i].x - JPN_TOWN_X;
            float ddz = s_routeP[i].y - JPN_TOWN_Z;
            if (ddx * ddx + ddz * ddz < JPN_TOWN_R * JPN_TOWN_R * 0.64f)
                urb[i / step] = 1;
        }
        int cap = 32, n = 0;
        s_urban = (UrbanRange *)malloc(sizeof(UrbanRange) * (size_t)cap);
        int i = 0;
        while (i < m) {
            if (!urb[i]) { i++; continue; }
            int j = i;
            while (j < m && (urb[j] || (j + 4 < m &&
                   (urb[j + 1] || urb[j + 2] || urb[j + 3])))) j++;
            if (n >= cap) {
                cap *= 2;
                s_urban = (UrbanRange *)realloc(s_urban,
                                                sizeof(UrbanRange) * (size_t)cap);
            }
            if (s_urban) {
                s_urban[n].s0 = s_routeS[i * step < s_routeN ? i * step : s_routeN - 1];
                s_urban[n].s1 = s_routeS[(j * step) < s_routeN ? (j * step) : s_routeN - 1];
                if (s_urban[n].s1 - s_urban[n].s0 > 120.0f) {
                    s_urban[n].urban = 1;
                    n++;
                }
            }
            i = j + 1;
        }
        s_urbanN = n;
    }
    free(urb);
    free(start);
    free(items);
    free(cx);
    free(cz);
}

static void SideNormal(int i, float *nx, float *nz);

/* M8 descartado (orden 2026-12-09): fuera los habitantes del mundo; el
 * trafico se queda. La API queda como stub en 0 para no romper el contrato
 * con HUD/minimapa (gancho ALFA). */
int JaponPedCount(void)
{
    return 0;
}

Vector3 JaponPedPos(int i)
{
    (void)i;
    Vector3 out = { 0.0f, 0.0f, 0.0f };
    return out;
}

static int TrafficCollide(float x, float z, float radius, Vector2 *normal,
                          float *pen)
{
    if (s_trafficGhost || !TrafficRunning() || !s_dataLoaded) return 0;
    int actN = TrafficActiveN();
    for (int i = 0; i < actN; i++) {
        float dx = x - s_traffic[i].pos.x;
        float dz = z - s_traffic[i].pos.z;
        float d2 = dx * dx + dz * dz;
        float rr = radius + JPN_TRAFFIC_R;
        if (d2 < rr * rr && d2 > 1e-8f) {
            float d = sqrtf(d2);
            normal->x = dx / d;
            normal->y = dz / d;
            *pen = rr - d;
            return 1;
        }
        if (d2 <= 1e-8f) {
            normal->x = 0.0f;
            normal->y = 1.0f;
            *pen = rr;
            return 1;
        }
    }
    return 0;
}

/* ---- C2/C4: rivales IA (fisica real, pure pursuit, rubber-banding) ---- */
#define JPN_RIVAL_N 3
#define JPN_RIVAL_R 1.30f

static Car s_rivalCar[JPN_RIVAL_N];
static float s_rivalS[JPN_RIVAL_N];
static float s_rivalSkill[JPN_RIVAL_N];
static float s_rivalStuckT[JPN_RIVAL_N];
static float s_rivalBrake[JPN_RIVAL_N];   /* B8/#30: freno percibido */
static Model s_rivalModel[JPN_RIVAL_N];
static bool s_rivalMeshMade = false;

static void RivalBuildMeshes(void)
{
    if (s_rivalMeshMade) return;
    static const unsigned char RC[JPN_RIVAL_N][3] = {
        { 236, 122, 28 }, { 244, 208, 64 }, { 64, 68, 78 }
    };
    for (int v = 0; v < JPN_RIVAL_N; v++) {
        const int MAXV = 7 * 24;
        const int MAXI = 7 * 36;
        float *vt = (float *)malloc(sizeof(float) * 3 * MAXV);
        float *nt = (float *)malloc(sizeof(float) * 3 * MAXV);
        float *ct = (float *)malloc(sizeof(float) * 3 * MAXV);
        unsigned short *it = (unsigned short *)malloc(sizeof(unsigned short) * MAXI);
        int nv = 0, ni = 0;
        float r = (float)RC[v][0] / 255.0f;
        float g = (float)RC[v][1] / 255.0f;
        float b = (float)RC[v][2] / 255.0f;
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      0.0f, 0.40f, 0.0f, 1.76f, 0.48f, 4.10f, r, g, b);
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      0.0f, 0.90f, -0.20f, 1.52f, 0.42f, 1.80f,
                      0.12f, 0.13f, 0.17f);
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      0.0f, 0.78f, 1.85f, 1.55f, 0.06f, 0.30f, r * 0.7f, g * 0.7f, b * 0.7f);
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      -0.72f, 0.19f, -1.30f, 0.24f, 0.38f, 0.64f,
                      0.10f, 0.10f, 0.11f);
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      0.72f, 0.19f, -1.30f, 0.24f, 0.38f, 0.64f,
                      0.10f, 0.10f, 0.11f);
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      -0.72f, 0.19f, 1.30f, 0.24f, 0.38f, 0.64f,
                      0.10f, 0.10f, 0.11f);
        TrafficAddBox(vt, nt, ct, it, &nv, &ni,
                      0.72f, 0.19f, 1.30f, 0.24f, 0.38f, 0.64f,
                      0.10f, 0.10f, 0.11f);
        Mesh m = { 0 };
        m.vertexCount = nv;
        m.triangleCount = ni / 3;
        m.vertices = vt;
        m.normals = nt;
        m.colors = (unsigned char *)malloc((size_t)nv * 4);
        for (int i = 0; i < nv; i++) {
            m.colors[i * 4 + 0] = (unsigned char)(ct[i * 3 + 0] * 255.0f + 0.5f);
            m.colors[i * 4 + 1] = (unsigned char)(ct[i * 3 + 1] * 255.0f + 0.5f);
            m.colors[i * 4 + 2] = (unsigned char)(ct[i * 3 + 2] * 255.0f + 0.5f);
            m.colors[i * 4 + 3] = 255;
        }
        m.indices = it;
        UploadMesh(&m, false);
        s_rivalModel[v] = LoadModelFromMesh(m);
        free(ct);
    }
    s_rivalMeshMade = true;
}

static void RivalInit(void)
{
    s_rivalOn = false;
    if (!s_dataLoaded || s_routeN < 8) return;
    RoadHit h0;
    RoadQuery(s_start.x, s_start.z, &h0);
    float s0 = (h0.idx >= 0) ? h0.along : 0.0f;
    for (int i = 0; i < JPN_RIVAL_N; i++) {
        CarInit(&s_rivalCar[i]);
        const CarBuild *build = PartsBuildFor(0);
        if (build) {
            CarSpec sp;
            PartsCompose(&sp, build);
            CarApplySpec(&s_rivalCar[i], &sp);
        }
        /* parrilla DELANTE del jugador: con s0 pequeño, el offset negativo
         * daba la vuelta al bucle y caia en el portillo del mirador */
        s_rivalS[i] = WrapS(s0 + 14.0f + 12.0f * (float)i);
        s_rivalSkill[i] = 0.90f + 0.07f * (float)i;
        s_rivalStuckT[i] = 0.0f;
        Vector3 p;
        TrafficSample(s_rivalS[i], 0, 1.2f * (float)((i & 1) ? -1 : 1), &p,
                      &s_rivalCar[i].yaw);
        p.y = JapGroundY(p.x, p.z) + 0.5f;
        s_rivalCar[i].position = p;
    }
    RivalBuildMeshes();
    s_rivalOn = true;
}

static void RivalRespawn(int i)
{
    Vector3 p;
    TrafficSample(s_rivalS[i], 0, 1.6f, &p, &s_rivalCar[i].yaw);
    p.y = JapGroundY(p.x, p.z) + 0.5f;
    s_rivalCar[i].position = p;
    s_rivalCar[i].velocity = (Vector3) { 0.0f, 0.0f, 0.0f };
    s_rivalCar[i].yawRate = 0.0f;
    s_rivalStuckT[i] = 0.0f;
}

static void RivalTick(float dt)
{
    if (!s_rivalOn || !s_dataLoaded || dt <= 0.0f) return;
    if (dt > 0.05f) dt = 0.05f;
    RoadHit lp;
    RoadQuery(s_listener.x, s_listener.z, &lp);
    float playerS = (lp.idx >= 0) ? lp.along : 0.0f;
    for (int i = 0; i < JPN_RIVAL_N; i++) {
        Car *c = &s_rivalCar[i];
        RoadHit rh;
        RoadQuery(c->position.x, c->position.z, &rh);
        if (rh.idx >= 0 && rh.dist < 15.0f) s_rivalS[i] = rh.along;
        /* rebase tras respawn o despiste */
        if (rh.idx < 0 || rh.dist > 40.0f) {
            RivalRespawn(i);
            continue;
        }
        /* B9/#15: sondas de curvatura PRIMERO (alimentan trazada y freno).
         * La sonda 0 (posicion actual) pesa entera; las futuras definen la
         * velocidad de paso en curva y, con v^2 = vCorner^2 + 2*a*d, el
         * punto de frenada: el rival enciende las luces de freno ANTES de
         * la curva (frenada anticipada PERCIBIBLE). */
        float spd = c->absVel;
        float vBase = 19.0f * s_rivalSkill[i];
        float curveMax = 0.0f;
        float angPos = 0.02f;
        float apexBias = 0.0f;
        float vAllow = 1e9f;
        const float probeOff[4] = { -18.0f, 18.0f, 42.0f, 66.0f };
        const float probeW[4] = { 1.00f, 1.00f, 1.00f, 1.00f };
        for (int pr = 0; pr < 4; pr++) {
            Vector3 qa, qb, qc;
            TrafficSample(WrapS(s_rivalS[i] + probeOff[pr] - 18.0f), 0, 0.0f, &qa, NULL);
            TrafficSample(WrapS(s_rivalS[i] + probeOff[pr]), 0, 0.0f, &qb, NULL);
            TrafficSample(WrapS(s_rivalS[i] + probeOff[pr] + 18.0f), 0, 0.0f, &qc, NULL);
            float vax = qb.x - qa.x, vaz = qb.z - qa.z;
            float vbx = qc.x - qb.x, vbz = qc.z - qb.z;
            float la = sqrtf(vax * vax + vaz * vaz);
            float lb = sqrtf(vbx * vbx + vbz * vbz);
            if (la <= 1e-4f || lb <= 1e-4f) continue;
            float dot = (vax / la) * (vbx / lb) + (vaz / la) * (vbz / lb);
            if (dot < -1.0f) dot = -1.0f;
            if (dot > 1.0f) dot = 1.0f;
            float curve = acosf(dot) / 36.0f;
            if (curve > 1.0f) curve = 1.0f;
            curve *= probeW[pr];
            if (curve > curveMax) curveMax = curve;
            if (pr == 0) {
                /* B9/#15: signo del giro -> recorte de apex (trazada
                 * legible: se pega al interior de la curva). cross>0 =
                 * giro a la derecha = apex al lane positivo (derecha de
                 * la ruta, misma convencion que el lateral de la via) */
                float cross = vax * vbz - vaz * vbx;
                float mag = acosf(dot) / 0.55f;
                if (mag > 1.0f) mag = 1.0f;
                apexBias = cross * 3.2f * mag;
                if (apexBias > 1.4f) apexBias = 1.4f;
                if (apexBias < -1.4f) apexBias = -1.4f;
                angPos = acosf(dot);
            } else {
                /* B9/#15: velocidad de paso por RADIO REAL de la sonda
                 * (R = 36 m / angulo): la metrica antigua ang/36 daba
                 * vCorner ~16 m/s hasta en una horquilla. vCorner =
                 * sqrt(lat*R) con lat ~6.5*skill; la frenada anticipada
                 * usa v^2 = vCorner^2 + 2*a*d (a = 5.5 m/s^2). */
                float angP = acosf(dot);
                float vCorner = sqrtf(6.5f * s_rivalSkill[i] * 36.0f
                                      / fmaxf(angP, 0.02f));
                if (vCorner > vBase) vCorner = vBase;
                /* distancia conservadora: la esquina puede estar hasta 24 m
                 * antes del centro de la sonda (ventana +-18 + margen) */
                float d = probeOff[pr] - 24.0f;
                if (d < 0.0f) d = 0.0f;
                float allowed = sqrtf(vCorner * vCorner + 2.0f * 5.5f * d);
                if (allowed < vAllow) vAllow = allowed;
            }
        }
        /* objetivo: pure pursuit con carril izquierdo (mano japonesa, el
         * trafico circula a lane +1.9) + sesgo al apex de la curva */
        float look = 10.0f + 0.9f * spd;
        if (look > 45.0f) look = 45.0f;
        float laneT = 1.6f + apexBias;
        Vector3 tp;
        TrafficSample(WrapS(s_rivalS[i] + look), 0, laneT, &tp, NULL);
        float dx = tp.x - c->position.x;
        float dz = tp.z - c->position.z;
        float sy = sinf(c->yaw), cyw = cosf(c->yaw);
        float lf = -dx * sy - dz * cyw;
        float lr = dx * cyw - dz * sy;
        float ang = atan2f(lr, fmaxf(lf, 0.05f));
        /* B9/#15: BUG RAIZ del "medio rotos": la ganancia fija iba con
         * signo INVERTIDO (steer=-1.4*ang giraba ALEJANDOSE del objetivo:
         * oscilacion saturada +-1, trompos y respawn en bucle). Ahora
         * pure pursuit geometrico: yrDes = 2*v*sin(ang)/look, delta =
         * L*yrDes/v, input = delta/banda(v) (la misma banda que car.c). */
        float bandv = atanf(c->spec.wheelBase * 9.8f * c->spec.tireD
                            / fmaxf(spd * spd, 4.0f));
        if (bandv < 0.13f) bandv = 0.13f;
        if (bandv > c->spec.maxSteer) bandv = c->spec.maxSteer;
        float yrDes = 2.0f * spd * sinf(ang) / fmaxf(look, 6.0f);
        float delta = c->spec.wheelBase * yrDes / fmaxf(spd, 2.0f);
        float steer = delta / bandv;
        if (steer > 1.0f) steer = 1.0f;
        if (steer < -1.0f) steer = -1.0f;
        /* velocidad objetivo: radio real de la curva actual + frenada
         * anticipada de las sondas futuras + rubber-banding */
        float vCornerPos = sqrtf(6.5f * s_rivalSkill[i] * 36.0f
                                 / fmaxf(angPos, 0.02f));
        float vTarget = (vCornerPos < vBase) ? vCornerPos : vBase;
        if (vAllow < vTarget) vTarget = vAllow;
        /* C2xM12: con lluvia el rival tambien modera la marcha (prudencia duelo) */
        vTarget *= 1.0f - 0.22f * JaponRainLevel();
        float ds = s_rivalS[i] - playerS;
        float half = s_routeLen * 0.5f;
        if (ds > half) ds -= s_routeLen;
        if (ds < -half) ds += s_routeLen;
        if (ds < -250.0f) vTarget *= 1.25f;
        else if (ds > 250.0f) vTarget *= 0.90f;
        float th = 0.0f, br = 0.0f;
        /* evitacion entre rivales: no embestir al de delante; si hay hueco,
         * intento de adelantamiento con sesgo lateral alterno */
        for (int k = 0; k < JPN_RIVAL_N; k++) {
            if (k == i) continue;
            float gap = SpWrapGap(s_rivalS[i], s_rivalS[k]);
            if (gap > 0.0f && gap < 16.0f && spd > s_rivalCar[k].absVel - 0.5f) {
                vTarget = fminf(vTarget, s_rivalCar[k].absVel * 0.95f);
                steer += (i & 1) ? 0.18f : -0.18f;
                if (gap < 7.0f) {
                    th = 0.0f;
                    br = 0.6f;
                }
            }
        }
        if (steer > 1.0f) steer = 1.0f;
        if (steer < -1.0f) steer = -1.0f;
        if (spd < vTarget) th = 1.0f;
        else if (spd > vTarget + 2.5f) br = 1.0f;
        s_rivalBrake[i] = br;
        CarTestSetInputs(c, steer, th, br, 0.0f);
        CarTestStep(c, dt);
        /* terreno */
        float sX, sZ;
        JaponSlopeAt(c->position.x, c->position.z, &sX, &sZ);
        Vector3 cf = CarForward(c);
        Vector3 cr = CarRight(c);
        float hF = JapGroundY(c->position.x + cf.x * 1.3f,
                              c->position.z + cf.z * 1.3f);
        float hR = JapGroundY(c->position.x - cf.x * 1.3f,
                              c->position.z - cf.z * 1.3f);
        float hRt = JapGroundY(c->position.x + cr.x * 0.9f,
                               c->position.z + cr.z * 0.9f);
        float hLt = JapGroundY(c->position.x - cr.x * 0.9f,
                               c->position.z - cr.z * 0.9f);
        float gY = JapGroundY(c->position.x, c->position.z);
        CarSetTerrain(c, gY, sX * cf.x + sZ * cf.z, sX * cr.x + sZ * cr.z,
                      atan2f(hF - hR, 2.6f), atan2f(hRt - hLt, 1.8f), true);
        /* atasco */
        if (spd < 1.0f) {
            s_rivalStuckT[i] += dt;
            if (s_rivalStuckT[i] > 4.0f) RivalRespawn(i);
        } else {
            s_rivalStuckT[i] = 0.0f;
        }
    }
}

int JaponRivalCount(void)
{
    return (s_rivalOn && s_dataLoaded) ? JPN_RIVAL_N : 0;
}

Vector3 JaponRivalPos(int i)
{
    Vector3 out = { 0.0f, 0.0f, 0.0f };
    if (!s_rivalOn || !s_dataLoaded || i < 0 || i >= JPN_RIVAL_N) return out;
    return s_rivalCar[i].position;
}

float JaponRivalYaw(int i)
{
    if (!s_rivalOn || !s_dataLoaded || i < 0 || i >= JPN_RIVAL_N) return 0.0f;
    return s_rivalCar[i].yaw;
}

float JaponRivalBrake(int i)
{
    if (!s_rivalOn || !s_dataLoaded || i < 0 || i >= JPN_RIVAL_N) return 0.0f;
    return s_rivalBrake[i];
}

float JaponRivalSpeed(int i)
{
    if (!s_rivalOn || !s_dataLoaded || i < 0 || i >= JPN_RIVAL_N) return 0.0f;
    return s_rivalCar[i].absVel;
}

void JaponRivalTeleport(int i, float s)
{
    if (!s_rivalOn || !s_dataLoaded || i < 0 || i >= JPN_RIVAL_N) return;
    s_rivalS[i] = WrapS(s);
    RivalRespawn(i);
}

float JaponRivalProgress(int i)
{
    if (!s_rivalOn || !s_dataLoaded || i < 0 || i >= JPN_RIVAL_N) return 0.0f;
    return s_rivalS[i];
}

static int RivalCollide(float x, float z, float radius, Vector2 *normal,
                        float *pen)
{
    for (int i = 0; i < JPN_RIVAL_N; i++) {
        float dx = x - s_rivalCar[i].position.x;
        float dz = z - s_rivalCar[i].position.z;
        float rr = radius + JPN_RIVAL_R;
        float d2 = dx * dx + dz * dz;
        if (d2 < rr * rr && d2 > 1e-8f) {
            float d = sqrtf(d2);
            normal->x = dx / d;
            normal->y = dz / d;
            *pen = rr - d;
            return 1;
        }
    }
    return 0;
}


/* ---- M12: lluvia ligera (particulas alrededor del oyente) ---- */
#define JPN_RAIN_N 560
typedef struct {
    float x, y, z, spd;
} RainDrop;
static RainDrop s_rain[JPN_RAIN_N];
static bool s_rainSeeded = false;
static float s_rainLevel = 0.0f;   /* 0 = seco, 1 = diluvio ligero */
/* M12 auto: ciclo de clima opcional (JaponSetRainAuto) */
static bool s_rainAuto = false;
static float s_rainAutoT = 0.0f;
static float s_rainAutoTarget = 0.0f;
static int s_rainAutoStep = 0;

void JaponSetRainAuto(bool on)
{
    s_rainAuto = on;
    if (!on) s_rainAutoT = 0.0f;
}

void JaponSetRain(float level)
{
    if (level < 0.0f) level = 0.0f;
    if (level > 1.0f) level = 1.0f;
    /* la niebla va horneada: un cambio de cubo de lluvia DEBE invalidar los
     * chunks. Antes solo el ciclo auto invalidaba: con lluvia fija (capturas,
     * JaponSetRain del juego) el horneado quedaba seco para siempre. */
    static int lastRainBucket = -1;
    int bucket = (int)(level * 4.0f);
    if (lastRainBucket < 0) lastRainBucket = (int)(s_rainLevel * 4.0f);
    if (bucket != lastRainBucket) {
        s_envVersion++;
        lastRainBucket = bucket;
    }
    s_rainLevel = level;
}

float JaponRainLevel(void)
{
    return s_rainLevel;
}

static void TimeTick(float dt)
{
    if (!s_clockAuto || !s_dataLoaded) return;
    JaponSetTimeOfDay(s_timeOfDay + dt * (1.0f / 300.0f));
}

static void RainTick(float dt)
{
    /* ciclo automatico: cada 70-160 s cambia entre seco/ligero/medio con
     * transicion lenta (0.04/s); determinista por paso (hash) */
    if (s_rainAuto && s_dataLoaded) {
        s_rainAutoT += dt;
        if (s_rainAutoT >= 70.0f + 90.0f *
            ((float)((s_rainAutoStep * 2654435761u) & 0xFF) / 255.0f)) {
            s_rainAutoT = 0.0f;
            s_rainAutoStep++;
            int pick = (int)((s_rainAutoStep * 1103515245u) & 0x7) % 3;
            s_rainAutoTarget = (pick == 0) ? 0.0f : (pick == 1) ? 0.35f : 0.7f;
        }
        if (s_rainLevel < s_rainAutoTarget) {
            JaponSetRain(s_rainLevel + 0.04f * dt);
        } else if (s_rainLevel > s_rainAutoTarget) {
            JaponSetRain(s_rainLevel - 0.04f * dt);
        }
    }
    if (s_rainLevel <= 0.01f || !s_dataLoaded) return;
    if (!s_rainSeeded) {
        for (int i = 0; i < JPN_RAIN_N; i++) {
            float a = (float)(i * 47) * 0.61f;
            float r = 5.0f + (float)(i % 26);
            s_rain[i].x = s_listener.x + cosf(a) * r;
            s_rain[i].z = s_listener.z + sinf(a) * r;
            s_rain[i].y = JapGroundY(s_rain[i].x, s_rain[i].z) + 3.0f +
                          (float)(i % 21);
            s_rain[i].spd = 9.0f + (float)(i % 5);
        }
        s_rainSeeded = true;
    }
    for (int i = 0; i < JPN_RAIN_N; i++) {
        RainDrop *d = &s_rain[i];
        d->y -= d->spd * dt;
        d->x += 2.2f * dt;
        float g = JapGroundY(d->x, d->z);
        if (d->y < g) {
            float a = (float)((i * 131 + (int)(d->x)) & 0x7F) / 127.0f *
                      2.0f * PI;
            float r = 5.0f + (float)((i * 29 + (int)(d->z)) & 0x17);
            d->x = s_listener.x + cosf(a) * r;
            d->z = s_listener.z + sinf(a) * r;
            d->y = g + 16.0f + 8.0f * (float)((i * 17) & 0xF) / 15.0f;
        }
    }
}

static void RainDraw(void)
{
    if (s_rainLevel <= 0.01f || !s_dataLoaded || !s_rainSeeded) return;
    unsigned char al = (unsigned char)(s_rainLevel * 110.0f);
    Color rain = { 188, 205, 230, al };
    for (int i = 0; i < JPN_RAIN_N; i++) {
        RainDrop *d = &s_rain[i];
        float dx = d->x - s_listener.x;
        float dz = d->z - s_listener.z;
        if (dx * dx + dz * dz > 34.0f * 34.0f) continue;
        /* M12 pulido: cubos de 2.5 cm a 48 m eran subpixel (A/B de capturas:
         * 0.08% de pixeles a lluvia 0.9); mas gruesos, mas largos, mas cerca
         * y mas opacos para que la lluvia se lea a velocidad */
        DrawCube((Vector3) { d->x, d->y, d->z }, 0.045f, 1.3f, 0.045f, rain);
    }
}


/* ---- J2/J3/J6: posiciones de carrera, duelo SP (TXR) y liga nocturna ----
 *
 * Todo autocontenido en japon.c: JaponSetListener ya recibe la posicion del
 * jugador cada frame, asi que el progreso del jugador se calcula aqui.
 * Ganchos para ALFA (documentados en japon.h):
 *   - J2: en el fin de vuelta de main.c, pasar
 *     Economy_OnLapComplete(lapTime, JaponRaceRank(pos.x, pos.z)).
 *   - J3/J6: dibujar las barras SP con JaponSpPlayer/JaponSpRival; la liga
 *     nocturna encadena duelos sola (resultado via JaponSpResult).
 */
static int s_spActive = 0;
static int s_spRivalIdx = -1;
static float s_spPlayer = 0.0f;
static float s_spRival = 0.0f;
static int s_spResult = 0;        /* 0 nada, 1 victoria, -1 derrota */
static float s_spCooldown = 0.0f;
static float s_spCloseT = 0.0f;
static int s_spLeague = 0;        /* duelos ganados en la liga */
static bool s_spNightBoost = false;

int JaponRaceTotal(void)
{
    return JPN_RIVAL_N + 1;
}

int JaponRaceRank(float x, float z)
{
    if (!s_rivalOn || !s_dataLoaded) return 1;
    RoadHit ph;
    RoadQuery(x, z, &ph);
    if (ph.idx < 0) return 1;
    float ps = ph.along;
    int rank = 1;
    float half = s_routeLen * 0.5f;
    for (int i = 0; i < JPN_RIVAL_N; i++) {
        float d = ps - s_rivalS[i];
        if (d > half) d -= s_routeLen;
        if (d < -half) d += s_routeLen;
        if (d < 0.0f) rank++;
    }
    return rank;
}

static float SpWrapGap(float playerS, float rivalS)
{
    float d = rivalS - playerS;
    float half = s_routeLen * 0.5f;
    if (d > half) d -= s_routeLen;
    if (d < -half) d += s_routeLen;
    return d;
}

static void SpStart(int idx)
{
    s_spActive = 1;
    s_spRivalIdx = idx;
    s_spPlayer = 100.0f;
    s_spRival = 100.0f;
    s_spResult = 0;
    s_spCloseT = 0.0f;
}

void JaponSpReset(void)
{
    s_spActive = 0;
    s_spRivalIdx = -1;
    s_spResult = 0;
    s_spCooldown = 0.0f;
    s_spLeague = 0;
}

bool JaponSpActive(void)
{
    return s_spActive && s_dataLoaded;
}

float JaponSpPlayer(void)
{
    return s_spPlayer;
}

float JaponSpRival(void)
{
    return s_spRival;
}

int JaponSpRivalIdx(void)
{
    return s_spRivalIdx;
}

/* 0 = sin resultado nuevo, 1 = duelo ganado, -1 = perdido (se consume) */
int JaponSpResult(void)
{
    int r = s_spResult;
    s_spResult = 0;
    return r;
}

int JaponSpLeagueWins(void)
{
    return s_spLeague;
}

static void SpTick(float dt, float playerS, float playerSpd)
{
    if (s_spCooldown > 0.0f) s_spCooldown -= dt;
    if (!s_rivalOn || !s_dataLoaded) {
        s_spActive = 0;
        return;
    }
    if (!s_spActive) {
        /* J6: liga nocturna — entre 21:00 y 24:00 los rivales empujan mas
         * y los duelos se encadenan con skill creciente */
        float hours = JaponGetTimeOfDay();
        s_spNightBoost = hours >= 21.0f;
        if (s_spCooldown <= 0.0f && playerSpd > 8.0f) {
            int best = -1;
            float bestGap = 1e9f;
            for (int i = 0; i < JPN_RIVAL_N; i++) {
                float gap = SpWrapGap(playerS, s_rivalS[i]);
                if (gap < 0.0f) gap = -gap;
                if (gap < 45.0f && gap < bestGap) {
                    bestGap = gap;
                    best = i;
                }
            }
            if (best >= 0) SpStart(best);
        }
        return;
    }
    float gap = SpWrapGap(playerS, s_rivalS[s_spRivalIdx]);
    float rate = 3.0f + 0.10f * fabsf(gap);
    if (s_spNightBoost) rate *= 1.35f;
    if (gap > 0.0f) {
        /* rival delante: si la brecha crece, el jugador pierde SP */
        s_spPlayer -= rate * dt;
        s_spRival += 1.2f * dt;
    } else {
        /* jugador delante: el rival cede SP */
        s_spRival -= rate * dt;
        s_spPlayer += 1.2f * dt;
    }
    if (s_spRival > 100.0f) s_spRival = 100.0f;
    if (s_spPlayer > 100.0f) s_spPlayer = 100.0f;
    if (fabsf(gap) < 8.0f) s_spCloseT += dt;
    else s_spCloseT = 0.0f;
    /* huida: >130 m de ventaja termina el duelo (gana el que escapa) */
    if (gap > 130.0f) {
        s_spPlayer = 0.0f;
    } else if (gap < -130.0f) {
        s_spRival = 0.0f;
    }
    if (s_spRival <= 0.0f || s_spPlayer <= 0.0f) {
        s_spResult = (s_spRival <= 0.0f) ? 1 : -1;
        if (s_spResult > 0) {
            s_spLeague++;
            if (s_spNightBoost && s_spLeague < 3) {
                /* el siguiente retador de la liga es mas rapido */
                s_rivalSkill[(s_spRivalIdx + 1) % JPN_RIVAL_N] += 0.04f;
            }
        }
        s_spActive = 0;
        s_spRivalIdx = -1;
        s_spCooldown = 8.0f;
    }
}

/* ---- J4: sprint punto-a-punto sobre la ruta ---- */
static bool s_sprintOn = false;
static float s_sprintS0 = 0.0f;
static float s_sprintS1 = 0.0f;

bool JaponSprintActive(void)
{
    return s_sprintOn && s_dataLoaded;
}

/* arranca un sprint de lenKm kilometros desde la posicion actual */
bool JaponSprintStart(float x, float z, float lenKm)
{
    if (!s_dataLoaded || s_routeN < 8) return false;
    RoadHit h;
    RoadQuery(x, z, &h);
    if (h.idx < 0) return false;
    s_sprintS0 = h.along;
    s_sprintS1 = WrapS(s_sprintS0 + lenKm * 1000.0f);
    s_sprintOn = true;
    return true;
}

void JaponSprintStop(void)
{
    s_sprintOn = false;
}

/* puertas de salida/meta del sprint (J4): postes + pancarta sobre la via,
 * dibujo dinamico mientras el sprint esta activo (barato, ~12 cubos) */
static void SprintGateDraw(void)
{
    if (!s_sprintOn || !s_dataLoaded) return;
    Vector3 pa, pb;
    float yawA, yawB;
    TrafficSample(s_sprintS0, 0, 0.0f, &pa, &yawA);
    TrafficSample(s_sprintS1, 0, 0.0f, &pb, &yawB);
    for (int k = 0; k < 2; k++) {
        Vector3 p = (k == 0) ? pa : pb;
        float yaw = (k == 0) ? yawA : yawB;
        float hx = cosf(yaw), hz = -sinf(yaw);
        float sGate = (k == 0) ? s_sprintS0 : s_sprintS1;
        float postR = 0.5f * (RouteHalfAtS(sGate, 1) + RouteHalfAtS(sGate, -1)) + 0.7f;
        Color postC = { 228, 230, 234, 255 };
        for (int side = -1; side <= 1; side += 2) {
            Vector3 q = { p.x + hx * postR * side,
                          JapHeightRaw(p.x + hx * postR * side,
                                       p.z + hz * postR * side),
                          p.z + hz * postR * side };
            DrawCube((Vector3) { q.x, q.y + 2.6f, q.z }, 0.22f, 5.2f, 0.22f,
                     postC);
        }
        float bx = p.x, bz = p.z;
        float by = JapHeightRaw(p.x, p.z) + 5.45f;
        Color banC = (k == 0) ? (Color) { 40, 190, 220, 255 }
                              : (Color) { 235, 130, 30, 255 };
        rlPushMatrix();
        rlTranslatef(bx, by, bz);
        rlRotatef(yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
        DrawCube((Vector3) { 0.0f, 0.0f, 0.0f }, 2.0f * postR + 0.5f, 0.75f,
                 0.10f, banC);
        if (k == 1) {
            /* cuadros de meta */
            for (int sq = 0; sq < 6; sq++) {
                DrawCube((Vector3) { -postR + 1.0f + 1.1f * (float)sq, 0.0f,
                                     0.06f }, 0.55f, 0.45f, 0.02f,
                         (Color) { 20, 20, 24, 255 });
            }
        }
        rlPopMatrix();
    }
}

/* progreso 0..1 del sprint para la posicion dada (-1 si no activo) */
float JaponSprintProgress(float x, float z)
{
    if (!s_sprintOn || !s_dataLoaded) return -1.0f;
    RoadHit h;
    RoadQuery(x, z, &h);
    if (h.idx < 0) return -1.0f;
    float d = SpWrapGap(s_sprintS0, h.along);
    float total = SpWrapGap(s_sprintS0, s_sprintS1);
    if (total <= 0.0f) return -1.0f;
    float p = d / total;
    if (p < 0.0f) p = 0.0f;
    if (p > 1.0f) p = 1.0f;
    return p;
}

/* ---- J5: puntuacion de drift (muestreo desde main.c, gancho documentado) ---- */
static float s_driftCur = 0.0f;
static float s_driftTotal = 0.0f;
static float s_driftChainT = 0.0f;

/* B7/#29: recompensa angulo x velocidad. vN normaliza la velocidad a 30
 * m/s; sin velocidad (llamada vieja) la tasa cae a la mitad, nunca a 0. */
void JaponDriftSampleEx(float driftAmount, float speed, float dt)
{
    if (dt <= 0.0f) return;
    if (driftAmount > 0.25f) {
        float vN = (speed <= 0.0f) ? 0.0f
                 : (speed > 30.0f ? 1.0f : speed / 30.0f);
        s_driftCur += driftAmount * (6.0f + 18.0f * vN) * dt;
        s_driftChainT += dt;
    } else if (s_driftCur > 0.0f) {
        float combo = 1.0f + 0.15f * (s_driftChainT > 10.0f ? 10.0f
                                                            : s_driftChainT);
        s_driftTotal += s_driftCur * combo;
        s_driftCur = 0.0f;
        s_driftChainT = 0.0f;
    }
}

void JaponDriftSample(float driftAmount, float dt)
{
    JaponDriftSampleEx(driftAmount, 0.0f, dt);
}

float JaponDriftScore(void)
{
    return s_driftTotal;
}

float JaponDriftCurrent(void)
{
    return s_driftCur;
}

void JaponDriftReset(void)
{
    s_driftCur = 0.0f;
    s_driftTotal = 0.0f;
    s_driftChainT = 0.0f;
}

/* ---- C6: efectos del coche (marcas de neumatico + polvo) ---- */
#define JPN_SKID_N 512
#define JPN_DUST_N 64

typedef struct {
    float x, z, y;
    float strength;
    float age;
} SkidMark;

typedef struct {
    float x, z, y;
    float t;
} DustPuff;

static SkidMark s_skid[JPN_SKID_N];
static int s_skidHead = 0;
static int s_skidCount = 0;
static DustPuff s_dust[JPN_DUST_N];
static int s_dustHead = 0;

void JaponSkidAdd(float x, float z, float strength)
{
    if (!s_dataLoaded || strength <= 0.01f) return;
    SkidMark *m = &s_skid[s_skidHead];
    m->x = x;
    m->z = z;
    m->y = JapGroundY(x, z) + 0.03f;
    m->strength = strength > 1.0f ? 1.0f : strength;
    m->age = 0.0f;
    s_skidHead = (s_skidHead + 1) % JPN_SKID_N;
    if (s_skidCount < JPN_SKID_N) s_skidCount++;
}

void JaponDustAdd(float x, float z)
{
    if (!s_dataLoaded) return;
    DustPuff *d = &s_dust[s_dustHead];
    d->x = x;
    d->z = z;
    d->y = JapGroundY(x, z) + 0.35f;
    d->t = 0.0f;
    s_dustHead = (s_dustHead + 1) % JPN_DUST_N;
}

int JaponSkidCount(void)
{
    return s_dataLoaded ? s_skidCount : 0;
}

static void EffectsTick(float dt)
{
    if (!s_dataLoaded) return;
    for (int i = 0; i < JPN_SKID_N; i++) {
        s_skid[i].age += dt;
    }
    for (int i = 0; i < JPN_DUST_N; i++) {
        if (s_dust[i].t > 0.0f || s_dust[i].y != 0.0f) s_dust[i].t += dt;
    }
}

static void EffectsDraw(void)
{
    for (int i = 0; i < JPN_SKID_N; i++) {
        if (s_skid[i].age > 12.0f) continue;
        float fade = 1.0f - s_skid[i].age / 12.0f;
        unsigned char al = (unsigned char)(150.0f * s_skid[i].strength * fade);
        if (al < 4) continue;
        rlPushMatrix();
        rlTranslatef(s_skid[i].x, s_skid[i].y, s_skid[i].z);
        rlRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        DrawCircle3D((Vector3) { 0.0f, 0.0f, 0.0f }, 0.17f,
                     (Vector3) { 0.0f, 0.0f, 1.0f }, 0.0f,
                     (Color) { 18, 16, 16, al });
        rlPopMatrix();
    }
    for (int i = 0; i < JPN_DUST_N; i++) {
        if (s_dust[i].t <= 0.0f || s_dust[i].t > 1.4f) continue;
        float k = s_dust[i].t / 1.4f;
        float r = 0.4f + 1.6f * k;
        unsigned char al = (unsigned char)(110.0f * (1.0f - k));
        if (al < 4) continue;
        rlPushMatrix();
        rlTranslatef(s_dust[i].x, s_dust[i].y + 0.5f * k, s_dust[i].z);
        rlRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        DrawCircle3D((Vector3) { 0.0f, 0.0f, 0.0f }, r,
                     (Vector3) { 0.0f, 0.0f, 1.0f }, 0.0f,
                     (Color) { 178, 160, 132, al });
        rlPopMatrix();
    }
}

static float GClamp01(float t)
{
    return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
}

static void Lerp3(const unsigned char a[3], const unsigned char b[3], float t,
                  unsigned char out[3])
{
    for (int k = 0; k < 3; k++) {
        float v = (float)a[k] + ((float)b[k] - (float)a[k]) * t;
        out[k] = (unsigned char)(v + 0.5f);
    }
}

void JaponSkyPalette(float hours, Color *sky, Color *ambient, float *night)
{
    static const unsigned char SKY_NIGHT[3] = { 8, 11, 24 };
    static const unsigned char SKY_DAWN[3] = { 232, 150, 96 };
    static const unsigned char SKY_DAY[3] = { 135, 206, 235 };
    static const unsigned char SKY_GOLD[3] = { 252, 164, 84 };
    static const unsigned char SKY_DUSK[3] = { 86, 58, 92 };
    static const unsigned char AMB_NIGHT[3] = { 70, 78, 118 };
    static const unsigned char AMB_DAWN[3] = { 214, 176, 152 };
    static const unsigned char AMB_DAY[3] = { 255, 255, 255 };
    static const unsigned char AMB_GOLD[3] = { 244, 198, 148 };
    static const unsigned char AMB_DUSK[3] = { 148, 128, 152 };
    /* 8 paradas horarias (7 tramos); tras las 21:00 noche fija */
    static const float HS[8] = { 0.0f, 5.0f, 6.5f, 8.0f, 16.5f, 18.0f, 19.5f,
                                 21.0f };
    static const unsigned char *SKYS[8] = { SKY_NIGHT, SKY_NIGHT, SKY_DAWN,
                                            SKY_DAY,   SKY_DAY,   SKY_GOLD,
                                            SKY_DUSK,  SKY_NIGHT };
    static const unsigned char *AMBS[8] = { AMB_NIGHT, AMB_NIGHT, AMB_DAWN,
                                            AMB_DAY,   AMB_DAY,   AMB_GOLD,
                                            AMB_DUSK,  AMB_NIGHT };
    static const float NIGHTS[8] = { 1.0f, 1.0f, 0.5f, 0.0f,
                                     0.0f, 0.35f, 0.8f, 1.0f };
    if (hours < 0.0f) hours = 0.0f;
    if (hours >= 24.0f) hours -= 24.0f;
    int seg = 0;
    while (seg < 7 && hours >= HS[seg + 1]) seg++;
    float t = (seg == 7)
                  ? 1.0f
                  : (hours - HS[seg]) / (HS[seg + 1] - HS[seg]);
    int seg2 = seg < 7 ? seg + 1 : 7;
    unsigned char sk[3], am[3];
    Lerp3(SKYS[seg], SKYS[seg2], t, sk);
    Lerp3(AMBS[seg], AMBS[seg2], t, am);
    float nf = NIGHTS[seg] + (NIGHTS[seg2] - NIGHTS[seg]) * t;
    if (sky) {
        /* M12 pulido: con lluvia el cielo se tapa (gris cubierto); va en
         * ClearBackground y en el objetivo de la bruma horneada, visible
         * tambien en el renderer software del sandbox */
        float rl = s_rainLevel * 0.65f;
        sky->r = (unsigned char)(sk[0] + (152.0f - sk[0]) * rl);
        sky->g = (unsigned char)(sk[1] + (158.0f - sk[1]) * rl);
        sky->b = (unsigned char)(sk[2] + (168.0f - sk[2]) * rl);
        sky->a = 255;
    }
    if (ambient) {
        /* M12 pulido: con lluvia el ambiente se apaga y enfria un poco
         * (el sol no atraviesa el frente); sin esto el mundo sigue leyendo
         * "dia soleado" con lluvia a 0.7 y la transicion no se percibe */
        float wet = 1.0f - 0.25f * s_rainLevel;
        ambient->r = (unsigned char)(am[0] * wet);
        ambient->g = (unsigned char)(am[1] * (wet * 0.99f + 0.01f));
        ambient->b = (unsigned char)(am[2] * (wet * 0.96f + 0.04f));
        ambient->a = 255;
    }
    if (night) *night = nf;
}

float JaponGetTimeOfDay(void)
{
    return s_timeOfDay;
}

void JaponSetTimeOfDay(float hours)
{
    /* la niebla esta horneada: cambiar de franja (cuanto de 15 min) invalida.
     * El guard anterior (-999) trataba la PRIMERA llamada como sin cambio y
     * el primer horneado quedaba pegado a la hora del default aunque se
     * pidiera otra: comparar contra el cubo del valor previo (el default en
     * la primera llamada, que es lo que hornea JaponBuild). */
    static int lastBucket = -2000000000;
    if (lastBucket == -2000000000) lastBucket = (int)(s_timeOfDay * 4.0f);
    while (hours < 0.0f) hours += 24.0f;
    while (hours >= 24.0f) hours -= 24.0f;
    int bucket = (int)(hours * 4.0f);
    if (bucket != lastBucket) s_envVersion++;
    lastBucket = bucket;
    s_timeOfDay = hours;
    if (s_bldShaderLoaded && s_bldNightLoc >= 0) {
        float nf = 0.0f;
        JaponSkyPalette(s_timeOfDay, NULL, NULL, &nf);
        SetShaderValue(s_bldShader, s_bldNightLoc, &nf, SHADER_UNIFORM_FLOAT);
    }
}

void JaponAdvanceTime(float hoursDelta)
{
    JaponSetTimeOfDay(s_timeOfDay + hoursDelta);
}

void JaponSetClockAuto(bool on)
{
    s_clockAuto = on;
}

bool JaponClockAuto(void)
{
    return s_clockAuto;
}

Color JaponGetSkyColor(void)
{
    Color sky;
    JaponSkyPalette(s_timeOfDay, &sky, NULL, NULL);
    return sky;
}

float JaponGetNightFactor(void)
{
    float nf;
    JaponSkyPalette(s_timeOfDay, NULL, NULL, &nf);
    return nf;
}

bool JaponIsNight(void)
{
    return JaponGetNightFactor() >= 0.6f;
}

static Color FogColor(float x, float z)
{
    float dx = x - s_listener.x;
    float dz = z - s_listener.z;
    float d = sqrtf(dx * dx + dz * dz);
    float t = (d - 60.0f) / (s_fogDist - 60.0f);
    /* niebla perceptible: densidad extra en montaña alta y lluvia; la altura
     * es la del VERTICE (no del oyente) para que el horneado por franjas sea
     * consistente mientras se conduce */
    if (JapHeightRaw(x, z) > 650.0f) t *= 1.25f;
    /* M12 pulido: 0.45 no se percibia dentro de la distancia de dibujado
     * (A/B de capturas: 0.08% de pixeles con lluvia 0.9); con 0.95 la
     * distancia se cierra de forma visible al llover */
    t *= 1.0f + 0.95f * s_rainLevel;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    Color sky = JaponGetSkyColor();
    /* el fundido a cielo puro de noche es negro y no se lee como niebla:
     * el objetivo es una BRUMA CLARA (la multiplica el tinte nocturno del
     * material y queda como velo azul mas claro que el terreno apagado) */
    Color bruma = { 196, 204, 224, 255 };
    Color objetivo = {
        (unsigned char)(sky.r * 0.15f + bruma.r * 0.85f),
        (unsigned char)(sky.g * 0.15f + bruma.g * 0.85f),
        (unsigned char)(sky.b * 0.15f + bruma.b * 0.85f),
        255
    };
    Color ground = { 255, 255, 255, 255 };
    ground.r = (unsigned char)(ground.r + (objetivo.r - ground.r) * t);
    ground.g = (unsigned char)(ground.g + (objetivo.g - ground.g) * t);
    ground.b = (unsigned char)(ground.b + (objetivo.b - ground.b) * t);
    return ground;
}

static Color GroundColorH(float x, float z, float h, float slope);

static void MeshComputeNormalsFlat(Mesh *mesh)
{
    int tris = mesh->triangleCount;
    float *normals = (float *)RL_CALLOC((size_t)mesh->vertexCount * 3, sizeof(float));
    for (int t = 0; t < tris; t++) {
        int i0 = mesh->indices[t * 3 + 0];
        int i1 = mesh->indices[t * 3 + 1];
        int i2 = mesh->indices[t * 3 + 2];
        float ax = mesh->vertices[i1 * 3 + 0] - mesh->vertices[i0 * 3 + 0];
        float ay = mesh->vertices[i1 * 3 + 1] - mesh->vertices[i0 * 3 + 1];
        float az = mesh->vertices[i1 * 3 + 2] - mesh->vertices[i0 * 3 + 2];
        float bx = mesh->vertices[i2 * 3 + 0] - mesh->vertices[i0 * 3 + 0];
        float by = mesh->vertices[i2 * 3 + 1] - mesh->vertices[i0 * 3 + 1];
        float bz = mesh->vertices[i2 * 3 + 2] - mesh->vertices[i0 * 3 + 2];
        float nx = ay * bz - az * by;
        float ny = az * bx - ax * bz;
        float nz = ax * by - ay * bx;
        for (int k = 0; k < 3; k++) {
            int i = mesh->indices[t * 3 + k];
            normals[i * 3 + 0] += nx;
            normals[i * 3 + 1] += ny;
            normals[i * 3 + 2] += nz;
        }
    }
    for (int i = 0; i < mesh->vertexCount; i++) {
        float nx = normals[i * 3 + 0], ny = normals[i * 3 + 1], nz = normals[i * 3 + 2];
        float len = sqrtf(nx * nx + ny * ny + nz * nz);
        if (len > 1e-9f) {
            normals[i * 3 + 0] = nx / len;
            normals[i * 3 + 1] = ny / len;
            normals[i * 3 + 2] = nz / len;
        } else {
            normals[i * 3 + 1] = 1.0f;
        }
    }
    mesh->normals = normals;
}

static void MB_Init(MeshBuilder *mb)
{
    mb->vCap = 8192;
    mb->iCap = 16384;
    mb->vCount = 0;
    mb->iCount = 0;
    mb->verts = (float *)RL_MALLOC(sizeof(float) * (size_t)mb->vCap * 3);
    mb->uvs = (float *)RL_MALLOC(sizeof(float) * (size_t)mb->vCap * 2);
    mb->colors = (unsigned char *)RL_MALLOC((size_t)mb->vCap * 4);
    mb->indices = (unsigned short *)RL_MALLOC(sizeof(unsigned short) * (size_t)mb->iCap);
}

static void MB_GrowV(MeshBuilder *mb, int need)
{
    if (mb->vCount + need <= mb->vCap) return;
    while (mb->vCap < mb->vCount + need) mb->vCap *= 2;
    mb->verts = (float *)realloc(mb->verts, sizeof(float) * (size_t)mb->vCap * 3);
    mb->uvs = (float *)realloc(mb->uvs, sizeof(float) * (size_t)mb->vCap * 2);
    mb->colors = (unsigned char *)realloc(mb->colors, (size_t)mb->vCap * 4);
}

static void MB_GrowI(MeshBuilder *mb, int need)
{
    if (mb->iCount + need <= mb->iCap) return;
    while (mb->iCap < mb->iCount + need) mb->iCap *= 2;
    mb->indices = (unsigned short *)realloc(mb->indices, sizeof(unsigned short) * (size_t)mb->iCap);
}

static int MB_VertUV(MeshBuilder *mb, float x, float y, float z, float u, float v, Color c)
{
    MB_GrowV(mb, 1);
    int i = mb->vCount++;
    mb->verts[i * 3 + 0] = x;
    mb->verts[i * 3 + 1] = y;
    mb->verts[i * 3 + 2] = z;
    mb->uvs[i * 2 + 0] = u;
    mb->uvs[i * 2 + 1] = v;
    Color f = FogColor(x, z);
    mb->colors[i * 4 + 0] = (unsigned char)(c.r * f.r / 255);
    mb->colors[i * 4 + 1] = (unsigned char)(c.g * f.g / 255);
    mb->colors[i * 4 + 2] = (unsigned char)(c.b * f.b / 255);
    mb->colors[i * 4 + 3] = s_mbAlpha ? (unsigned char)s_mbAlpha : 255;
    return i;
}

static int MB_Vert(MeshBuilder *mb, float x, float y, float z, Color c)
{
    return MB_VertUV(mb, x, y, z, 0.0f, 0.0f, c);
}

static void MB_Tri(MeshBuilder *mb, int a, int b, int c)
{
    MB_GrowI(mb, 3);
    mb->indices[mb->iCount++] = (unsigned short)a;
    mb->indices[mb->iCount++] = (unsigned short)b;
    mb->indices[mb->iCount++] = (unsigned short)c;
}

static void MB_AddBox(MeshBuilder *mb, float cx, float cy, float cz,
                      float hx, float hy, float hz, float u, float v, Color c)
{
    static const float kN[6][3] = {
        { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 }
    };
    static const float kU[6][3] = {
        { 0, 0, -1 }, { 0, 0, 1 }, { 0, 0, 1 }, { 1, 0, 0 }, { 1, 0, 0 }, { -1, 0, 0 }
    };
    static const float kV[6][3] = {
        { 0, 1, 0 }, { 0, 1, 0 }, { 1, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, { 0, 1, 0 }
    };
    for (int f = 0; f < 6; f++) {
        float nx = kN[f][0], ny = kN[f][1], nz = kN[f][2];
        float ux = kU[f][0], uy = kU[f][1], uz = kU[f][2];
        float vx = kV[f][0], vy = kV[f][1], vz = kV[f][2];
        float hn = fabsf(nx) * hx + fabsf(ny) * hy + fabsf(nz) * hz;
        float hu = fabsf(ux) * hx + fabsf(uy) * hy + fabsf(uz) * hz;
        float hv = fabsf(vx) * hx + fabsf(vy) * hy + fabsf(vz) * hz;
        int corner[4];
        const float sg[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
        for (int k = 0; k < 4; k++) {
            float px = cx + nx * hn + ux * hu * sg[k][0] + vx * hv * sg[k][1];
            float py = cy + ny * hn + uy * hu * sg[k][0] + vy * hv * sg[k][1];
            float pz = cz + nz * hn + uz * hu * sg[k][0] + vz * hv * sg[k][1];
            corner[k] = MB_VertUV(mb, px, py, pz, u, v, c);
        }
        MB_Tri(mb, corner[0], corner[1], corner[2]);
        MB_Tri(mb, corner[0], corner[2], corner[3]);
    }
}

static void MB_AddFace(MeshBuilder *mb, float cx, float cz, float y0, float y1,
                       float yaw, float hw, float u0, float u1, float v0, float v1,
                       Color c)
{
    float rx = cosf(yaw), rz = -sinf(yaw);
    int a = MB_VertUV(mb, cx - rx * hw, y0, cz - rz * hw, u0, v0, c);
    int b = MB_VertUV(mb, cx + rx * hw, y0, cz + rz * hw, u1, v0, c);
    int cc = MB_VertUV(mb, cx + rx * hw, y1, cz + rz * hw, u1, v1, c);
    int d = MB_VertUV(mb, cx - rx * hw, y1, cz - rz * hw, u0, v1, c);
    MB_Tri(mb, a, b, cc);
    MB_Tri(mb, a, cc, d);
}

static bool MB_Build(MeshBuilder *mb, Model *out)
{
    if (mb->iCount < 3) return false;
    Mesh mesh = { 0 };
    mesh.vertexCount = mb->vCount;
    mesh.triangleCount = mb->iCount / 3;
    mesh.vertices = mb->verts;
    mesh.texcoords = mb->uvs;
    mesh.colors = mb->colors;
    mesh.indices = mb->indices;
    MeshComputeNormalsFlat(&mesh);
    UploadMesh(&mesh, false);
    *out = LoadModelFromMesh(mesh);
    return true;
}

static void PushSign(int i, int kind, int cap)
{
    if (s_signN >= cap) return;
    int a = i > 8 ? i - 8 : 0;
    int b = i + 8 < s_routeN ? i + 8 : s_routeN - 1;
    float tx = s_routeP[i + 1 < s_routeN ? i + 1 : i].x -
               s_routeP[i > 0 ? i - 1 : i].x;
    float tz = s_routeP[i + 1 < s_routeN ? i + 1 : i].y -
               s_routeP[i > 0 ? i - 1 : i].y;
    float ln = sqrtf(tx * tx + tz * tz);
    if (ln < 1e-6f) return;
    tx /= ln;
    tz /= ln;
    float rx = -tz, rz = tx;
    float Dx = s_routeP[b].x - 2.0f * s_routeP[i].x + s_routeP[a].x;
    float Dz = s_routeP[b].y - 2.0f * s_routeP[i].y + s_routeP[a].y;
    float dn = Dx * rx + Dz * rz;
    float sgn = (dn > 0.0f) ? -1.0f : 1.0f;
    float lat = RouteHalfIdx(i, sgn > 0.0f ? 1 : -1) + ((kind == 2) ? 2.2f : 1.6f);
    float x = s_routeP[i].x + rx * lat * sgn;
    float z = s_routeP[i].y + rz * lat * sgn;
    s_signs[s_signN].x = x;
    s_signs[s_signN].z = z;
    s_signs[s_signN].y = JapShoulderY(x, z);
    s_signs[s_signN].yaw = atan2f(-tx, -tz);
    s_signs[s_signN].kind = kind;
    s_signs[s_signN].dir = (dn > 0.0f) ? 1 : -1;
    s_signN++;
}

static void BuildSigns(void)
{
    int N = s_routeN;
    if (N < 16) return;
    float *turn = (float *)malloc(sizeof(float) * (size_t)N);
    if (!turn) return;
    /* ventanas en METROS: con la trazada remuestreada a 2 m los indices
     * puros encogian la base de estimacion 4x (heading +-8 m -> +-2 m) y
     * la curvatura salia ruidosa (215 senales vs ~100 recalibradas). Con
     * paso 8 m esto reproduce las ventanas originales (+-32 y +-8 m) */
    float stepS = s_routeS[N - 1] / (float)(N - 1);
    int w32 = (int)(32.0f / stepS + 0.5f);
    int w8 = (int)(8.0f / stepS + 0.5f);
    if (w32 < 1) w32 = 1;
    if (w8 < 1) w8 = 1;
    for (int i = 0; i < N; i++) {
        int a = i > w32 ? i - w32 : 0;
        int b = i + w32 < N ? i + w32 : N - 1;
        float dx = s_routeP[b].x - s_routeP[a].x;
        float dz = s_routeP[b].y - s_routeP[a].y;
        float ln = sqrtf(dx * dx + dz * dz);
        float ds = s_routeS[b] - s_routeS[a];
        if (ln < 1e-6f || ds < 1.0f) {
            turn[i] = 0.0f;
            continue;
        }
        int a2 = i > w8 ? i - w8 : 0;
        int b2 = i + w8 < N ? i + w8 : N - 1;
        float hx = s_routeP[b2].x - s_routeP[a2].x;
        float hz = s_routeP[b2].y - s_routeP[a2].y;
        float ang = atan2f(hx, hz) - atan2f(dx, dz);
        while (ang > 3.14159f) ang -= 2.0f * 3.14159f;
        while (ang < -3.14159f) ang += 2.0f * 3.14159f;
        turn[i] = ang / ds;
    }
    int cap = 768;
    s_signs = (SignDef *)malloc(sizeof(SignDef) * (size_t)cap);
    if (!s_signs) {
        free(turn);
        return;
    }
    s_signN = 0;
    float lastS = -1e9f;
    for (int i = w32; i + w32 < N; i++) {
        if (fabsf(turn[i]) < 1.0f / 80.0f) continue;
        if (s_routeS[i] - lastS < 14.0f) continue;
        lastS = s_routeS[i];
        PushSign(i, 1, cap);
    }
    float lastA = -1e9f;
    for (int i = w32; i + w32 < N; i++) {
        float at = fabsf(turn[i]);
        if (at < 1.0f / 130.0f) continue;
        if (at < fabsf(turn[i - w8]) || at < fabsf(turn[i + w8])) continue;
        if (s_routeS[i] - lastA < 60.0f) continue;
        lastA = s_routeS[i];
        PushSign(i, (at > 1.0f / 50.0f) ? 2 : 0, cap);
    }
    /* B7: velocidad aconsejada 40 en los apexes de las curvas mas cerradas
     * (el estimador de curvatura suaviza en ±4 vertices: umbral 1/60),
     * uno cada ~150 m de arco */
    {
        float lastH = -1e9f;
        for (int i = w32; i + w32 < N; i++) {
            float at = fabsf(turn[i]);
            if (at < 1.0f / 60.0f) continue;
            if (at < fabsf(turn[i - w8]) || at < fabsf(turn[i + w8])) continue;
            if (s_routeS[i] - lastH < 150.0f) continue;
            lastH = s_routeS[i];
            PushSign(i, 7, cap);
        }
    }
    free(turn);
    turn = NULL;

    /* B7: cartel de cumbre en el punto mas alto de la ruta */
    {
        int imax = -1;
        float hmax = -1e9f;
        for (int i = 8; i + 8 < N; i++) {
            float hh = JapHeightRaw(s_routeP[i].x, s_routeP[i].y);
            if (hh > hmax) {
                hmax = hh;
                imax = i;
            }
        }
        if (imax > 0) PushSign(imax, 6, cap);
    }

    /* B7: senaletica vertical de velocidad por zona y ceda en las
     * transiciones urbano<->rural de la ruta (50 en el nucleo, 60 al
     * salir, ceda el paso al entrar) */
    {
        float lastTrans = -1e9f;
        int prevUrban = -1;
        for (int i = 2; i + 2 < N; i++) {
            int ur = TrafficUrbanAt(s_routeP[i].x, s_routeP[i].y) ? 1 : 0;
            if (prevUrban < 0) {
                prevUrban = ur;
                continue;
            }
            if (ur == prevUrban) continue;
            if (s_routeS[i] - lastTrans < 40.0f) continue;
            lastTrans = s_routeS[i];
            if (ur) {
                PushSign(i, 3, cap);
                PushSign(i + 4 < N ? i + 4 : i, 4, cap);
            } else {
                PushSign(i, 5, cap);
            }
            prevUrban = ur;
        }
    }

    s_signChunkStart = (int *)malloc(sizeof(int) * (size_t)(JPN_SLOT_N + 1));
    s_signChunkItems = (int *)malloc(sizeof(int) * (size_t)(s_signN > 0 ? s_signN : 1));
    if (!s_signChunkStart || !s_signChunkItems) {
        free(s_signs);
        s_signs = NULL;
        s_signN = 0;
        free(s_signChunkStart);
        s_signChunkStart = NULL;
        free(s_signChunkItems);
        s_signChunkItems = NULL;
        return;
    }
    for (int k = 0; k <= JPN_SLOT_N; k++) s_signChunkStart[k] = 0;
    for (int k = 0; k < s_signN; k++) {
        int ci = (int)((s_signs[k].x - JPN_WIN_X0) / JPN_CHUNK_SIZE);
        int cj = (int)((s_signs[k].z - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
        if (ci < 0) ci = 0;
        if (cj < 0) cj = 0;
        if (ci >= JPN_CHUNK_N) ci = JPN_CHUNK_N - 1;
        if (cj >= JPN_CHUNK_N) cj = JPN_CHUNK_N - 1;
        s_signChunkStart[cj * JPN_CHUNK_N + ci + 1]++;
    }
    for (int k = 0; k < JPN_SLOT_N; k++) s_signChunkStart[k + 1] += s_signChunkStart[k];
    int *cursor = (int *)malloc(sizeof(int) * (size_t)JPN_SLOT_N);
    for (int k = 0; k < JPN_SLOT_N; k++) cursor[k] = s_signChunkStart[k];
    for (int k = 0; k < s_signN; k++) {
        int ci = (int)((s_signs[k].x - JPN_WIN_X0) / JPN_CHUNK_SIZE);
        int cj = (int)((s_signs[k].z - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
        if (ci < 0) ci = 0;
        if (cj < 0) cj = 0;
        if (ci >= JPN_CHUNK_N) ci = JPN_CHUNK_N - 1;
        if (cj >= JPN_CHUNK_N) cj = JPN_CHUNK_N - 1;
        s_signChunkItems[cursor[cj * JPN_CHUNK_N + ci]++] = k;
    }
    free(cursor);
}

/* M10: lamparas dinamicas de los semaforos (el ciclo vive en
 * JaponSignalPhase; solo se dibuja la lampara encendida con brillo) */
static void SignalDraw(void)
{
    if (s_signalN <= 0 || !s_dataLoaded) return;
    float t = (float)GetTime();
    for (int i = 0; i < s_signalN; i++) {
        float dx = s_signals[i].x - s_listener.x;
        float dz = s_signals[i].z - s_listener.z;
        if (dx * dx + dz * dz > 350.0f * 350.0f) continue;
        int ph = JaponSignalPhase(t, s_signals[i].dir);
        static const Color ON[3] = {
            { 255, 44, 30, 255 }, { 255, 200, 40, 255 }, { 70, 232, 92, 255 }
        };
        static const Color OFF[3] = {
            { 66, 22, 20, 255 }, { 74, 64, 22, 255 }, { 24, 66, 30, 255 }
        };
        float fx = -sinf(s_signals[i].yaw), fz = -cosf(s_signals[i].yaw);
        float lx = s_signals[i].x + fx * 0.20f;
        float lz = s_signals[i].z + fz * 0.20f;
        for (int k = 0; k < 3; k++) {
            float ly = s_signals[i].y + 4.85f - 0.30f * (float)k;
            DrawCube((Vector3) { lx, ly, lz }, 0.30f, 0.22f, 0.10f,
                     (ph == k) ? ON[k] : OFF[k]);
        }
    }
}

/* B7 (M12): spray de agua tras las ruedas de los coches NPC con lluvia
 * (rooster tails tenues): hace legible la marcha del trafico y los rivales
 * bajo tormenta; presupuesto 2 cubos por coche, cull 120 m */
static void SprayDraw(void)
{
    if (!s_dataLoaded || s_rainLevel < 0.45f) return;
    float k = (s_rainLevel - 0.45f) / 0.55f;
    unsigned char sa = (unsigned char)(22.0f + 56.0f * k);
    Color spray = { 208, 214, 220, sa };
    Color spray2 = { 208, 214, 220,
                     (unsigned char)(22.0f + 56.0f * k * 0.55f) };
    if (TrafficRunning()) {
        for (int i = 0; i < JPN_TRAFFIC_N; i++) {
            if (s_traffic[i].parked || s_traffic[i].spd < 6.0f) continue;
            float dx = s_traffic[i].pos.x - s_listener.x;
            float dz = s_traffic[i].pos.z - s_listener.z;
            if (dx * dx + dz * dz > 120.0f * 120.0f) continue;
            float sx = sinf(s_traffic[i].yaw), cz = cosf(s_traffic[i].yaw);
            rlPushMatrix();
            rlTranslatef(s_traffic[i].pos.x + sx * 2.4f,
                         s_traffic[i].pos.y + 0.30f,
                         s_traffic[i].pos.z + cz * 2.4f);
            rlRotatef(s_traffic[i].yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
            DrawCube((Vector3) { 0.0f, 0.0f, 0.0f }, 1.5f, 0.55f, 0.6f, spray);
            DrawCube((Vector3) { 0.0f, 0.45f, -0.8f }, 1.1f, 0.9f, 0.5f,
                     spray2);
            rlPopMatrix();
        }
    }
    if (s_rivalOn && s_dataLoaded) {
        for (int i = 0; i < JPN_RIVAL_N; i++) {
            if (s_rivalCar[i].absVel < 6.0f) continue;
            float dx = s_rivalCar[i].position.x - s_listener.x;
            float dz = s_rivalCar[i].position.z - s_listener.z;
            if (dx * dx + dz * dz > 120.0f * 120.0f) continue;
            float sx = sinf(s_rivalCar[i].yaw), cz = cosf(s_rivalCar[i].yaw);
            rlPushMatrix();
            rlTranslatef(s_rivalCar[i].position.x + sx * 2.4f,
                         s_rivalCar[i].position.y + 0.30f,
                         s_rivalCar[i].position.z + cz * 2.4f);
            rlRotatef(s_rivalCar[i].yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
            DrawCube((Vector3) { 0.0f, 0.0f, 0.0f }, 1.5f, 0.55f, 0.6f, spray);
            DrawCube((Vector3) { 0.0f, 0.45f, -0.8f }, 1.1f, 0.9f, 0.5f,
                     spray2);
            rlPopMatrix();
        }
    }
}

/* P2: flare aditivo de UNA farola (halo billboard que mira al oyente).
 * Solo tiene sentido de noche profunda (onF > 0.6, la receta de la
 * propuesta): blending aditivo como los flares de faros de car.c,
 * restaurando RL_BLEND_ALPHA al salir. 2 quads por lampara activa
 * (interior brillante + exterior suave), fundido por distancia al
 * oyente (presupuesto Celeron). Publico para el QA numerico de
 * tools/farola_flare_qa.c. */
void JaponLampFlareDraw(Vector3 lamp, Vector3 listener, float onF)
{
    float dx = listener.x - lamp.x, dy = listener.y - lamp.y,
          dz = listener.z - lamp.z;
    float dl = sqrtf(dx * dx + dy * dy + dz * dz) + 1e-6f;
    if (dl >= 150.0f) return;
    float fl = (onF - 0.6f) / 0.4f * (1.0f - dl / 150.0f);
    if (fl <= 0.01f) return;
    if (fl > 1.0f) fl = 1.0f;
    float inv = 1.0f / dl;
    dx *= inv; dy *= inv; dz *= inv;
    /* billboard: normal del plano (+Y) girada a yaw=atan2(dx,dz) y
     * pitch=acos(dy) para mirar al oyente (T*Ry*Rx*(0,1,0) = dir) */
    float yaw = atan2f(dx, dz) * RAD2DEG;
    float pitch = acosf(dy) * RAD2DEG;
    rlSetBlendMode(RL_BLEND_ADDITIVE);
    rlPushMatrix();
    rlTranslatef(lamp.x, lamp.y, lamp.z);
    rlRotatef(yaw, 0.0f, 1.0f, 0.0f);
    rlRotatef(pitch, 1.0f, 0.0f, 0.0f);
    DrawPlane((Vector3) { 0.0f, 0.0f, 0.0f }, (Vector2) { 1.7f, 1.7f },
              (Color) { 255, 224, 160, (unsigned char)(110.0f * fl) });
    DrawPlane((Vector3) { 0.0f, 0.0f, 0.0f }, (Vector2) { 4.2f, 4.2f },
              (Color) { 255, 200, 120, (unsigned char)(46.0f * fl) });
    rlPopMatrix();
    rlSetBlendMode(RL_BLEND_ALPHA);
}

/* M10: brillo nocturno de las farolas (el bulbo horneado se apaga con la
 * luz ambiental; de noche se superpone un cubo calido brillante).
 * M10xM12: con lluvia intensa de dia el ambiente se apaga (el sol no
 * atraviesa el frente) y las farolas se encienden igual. */
static void LampGlowDraw(void)
{
    if (s_furnN <= 0 || !s_dataLoaded) return;
    float nightF = 0.0f;
    JaponSkyPalette(s_timeOfDay, NULL, NULL, &nightF);
    float onF = nightF;
    if (s_rainLevel > 0.55f && onF < 0.55f) onF = 0.55f;
    if (onF <= 0.35f) return;
    for (int i = 0; i < s_furnN; i++) {
        if (s_furn[i].kind != 0) continue;
        float dx = s_furn[i].x - s_listener.x;
        float dz = s_furn[i].z - s_listener.z;
        if (dx * dx + dz * dz > 300.0f * 300.0f) continue;
        DrawCube((Vector3) { s_furn[i].x, s_furn[i].y + 4.72f, s_furn[i].z },
                 0.52f, 0.22f, 0.52f, (Color) { 255, 240, 190, 255 });
        /* P2: halo aditivo de noche profunda (receta de la propuesta) */
        if (onF > 0.6f)
            JaponLampFlareDraw(
                (Vector3) { s_furn[i].x, s_furn[i].y + 4.72f, s_furn[i].z },
                s_listener, onF);
        /* charco de luz en el suelo: quad horizontal calido, la pieza que
         * hace la farola PERCEPTIBLE de noche (budget: 1 quad por lampara
         * en 300 m, sin shaders ni passes extra) */
        Color pool = { 255, 208, 128,
                       (unsigned char)(88.0f * onF + 24.0f) };
        DrawPlane((Vector3) { s_furn[i].x, s_furn[i].y + 0.10f, s_furn[i].z },
                  (Vector2) { 15.0f, 15.0f }, pool);
    }
}

/* B7: reflectantes de la linea central (cat's eyes) — cubos calidos
 * pequeños que solo se dibujan de noche/con tormenta, cerca del oyente;
 * hacen legible el trazado a faros como las farolas hacen el pueblo */
static void StudsDraw(void)
{
    if (!s_dataLoaded || s_routeN < 16) return;
    float nightF = 0.0f;
    JaponSkyPalette(s_timeOfDay, NULL, NULL, &nightF);
    float onF = nightF;
    if (s_rainLevel > 0.55f && onF < 0.55f) onF = 0.55f;
    if (onF <= 0.35f) return;
    for (int i = 1; i < s_routeN; i++) {
        if ((int)(s_routeS[i] / 20.0f) == (int)(s_routeS[i - 1] / 20.0f))
            continue;
        float dx = s_routeP[i].x - s_listener.x;
        float dz = s_routeP[i].y - s_listener.z;
        if (dx * dx + dz * dz > 250.0f * 250.0f) continue;
        float nx, nz;
        SideNormal(i, &nx, &nz);
        float x = s_routeP[i].x + nx * 0.12f;
        float z = s_routeP[i].y + nz * 0.12f;
        DrawCube((Vector3) { x, JapRoadSurf(x, z) + 0.07f,
                             z },
                 0.18f, 0.09f, 0.18f,
                 (Color) { 255, 214, 150, 255 });
        /* halo nocturno: hace el reflectante legible a distancia */
        DrawCube((Vector3) { x, JapRoadSurf(x, z) + 0.07f,
                             z },
                 0.30f, 0.16f, 0.30f,
                 (Color) { 214, 168, 108, 255 });
    }
}

/* B7: reflectantes ambar en el guardarraya (solo de noche/con tormenta,
 * cerca del oyente): legibilidad del trazado en curvas a faros, como los
 * studs de la linea central hacen con el eje */
static void RailsReflectDraw(void)
{
    if (!s_dataLoaded || s_routeN < 16) return;
    float nightF = 0.0f;
    JaponSkyPalette(s_timeOfDay, NULL, NULL, &nightF);
    float onF = nightF;
    if (s_rainLevel > 0.55f && onF < 0.55f) onF = 0.55f;
    if (onF <= 0.35f) return;
    for (int i = 1; i < s_routeN; i++) {
        if ((int)(s_routeS[i] / 24.0f) == (int)(s_routeS[i - 1] / 24.0f))
            continue;
        for (int side = -1; side <= 1; side += 2) {
            unsigned char bit = side < 0 ? 1u : 2u;
            if (!(s_routeWall[i] & bit)) continue;
            float dx = s_routeP[i].x - s_listener.x;
            float dz = s_routeP[i].y - s_listener.z;
            if (dx * dx + dz * dz > 250.0f * 250.0f) continue;
            float nx, nz;
            SideNormal(i, &nx, &nz);
            float h = RouteHalfIdx(i, side);
            float x = s_routeP[i].x + nx * h * side;
            float z = s_routeP[i].y + nz * h * side;
            float y = JapShoulderY(x, z) + 0.62f;
            DrawCube((Vector3) { x, y, z }, 0.10f, 0.12f, 0.10f,
                     (Color) { 255, 150, 60, 255 });
            DrawCube((Vector3) { x, y, z }, 0.20f, 0.20f, 0.20f,
                     (Color) { 190, 110, 40, 255 });
        }
    }
}

/* B7: reflectantes rojos en los postes delineadores de curva (r < 40 m,
 * seleccion identica a su horneado): los hace visibles a faros de noche,
 * como los reflectantes ambar hacen al guardarraya */
static void DelinReflectDraw(void)
{
    if (!s_dataLoaded || s_routeN < 16) return;
    float nightF = 0.0f;
    JaponSkyPalette(s_timeOfDay, NULL, NULL, &nightF);
    float onF = nightF;
    if (s_rainLevel > 0.55f && onF < 0.55f) onF = 0.55f;
    if (onF <= 0.35f) return;
    for (int i = 2; i + 3 < s_routeN; i++) {
        if ((int)(s_routeS[i] / 12.0f) == (int)(s_routeS[i - 1] / 12.0f))
            continue;
        float ax = s_routeP[i - 2].x, az = s_routeP[i - 2].y;
        float bx = s_routeP[i + 2].x, bz = s_routeP[i + 2].y;
        float chL = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
        if (chL < 1e-4f) continue;
        float Dx = s_routeP[i + 2].x - 2.0f * s_routeP[i].x + ax;
        float Dz = s_routeP[i + 2].y - 2.0f * s_routeP[i].y + az;
        float Dl = sqrtf(Dx * Dx + Dz * Dz);
        if (Dl < 1e-5f) continue;
        float r = chL * chL / (8.0f * Dl);
        if (r >= 40.0f) continue;
        float nx, nz;
        SideNormal(i, &nx, &nz);
        float dn = (Dx * nx + Dz * nz) / Dl;
        int side = (dn > 0.0f) ? -1 : 1;
        float h = RouteHalfIdx(i, side);
        float dx = s_routeP[i].x - s_listener.x;
        float dz = s_routeP[i].y - s_listener.z;
        if (dx * dx + dz * dz > 250.0f * 250.0f) continue;
        float x = s_routeP[i].x + nx * (h + 0.55f) * side;
        float z = s_routeP[i].y + nz * (h + 0.55f) * side;
        float y = JapRoadSurf(x, z) + 0.71f;
        DrawCube((Vector3) { x, y, z }, 0.07f, 0.09f, 0.07f,
                 (Color) { 255, 70, 55, 255 });
        DrawCube((Vector3) { x, y, z }, 0.16f, 0.16f, 0.16f,
                 (Color) { 170, 50, 40, 255 });
    }
}

/* B7: reflejo calido de las farolas en los charcos (noche/con tormenta,
 * cerca del oyente): el agua devuelve la luz de la lampara que el asfalto
 * seco difumina; replica la seleccion de charcos del horneado (cubo >= 2,
 * hash s*5.13, presencia hp&3==1) y solo brilla si hay farola a < 8 m */
static void PuddleGlowDraw(void)
{
    if (!s_dataLoaded || s_routeN < 16 || s_furnN <= 0) return;
    if ((int)(s_rainLevel * 4.0f) < 2) return;
    float nightF = 0.0f;
    JaponSkyPalette(s_timeOfDay, NULL, NULL, &nightF);
    float onF = nightF;
    if (s_rainLevel > 0.55f && onF < 0.55f) onF = 0.55f;
    if (onF <= 0.35f) return;
    unsigned char ga = (unsigned char)(80.0f * onF);
    if (ga < 8) return;
    Color glow = { 255, 200, 120, ga };
    for (int i = 2; i + 2 < s_routeN; i++) {
        if ((int)(s_routeS[i] / 13.0f) == (int)(s_routeS[i - 1] / 13.0f))
            continue;
        unsigned int hp = (unsigned int)(s_routeS[i] * 5.13f);
        if ((hp & 3u) != 1u) continue;
        float dx = s_routeP[i].x - s_listener.x;
        float dz = s_routeP[i].y - s_listener.z;
        if (dx * dx + dz * dz > 250.0f * 250.0f) continue;
        float nx, nz;
        SideNormal(i, &nx, &nz);
        float Dx = s_routeP[i + 2].x - 2.0f * s_routeP[i].x +
                   s_routeP[i - 2].x;
        float Dz = s_routeP[i + 2].y - 2.0f * s_routeP[i].y +
                   s_routeP[i - 2].y;
        float Dl = sqrtf(Dx * Dx + Dz * Dz);
        if (Dl < 1e-5f) continue;
        float dn = (Dx * nx + Dz * nz) / Dl;
        int side = (dn > 0.0f) ? -1 : 1;
        float h = RouteHalfIdx(i, side);
        float off5 = ((float)((hp >> 4) & 7u) / 7.0f * 2.0f - 1.0f) *
                     (h - 1.4f);
        float pa5 = 0.8f + (float)((hp >> 8) & 3u) * 0.5f;
        float pb5 = 0.5f + (float)((hp >> 12) & 3u) * 0.4f;
        float cx5 = s_routeP[i].x + nx * off5;
        float cz5 = s_routeP[i].y + nz * off5;
        int lamp = -1;
        for (int f = 0; f < s_furnN && lamp < 0; f++) {
            if (s_furn[f].kind != 0) continue;
            float lx = s_furn[f].x - cx5, lz = s_furn[f].z - cz5;
            if (lx * lx + lz * lz < 64.0f) lamp = f;
        }
        if (lamp < 0) continue;
        float tx5 = s_routeP[i + 2].x - s_routeP[i - 2].x;
        float tz5 = s_routeP[i + 2].y - s_routeP[i - 2].y;
        float tl5 = sqrtf(tx5 * tx5 + tz5 * tz5);
        if (tl5 < 1e-4f) continue;
        tx5 /= tl5;
        tz5 /= tl5;
        float sx = 2.0f * (pa5 * fabsf(tx5) + pb5 * fabsf(nx));
        float sz = 2.0f * (pa5 * fabsf(tz5) + pb5 * fabsf(nz));
        float y5 = JapRoadSurf(cx5, cz5) + 0.115f;
        DrawCube((Vector3) { cx5, y5, cz5 }, sx, 0.012f, sz, glow);
    }
}

/* M10: mobiliario urbano del pueblo del pie (farolas + tiendas) */
static void FurnitureBuild(void)
{
    free(s_furn);
    s_furn = NULL;
    s_furnN = 0;
    free(s_furnChunkStart);
    s_furnChunkStart = NULL;
    free(s_furnChunkItems);
    s_furnChunkItems = NULL;
    int cap = 768;
    s_furn = (FurnDef *)malloc(sizeof(FurnDef) * (size_t)cap);
    if (!s_furn) return;
    /* M10: mobiliario en AMBOS nucleos (pueblo del pie + pueblo OSM) */
    const float twc[2][3] = { { JPN_TOWN_X, JPN_TOWN_Z, JPN_TOWN_R },
                              { JPN_TOWN2_X, JPN_TOWN2_Z, JPN_TOWN2_R } };
    s_signalN = 0;
    for (int tn = 0; tn < 2; tn++) {
    float tcx = twc[tn][0], tcz = twc[tn][1], tcr = twc[tn][2];
    float lastLamp = -1e9f;
    float lastShop = -1e9f;
    float lastExtra = -1e9f;
    float lastSig = -1e9f;
    int side = 0;
    for (int i = 0; i < s_routeN && s_furnN < cap; i++) {
        float ddx = s_routeP[i].x - tcx;
        float ddz = s_routeP[i].y - tcz;
        if (ddx * ddx + ddz * ddz > tcr * tcr * 0.81f) continue;
        float ds = s_routeS[i] - lastLamp;
        if (ds >= 42.0f) {
            int a = i > 2 ? i - 2 : 0;
            int b = i + 2 < s_routeN ? i + 2 : s_routeN - 1;
            float tx = s_routeP[b].x - s_routeP[a].x;
            float tz = s_routeP[b].y - s_routeP[a].y;
            float ln = sqrtf(tx * tx + tz * tz);
            if (ln < 1e-6f) continue;
            tx /= ln;
            tz /= ln;
            side ^= 1;
            float lat = (side ? -1.0f : 1.0f) * (RouteHalfIdx(i, side ? -1 : 1) + 1.0f);
            float x = s_routeP[i].x - tz * lat;
            float z = s_routeP[i].y + tx * lat;
            s_furn[s_furnN].x = x;
            s_furn[s_furnN].z = z;
            s_furn[s_furnN].y = JapShoulderY(x, z);
            s_furn[s_furnN].kind = 0;
            s_furn[s_furnN].var = 0;
            s_furnN++;
            lastLamp = s_routeS[i];
        }
        /* M11: detalle menor urbano (basura/avisos cada ~55 m,
         * marquesinas cada ~260 m) sobre la acera */
        if (s_routeS[i] - lastExtra >= 55.0f) {
            unsigned int h = (unsigned int)(s_routeS[i] * 7.91f);
            float lat2 = 5.9f + (float)((h >> 6) & 0xF) / 15.0f * 1.3f;
            float side2 = ((h >> 10) & 1) ? -1.0f : 1.0f;
            float along2 = ((float)((h >> 14) & 0x3F) / 63.0f - 0.5f) * 24.0f;
            int j = i + (int)(along2 / 8.0f);
            if (j > 2 && j < s_routeN - 2) {
                int a2 = j - 2;
                int b2 = j + 2;
                float tx2 = s_routeP[b2].x - s_routeP[a2].x;
                float tz2 = s_routeP[b2].y - s_routeP[a2].y;
                float ln2 = sqrtf(tx2 * tx2 + tz2 * tz2);
                if (ln2 > 1e-6f) {
                    tx2 /= ln2;
                    tz2 /= ln2;
                    float x2 = s_routeP[j].x - tz2 * side2 * lat2;
                    float z2 = s_routeP[j].y + tx2 * side2 * lat2;
                    float dd2x = x2 - tcx, dd2z = z2 - tcz;
                    if (dd2x * dd2x + dd2z * dd2z <
                        tcr * tcr * 0.81f) {
                        unsigned int hk = (h >> 18) & 0xFF;
                        s_furn[s_furnN].x = x2;
                        s_furn[s_furnN].z = z2;
                        s_furn[s_furnN].y = JapShoulderY(x2, z2);
                        /* 45% basura, 35% aviso, 20% marquesina */
                        s_furn[s_furnN].kind = hk < 115 ? 2
                                               : (hk < 204 ? 3 : 4);
                        s_furn[s_furnN].var = (int)((h >> 2) & 3);
                        s_furnN++;
                        lastExtra = s_routeS[i];
                    }
                }
            }
        }
        /* M10: semaforo urbano cada ~380 m (lamparas dinamicas) */
        if (s_routeS[i] - lastSig >= 380.0f && s_signalN < JPN_SIGNAL_MAX) {
            int a3 = i > 2 ? i - 2 : 0;
            int b3 = i + 2 < s_routeN ? i + 2 : s_routeN - 1;
            float tx3 = s_routeP[b3].x - s_routeP[a3].x;
            float tz3 = s_routeP[b3].y - s_routeP[a3].y;
            float ln3 = sqrtf(tx3 * tx3 + tz3 * tz3);
            if (ln3 > 1e-6f) {
                tx3 /= ln3;
                tz3 /= ln3;
                float lat3 = RouteHalfIdx(i, -1) + 0.9f;
                float x3 = s_routeP[i].x + tz3 * lat3;
                float z3 = s_routeP[i].y - tx3 * lat3;
                float dd3x = x3 - tcx, dd3z = z3 - tcz;
                if (dd3x * dd3x + dd3z * dd3z <
                    tcr * tcr * 0.81f) {
                    s_furn[s_furnN].x = x3;
                    s_furn[s_furnN].z = z3;
                    s_furn[s_furnN].y = JapHeightRaw(x3, z3);
                    s_furn[s_furnN].kind = 5;
                    s_furn[s_furnN].var = s_signalN & 1;
                    s_furnN++;
                    s_signals[s_signalN].x = x3;
                    s_signals[s_signalN].y = s_furn[s_furnN - 1].y;
                    s_signals[s_signalN].z = z3;
                    s_signals[s_signalN].yaw = atan2f(-tx3, -tz3);
                    s_signals[s_signalN].dir = (s_signalN & 1) ? -1 : 1;
                    s_signalN++;
                    lastSig = s_routeS[i];
                }
            }
        }
        /* M10: pasos de cebra en los bordes de los nucleos urbanos */
        if (s_urban) {
            for (int ur = 0; ur < s_urbanN; ur++) {
                for (int edge = 0; edge < 2; edge++) {
                    float se = edge ? (s_urban[ur].s1 - 8.0f)
                                    : (s_urban[ur].s0 + 8.0f);
                    if (s_routeS[i] < se || s_routeS[i] >= se + 8.0f) continue;
                    if (s_furnN >= cap - 1) break;
                    Vector3 pw; float yw;
                    TrafficSample(se, 0, 0.0f, &pw, &yw);
                    s_furn[s_furnN].x = pw.x;
                    s_furn[s_furnN].z = pw.z;
                    s_furn[s_furnN].y = JapShoulderY(pw.x, pw.z);
                    s_furn[s_furnN].yaw = yw;
                    s_furn[s_furnN].kind = 6;
                    s_furn[s_furnN].var = 0;
                    s_furnN++;
                }
            }
        }
        if (s_routeS[i] - lastShop >= 165.0f) {
            unsigned int h = (unsigned int)(s_routeS[i] * 0.37f);
            float r0 = (float)((h >> 4) & 0xFF) / 255.0f;
            float r1 = (float)((h >> 12) & 0xFF) / 255.0f;
            float lat = 8.5f + r0 * 4.5f;
            float along = (r1 - 0.5f) * 30.0f;
            int j = i + (int)(along / 8.0f);
            if (j >= 0 && j < s_routeN) {
                int a = j > 2 ? j - 2 : 0;
                int b = j + 2 < s_routeN ? j + 2 : s_routeN - 1;
                float tx = s_routeP[b].x - s_routeP[a].x;
                float tz = s_routeP[b].y - s_routeP[a].y;
                float ln = sqrtf(tx * tx + tz * tz);
                if (ln > 1e-6f) {
                    tx /= ln;
                    tz /= ln;
                    float side2 = ((h >> 20) & 1) ? -1.0f : 1.0f;
                    float x = s_routeP[j].x - tz * side2 * lat;
                    float z = s_routeP[j].y + tx * side2 * lat;
                    float ddx2 = x - tcx, ddz2 = z - tcz;
                    if (ddx2 * ddx2 + ddz2 * ddz2 <
                        tcr * tcr * 0.81f) {
                        s_furn[s_furnN].x = x;
                        s_furn[s_furnN].z = z;
                        s_furn[s_furnN].y = JapShoulderY(x, z);
                        s_furn[s_furnN].kind = 1;
                        s_furn[s_furnN].var = (int)((h >> 8) & 3);
                        s_furnN++;
                        lastShop = s_routeS[i];
                    }
                }
            }
        }
    }
    }
    if (s_furnN == 0) {
        free(s_furn);
        s_furn = NULL;
        s_signalN = 0;
        return;
    }
    s_furnChunkStart = (int *)malloc(sizeof(int) * (size_t)(JPN_SLOT_N + 1));
    s_furnChunkItems = (int *)malloc(sizeof(int) * (size_t)s_furnN);
    if (!s_furnChunkStart || !s_furnChunkItems) {
        free(s_furn); s_furn = NULL; s_furnN = 0;
        free(s_furnChunkStart); s_furnChunkStart = NULL;
        free(s_furnChunkItems); s_furnChunkItems = NULL;
        return;
    }
    for (int k = 0; k <= JPN_SLOT_N; k++) s_furnChunkStart[k] = 0;
    for (int k = 0; k < s_furnN; k++) {
        int ci = (int)((s_furn[k].x - JPN_WIN_X0) / JPN_CHUNK_SIZE);
        int cj = (int)((s_furn[k].z - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
        if (ci < 0) ci = 0;
        if (cj < 0) cj = 0;
        if (ci >= JPN_CHUNK_N) ci = JPN_CHUNK_N - 1;
        if (cj >= JPN_CHUNK_N) cj = JPN_CHUNK_N - 1;
        s_furnChunkStart[cj * JPN_CHUNK_N + ci + 1]++;
    }
    for (int k = 0; k < JPN_SLOT_N; k++) s_furnChunkStart[k + 1] += s_furnChunkStart[k];
    int *cursor = (int *)malloc(sizeof(int) * (size_t)JPN_SLOT_N);
    for (int k = 0; k < JPN_SLOT_N; k++) cursor[k] = s_furnChunkStart[k];
    for (int k = 0; k < s_furnN; k++) {
        int ci = (int)((s_furn[k].x - JPN_WIN_X0) / JPN_CHUNK_SIZE);
        int cj = (int)((s_furn[k].z - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
        if (ci < 0) ci = 0;
        if (cj < 0) cj = 0;
        if (ci >= JPN_CHUNK_N) ci = JPN_CHUNK_N - 1;
        if (cj >= JPN_CHUNK_N) cj = JPN_CHUNK_N - 1;
        s_furnChunkItems[cursor[cj * JPN_CHUNK_N + ci]++] = k;
    }
    free(cursor);
    int shops = 0;
    for (int k = 0; k < s_furnN; k++) {
        if (s_furn[k].kind == 1) shops++;
    }
    printf("japon: mobiliario urbano %d piezas (%d tiendas, resto detalle M11)\n",
           s_furnN, shops);
}

/* Criterio (a) C3: la trazada de roads.bin viene con paso uniforme de 8 m
 * y TODO (ribbon, W-beam, fisica, walktest) la trata como polilinea de
 * cuerdas: en horquillas (r ~ 15-25 m) la cuerda de 8 m corta el arco
 * hasta 0.36 m y el asfalto y el guardarraya se ven facetados. Medido:
 * 9832 tramos con sagitta > 5 cm, peor 0.357 m (r = 22.5). Remuestrear en
 * carga con Catmull-Rom centripetal (C1, sin overshoot) a paso <= 2 m deja
 * la cuerda de 2 m bajo 5 cm para r >= 8 m y fisica/render/walktest
 * comparten la MISMA curva suave (el criterio (b) con tolerancia 0 sigue
 * cumplido porque ambos lados usan la misma polilinea). Campos por punto
 * (halves, wall, flags, mask) viajan del segmento origen; y se interpola
 * lineal dentro del segmento (igual que hacia JapRoadYHit antes). */
#define ROUTE_RESAMPLE_STEP 2.0f

static float CrDist(Vector2 a, Vector2 b)
{
    float dx = b.x - a.x, dy = b.y - a.y;
    return sqrtf(dx * dx + dy * dy);
}

static void CatmullRom2(Vector2 p0, Vector2 p1, Vector2 p2, Vector2 p3,
                        float u, float *ox, float *oz)
{
    /* Catmull-Rom no-uniforme con knots centripetales (alpha = 0.5) en
     * forma Hermite: reproduce rectas exactas, sin cusps ni overshoot con
     * espaciado irregular; en u=0/1 devuelve exactamente p1/p2. Validado
     * numerico: colineal exacta, desvio radial 0.012 m en circulo r=20
     * con paso 8 m, longitud +0.12% sobre la polilinea */
    float d01 = CrDist(p0, p1), d12 = CrDist(p1, p2), d23 = CrDist(p2, p3);
    if (d01 < 1e-6f) d01 = 1.0f;
    if (d12 < 1e-6f) d12 = 1.0f;
    if (d23 < 1e-6f) d23 = 1.0f;
    float s01 = sqrtf(d01), s12 = sqrtf(d12), s23 = sqrtf(d23);
    float m1x = (p2.x - p0.x) * (s12 / (s01 + s12));
    float m1y = (p2.y - p0.y) * (s12 / (s01 + s12));
    float m2x = (p3.x - p1.x) * (s12 / (s12 + s23));
    float m2y = (p3.y - p1.y) * (s12 / (s12 + s23));
    float u2 = u * u, u3 = u2 * u;
    float h00 = 2.0f * u3 - 3.0f * u2 + 1.0f;
    float h10 = u3 - 2.0f * u2 + u;
    float h01 = -2.0f * u3 + 3.0f * u2;
    float h11 = u3 - u2;
    *ox = h00 * p1.x + h10 * m1x + h01 * p2.x + h11 * m2x;
    *oz = h00 * p1.y + h10 * m1y + h01 * p2.y + h11 * m2y;
}

/* Remuestrea la ruta principal (roads.bin) a paso <= ROUTE_RESAMPLE_STEP
 * siguiendo la curva Catmull-Rom de la polilinea original. Sustituye los
 * arrays globales s_route*; los campos por punto viajan del segmento
 * origen (halves/wall/flags interpolados o copiados) y s_routeS se
 * recalcula como longitud de arco acumulada real. */
static void RouteResampleMain(void)
{
    int n = s_routeN;
    if (n < 4) return;
    float stepMax = 0.0f;
    for (int i = 0; i < n - 1; i++) {
        float d = CrDist(s_routeP[i], s_routeP[i + 1]);
        if (d > stepMax) stepMax = d;
    }
    if (stepMax <= ROUTE_RESAMPLE_STEP + 1e-3f) return;
    int cap = n * 8 + 16;
    Vector2 *P = (Vector2 *)malloc(sizeof(Vector2) * (size_t)cap);
    float *Y = (float *)malloc(sizeof(float) * (size_t)cap);
    float *S = (float *)malloc(sizeof(float) * (size_t)cap);
    float *HL = (float *)malloc(sizeof(float) * (size_t)cap);
    float *HR = (float *)malloc(sizeof(float) * (size_t)cap);
    unsigned char *W = (unsigned char *)malloc((size_t)cap);
    unsigned char *F = (unsigned char *)malloc((size_t)cap);
    if (!P || !Y || !S || !HL || !HR || !W || !F) {
        free(P); free(Y); free(S); free(HL); free(HR); free(W); free(F);
        return;
    }
    int m = 0;
    for (int i = 0; i < n - 1; i++) {
        float len = CrDist(s_routeP[i], s_routeP[i + 1]);
        if (len < 1e-4f) continue;
        int sub = (int)ceilf(len / ROUTE_RESAMPLE_STEP);
        if (sub < 1) sub = 1;
        Vector2 p0 = s_routeP[i > 0 ? i - 1 : 0];
        Vector2 p1 = s_routeP[i];
        Vector2 p2 = s_routeP[i + 1];
        Vector2 p3 = s_routeP[i + 2 < n ? i + 2 : n - 1];
        for (int k = 0; k < sub; k++) {
            if (m >= cap) break;
            float t = (float)k / (float)sub;
            float x, z;
            CatmullRom2(p0, p1, p2, p3, t, &x, &z);
            P[m].x = x;
            P[m].y = z;
            Y[m] = s_routeY[i] + (s_routeY[i + 1] - s_routeY[i]) * t;
            HL[m] = s_routeHalfL[i] +
                    (s_routeHalfL[i + 1] - s_routeHalfL[i]) * t;
            HR[m] = s_routeHalfR[i] +
                    (s_routeHalfR[i + 1] - s_routeHalfR[i]) * t;
            W[m] = s_routeWall[i];
            F[m] = s_routeFlags[i];
            S[m] = (m > 0) ? S[m - 1] + CrDist(P[m - 1], P[m]) : 0.0f;
            m++;
        }
    }
    if (m >= cap) m = cap - 1;
    P[m] = s_routeP[n - 1];
    Y[m] = s_routeY[n - 1];
    HL[m] = s_routeHalfL[n - 1];
    HR[m] = s_routeHalfR[n - 1];
    W[m] = s_routeWall[n - 1];
    F[m] = s_routeFlags[n - 1];
    S[m] = S[m - 1] + CrDist(P[m - 1], P[m]);
    m++;
    free(s_routeP); free(s_routeY); free(s_routeS);
    free(s_routeWall); free(s_routeHalfL); free(s_routeHalfR);
    free(s_routeFlags);
    s_routeP = P;
    s_routeY = Y;
    s_routeS = S;
    s_routeHalfL = HL;
    s_routeHalfR = HR;
    s_routeWall = W;
    s_routeFlags = F;
    s_routeN = m;
    printf("japon: trazada remuestreada C1 (criterio a C3): %d -> %d pts "
           "(paso <= %.1f m)\n", n, m, ROUTE_RESAMPLE_STEP);
}

/* Remuestrea las vias secundarias (rails.bin, paso 6 m) con la misma curva
 * C1; el mask por punto viaja del segmento origen (la condition de rail
 * s_secMask[i] && s_secMask[i+1] se conserva en los tramos remuestreados).
 * Se llama ANTES de construir el hash de secundarias. */
static void RouteResampleSec(void)
{
    int n = s_secN;
    if (n < 4 || !s_secP || !s_secMask || !s_secRoadStart ||
        s_secRoadN < 1) {
        return;
    }
    float stepMax = 0.0f;
    for (int i = 0; i < n - 1; i++) {
        float d = CrDist(s_secP[i], s_secP[i + 1]);
        if (d > stepMax) stepMax = d;
    }
    if (stepMax <= ROUTE_RESAMPLE_STEP + 1e-3f) return;
    int cap = n * 8 + 16;
    Vector2 *P = (Vector2 *)malloc(sizeof(Vector2) * (size_t)cap);
    unsigned char *M = (unsigned char *)malloc((size_t)cap);
    int *start = (int *)malloc(sizeof(int) * (size_t)(s_secRoadN + 1));
    float *half = (float *)malloc(sizeof(float) * (size_t)s_secRoadN);
    if (!P || !M || !start || !half) {
        free(P); free(M); free(start); free(half);
        return;
    }
    memcpy(half, s_secHalf, sizeof(float) * (size_t)s_secRoadN);
    int m = 0;
    int rn = 0;
    start[0] = 0;
    for (int r = 0; r < s_secRoadN; r++) {
        int s0 = s_secRoadStart[r], s1 = s_secRoadStart[r + 1];
        for (int i = s0; i < s1 - 1; i++) {
            float len = CrDist(s_secP[i], s_secP[i + 1]);
            if (len < 1e-4f) continue;
            int sub = (int)ceilf(len / ROUTE_RESAMPLE_STEP);
            if (sub < 1) sub = 1;
            Vector2 p0 = s_secP[i > s0 ? i - 1 : s0];
            Vector2 p1 = s_secP[i];
            Vector2 p2 = s_secP[i + 1];
            Vector2 p3 = s_secP[i + 2 < s1 ? i + 2 : s1 - 1];
            for (int k = 0; k < sub; k++) {
                if (m >= cap) break;
                float t = (float)k / (float)sub;
                float x, z;
                CatmullRom2(p0, p1, p2, p3, t, &x, &z);
                P[m].x = x;
                P[m].y = z;
                M[m] = s_secMask[i];
                m++;
            }
        }
        if (m >= cap) m = cap - 1;
        P[m] = s_secP[s1 - 1];
        M[m] = s_secMask[s1 - 1];
        m++;
        rn++;
        start[rn] = m;
    }
    free(s_secP); free(s_secMask); free(s_secRoadStart); free(s_secHalf);
    s_secP = P;
    s_secMask = M;
    s_secRoadStart = start;
    s_secHalf = half;
    s_secN = m;
    s_secRoadN = rn;
    printf("japon: vias secundarias remuestreadas C1: %d pts\n", m);
}

static void ComposeC4Build(void);
static void SectionsBuild(void);
static bool Tree3DCandidate(float x, float z, Tree3DInst *out);

bool JaponLoadData(void)
{
    if (s_dataLoaded) return true;
    QaFlagsInit();
    char path[256];
    FILE *f = NULL;
    snprintf(path, sizeof(path), JPN_ASSET_DIR "tiles.bin");
    FILE *tf = fopen(path, "rb");
    if (tf) {
        fclose(tf);
        if (!JaponLoadWorld(JPN_ASSET_DIR)) return false;
    } else {
        snprintf(path, sizeof(path), JPN_ASSET_DIR "heightmap.u16");
        f = fopen(path, "rb");
        if (!f) return false;
        size_t n = (size_t)JPN_HM_DIM * JPN_HM_DIM;
        s_hm = (unsigned short *)malloc(n * sizeof(unsigned short));
        if (!s_hm || fread(s_hm, sizeof(unsigned short), n, f) != n) {
            fclose(f);
            return false;
        }
        fclose(f);
    }

    snprintf(path, sizeof(path), JPN_ASSET_DIR "roads.bin");
    f = fopen(path, "rb");
    if (!f) return false;
    unsigned int cnt = 0;
    unsigned int version = 0;
    if (fread(&cnt, 4, 1, f) != 1 || cnt == 0 || cnt > 200000u ||
        fread(&version, 4, 1, f) != 1 || version != 2002u) {
        fclose(f);
        return false;
    }
    s_routeN = (int)cnt;
    s_routeP = (Vector2 *)malloc(sizeof(Vector2) * (size_t)s_routeN);
    s_routeY = (float *)malloc(sizeof(float) * (size_t)s_routeN);
    s_routeS = (float *)malloc(sizeof(float) * (size_t)s_routeN);
    s_routeWall = (unsigned char *)malloc((size_t)s_routeN);
    s_routeHalfL = (float *)malloc(sizeof(float) * (size_t)s_routeN);
    s_routeHalfR = (float *)malloc(sizeof(float) * (size_t)s_routeN);
    s_routeFlags = (unsigned char *)malloc((size_t)s_routeN);
    if (!s_routeP || !s_routeY || !s_routeS || !s_routeWall ||
        !s_routeHalfL || !s_routeHalfR || !s_routeFlags) {
        fclose(f);
        return false;
    }
    for (int i = 0; i < s_routeN; i++) {
        float rec[4];
        unsigned char meta[2];
        float halves[2];
        if (fread(rec, sizeof(float), 4, f) != 4 ||
            fread(meta, 1, 2, f) != 2 ||
            fread(halves, sizeof(float), 2, f) != 2) {
            fclose(f);
            return false;
        }
        s_routeP[i].x = rec[0];
        s_routeP[i].y = rec[1];
        s_routeY[i] = rec[2];
        s_routeS[i] = rec[3];
        s_routeWall[i] = meta[0];
        s_routeFlags[i] = meta[1];
        s_routeHalfL[i] = halves[0];
        s_routeHalfR[i] = halves[1];
    }
    fclose(f);
    RouteResampleMain();
    s_routeLen = s_routeS[s_routeN - 1];
    BuildHash();
    JaponFineLoad();

    snprintf(path, sizeof(path), JPN_ASSET_DIR "rails.bin");
    f = fopen(path, "rb");
    if (f) {
        unsigned int rc = 0;
        bool ok = fread(&rc, 4, 1, f) == 1 && rc > 0 && rc <= 100000u;
        if (ok) {
            s_secRoadStart = (int *)malloc(sizeof(int) * (size_t)(rc + 1));
            s_secHalf = (float *)malloc(sizeof(float) * (size_t)rc);
            int cap = 0;
            ok = s_secRoadStart && s_secHalf;
            s_secRoadStart[0] = 0;
            for (unsigned int r = 0; r < rc && ok; r++) {
                unsigned int n = 0;
                float half = 0.0f;
                if (fread(&n, 4, 1, f) != 1 || fread(&half, 4, 1, f) != 1 ||
                    n < 2 || n > 100000u) {
                    ok = false;
                    break;
                }
                if (s_secN + (int)n > cap) {
                    cap = (s_secN + (int)n) * 2;
                    s_secP = (Vector2 *)realloc(s_secP, sizeof(Vector2) * (size_t)cap);
                    s_secMask = (unsigned char *)realloc(s_secMask, (size_t)cap);
                    ok = s_secP && s_secMask;
                }
                for (unsigned int j = 0; j < n && ok; j++) {
                    float rec[3];
                    unsigned char m;
                    if (fread(rec, sizeof(float), 3, f) != 3 ||
                        fread(&m, 1, 1, f) != 1) {
                        ok = false;
                        break;
                    }
                    s_secP[s_secN].x = rec[0];
                    s_secP[s_secN].y = rec[1];
                    s_secMask[s_secN] = m;
                    s_secN++;
                }
                s_secHalf[s_secRoadN] = half;
                s_secRoadN++;
                s_secRoadStart[s_secRoadN] = s_secN;
            }
        }
        fclose(f);
        if (ok && s_secRoadN > 0) {
            RouteResampleSec();
            for (int i = 0; i <= JPN_HASH_DIM * JPN_HASH_DIM; i++) s_secHashStart[i] = 0;
            for (int i = 0; i < s_secN; i++) {
                s_secHashStart[HashIdx(s_secP[i].x, s_secP[i].y) + 1]++;
            }
            for (int i = 0; i < JPN_HASH_DIM * JPN_HASH_DIM; i++) {
                s_secHashStart[i + 1] += s_secHashStart[i];
            }
            free(s_secHashItems);
            s_secHashItems = (int *)malloc(sizeof(int) * (size_t)s_secN);
            int *cursor = (int *)malloc(sizeof(int) * (size_t)(JPN_HASH_DIM * JPN_HASH_DIM));
            for (int i = 0; i < JPN_HASH_DIM * JPN_HASH_DIM; i++) cursor[i] = s_secHashStart[i];
            for (int i = 0; i < s_secN; i++) {
                int c = HashIdx(s_secP[i].x, s_secP[i].y);
                s_secHashItems[cursor[c]++] = i;
            }
            free(cursor);
            printf("japon: rails secundarios cargados (%d vias, %d pts)\n",
                   s_secRoadN, s_secN);
        } else {
            free(s_secRoadStart);
            s_secRoadStart = NULL;
            free(s_secHalf);
            s_secHalf = NULL;
            free(s_secP);
            s_secP = NULL;
            free(s_secMask);
            s_secMask = NULL;
            s_secRoadN = 0;
            s_secN = 0;
        }
    }

    snprintf(path, sizeof(path), JPN_ASSET_DIR "buildings.bin");
    f = fopen(path, "rb");
    if (!f) return false;
    if (fread(&cnt, 4, 1, f) != 1) {
        fclose(f);
        return false;
    }
    s_bldN = (int)cnt;
    s_blds = (BldDef *)malloc(sizeof(BldDef) * (size_t)(s_bldN > 0 ? s_bldN : 1));
    for (int i = 0; i < s_bldN; i++) {
        unsigned int m = 0;
        if (fread(&m, 4, 1, f) != 1 || m < 3 || m > 256u) {
            fclose(f);
            return false;
        }
        float rec[2];
        if (fread(rec, sizeof(float), 2, f) != 2) {
            fclose(f);
            return false;
        }
        s_blds[i].base = rec[0];
        s_blds[i].h = rec[1];
        s_blds[i].n = (int)m;
        s_blds[i].poly = (float *)malloc(sizeof(float) * 2u * m);
        if (fread(s_blds[i].poly, sizeof(float), 2u * m, f) != 2u * m) {
            fclose(f);
            return false;
        }
    }
    fclose(f);

    s_bldChunkStart = (int *)malloc(sizeof(int) * (size_t)(JPN_SLOT_N + 1));
    s_bldChunkItems = (int *)malloc(sizeof(int) * (size_t)(s_bldN > 0 ? s_bldN : 1));
    for (int k = 0; k <= JPN_SLOT_N; k++) s_bldChunkStart[k] = 0;
    for (int b = 0; b < s_bldN; b++) {
        float cx = 0.0f, cz = 0.0f;
        for (int k = 0; k < s_blds[b].n; k++) {
            cx += s_blds[b].poly[k * 2 + 0];
            cz += s_blds[b].poly[k * 2 + 1];
        }
        cx /= (float)s_blds[b].n;
        cz /= (float)s_blds[b].n;
        int ci = (int)((cx - JPN_WIN_X0) / JPN_CHUNK_SIZE);
        int cj = (int)((cz - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
        if (ci < 0) ci = 0;
        if (cj < 0) cj = 0;
        if (ci >= JPN_CHUNK_N) ci = JPN_CHUNK_N - 1;
        if (cj >= JPN_CHUNK_N) cj = JPN_CHUNK_N - 1;
        s_bldChunkStart[cj * JPN_CHUNK_N + ci + 1]++;
    }
    for (int k = 0; k < JPN_SLOT_N; k++) s_bldChunkStart[k + 1] += s_bldChunkStart[k];
    {
        int *cursor = (int *)malloc(sizeof(int) * (size_t)JPN_SLOT_N);
        for (int k = 0; k < JPN_SLOT_N; k++) cursor[k] = s_bldChunkStart[k];
        for (int b = 0; b < s_bldN; b++) {
            float cx = 0.0f, cz = 0.0f;
            for (int k = 0; k < s_blds[b].n; k++) {
                cx += s_blds[b].poly[k * 2 + 0];
                cz += s_blds[b].poly[k * 2 + 1];
            }
            cx /= (float)s_blds[b].n;
            cz /= (float)s_blds[b].n;
            s_blds[b].cx = cx;
            s_blds[b].cz = cz;
            s_blds[b].rad = 0.0f;
            for (int k = 0; k < s_blds[b].n; k++) {
                float ddx = s_blds[b].poly[k * 2 + 0] - cx;
                float ddz = s_blds[b].poly[k * 2 + 1] - cz;
                float dd = sqrtf(ddx * ddx + ddz * ddz);
                if (dd > s_blds[b].rad) s_blds[b].rad = dd;
            }
            int ci = (int)((cx - JPN_WIN_X0) / JPN_CHUNK_SIZE);
            int cj = (int)((cz - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
            if (ci < 0) ci = 0;
            if (cj < 0) cj = 0;
            if (ci >= JPN_CHUNK_N) ci = JPN_CHUNK_N - 1;
            if (cj >= JPN_CHUNK_N) cj = JPN_CHUNK_N - 1;
            s_bldChunkItems[cursor[cj * JPN_CHUNK_N + ci]++] = b;
        }
        free(cursor);
    }

    s_start.x = JPN_START_X;
    s_start.y = JapGroundY(JPN_START_X, JPN_START_Z) + 0.5f;
    s_start.z = JPN_START_Z;
    s_startYaw = JPN_START_YAW;
    if (s_sectionFrac >= 0.0f && s_routeN > 8) {
        float sTarget = s_sectionFrac * s_routeS[s_routeN - 1];
        int i = SegAtS(sTarget);
        int j = i + 1 < s_routeN ? i + 1 : i;
        float tx = s_routeP[j].x - s_routeP[i].x;
        float tz = s_routeP[j].y - s_routeP[i].y;
        float tl = sqrtf(tx * tx + tz * tz);
        if (tl > 1e-6f) {
            tx /= tl;
            tz /= tl;
        }
        s_start.x = s_routeP[i].x;
        s_start.z = s_routeP[i].y;
        s_start.y = JapGroundY(s_start.x, s_start.z) + 0.5f;
        s_startYaw = atan2f(-tx, -tz);
    }
    s_progressHint = 0.0f;
    s_listener = s_start;
    s_dataLoaded = true;
    BankBuild();
    ComposeC4Build();
    SectionsBuild();
    s_plazaY = JapHeightRaw(JPN_PLAZA_X, JPN_PLAZA_Z);
    UrbanBuild();
    BuildSigns();
    FurnitureBuild();
    TrafficInit();
    return true;
}

void JaponDataUnload(void)
{
    if (!s_dataLoaded) return;
    s_trafficOn = false;
    JaponWorldUnload();
    free(s_bank);
    s_bank = NULL;
    free(s_hm);
    s_hm = NULL;
    free(s_routeP);
    s_routeP = NULL;
    free(s_routeY);
    s_routeY = NULL;
    free(s_routeS);
    s_routeS = NULL;
    free(s_routeWall);
    s_routeWall = NULL;
    free(s_routeHalfL);
    s_routeHalfL = NULL;
    free(s_routeHalfR);
    s_routeHalfR = NULL;
    free(s_routeFlags);
    s_routeFlags = NULL;
    free(s_hashItems);
    s_hashItems = NULL;
    s_hashItemCount = 0;
    free(s_secRoadStart);
    s_secRoadStart = NULL;
    free(s_secHalf);
    s_secHalf = NULL;
    free(s_secP);
    s_secP = NULL;
    free(s_secMask);
    s_secMask = NULL;
    free(s_secHashItems);
    s_secHashItems = NULL;
    s_secRoadN = 0;
    s_secN = 0;
    free(s_fine);
    s_fine = NULL;
    s_fineNs = s_fineNt = 0;
    s_fineOn = false;
    free(s_bldChunkStart);
    s_bldChunkStart = NULL;
    free(s_bldChunkItems);
    s_bldChunkItems = NULL;
    for (int i = 0; i < s_bldN; i++) free(s_blds[i].poly);
    free(s_blds);
    s_blds = NULL;
    s_bldN = 0;
    free(s_signs);
    s_signs = NULL;
    s_signN = 0;
    free(s_signChunkStart);
    s_signChunkStart = NULL;
    free(s_signChunkItems);
    s_signChunkItems = NULL;
    s_routeN = 0;
    s_routeLen = 0.0f;
    s_dataLoaded = false;
}

static void UpdateFrustum(void)
{
    Matrix p = rlGetMatrixProjection();
    Matrix v = rlGetMatrixModelview();
    Matrix m = MatrixMultiply(v, p);
    float e[16] = {
        m.m0, m.m4, m.m8, m.m12,
        m.m1, m.m5, m.m9, m.m13,
        m.m2, m.m6, m.m10, m.m14,
        m.m3, m.m7, m.m11, m.m15
    };
    for (int k = 0; k < 6; k++) {
        const float *r3 = &e[12];
        const float *rk = &e[(k / 2) * 4];
        float sgn = (k % 2 == 0) ? 1.0f : -1.0f;
        float a = r3[0] + sgn * rk[0];
        float b = r3[1] + sgn * rk[1];
        float c = r3[2] + sgn * rk[2];
        float d = r3[3] + sgn * rk[3];
        float ln = sqrtf(a * a + b * b + c * c);
        if (ln > 1e-9f) {
            a /= ln;
            b /= ln;
            c /= ln;
            d /= ln;
        }
        s_frustum[k][0] = a;
        s_frustum[k][1] = b;
        s_frustum[k][2] = c;
        s_frustum[k][3] = d;
    }
}

static bool FrustumSphere(float x, float y, float z, float r)
{
    for (int k = 0; k < 6; k++) {
        const float *p = s_frustum[k];
        if (p[0] * x + p[1] * y + p[2] * z + p[3] < -r) return false;
    }
    return true;
}

/* test horizontal (4 planos laterales): para chunks SIN hornear, cuya cota
 * real se desconoce (bounds y=0); el test 3D completo los rechaza en
 * terreno de cota alta y jamas se hornean (mundo vacio en los puertos) */
static bool FrustumSphereH(float x, float z, float r)
{
    static const int ks[4] = { 0, 1, 4, 5 };
    for (int k = 0; k < 4; k++) {
        const float *p = s_frustum[ks[k]];
        if (p[0] * x + p[2] * z + p[3] < -r) return false;
    }
    return true;
}

static void SideNormal(int i, float *nx, float *nz);

/* M3: tinte de la cinta por vertice. Variacion por region (hormigon claro
 * en los dos pueblos, asfalto neutro en montana, grava calida en rural) y
 * rotura de la repeticion de la textura (manchas de repavimentacion a baja
 * frecuencia de s, deterministas por lo que los chunks empalman) */
static Color RibbonTint(float x, float z, float s)
{
    float dxT = x - JPN_TOWN_X, dzT = z - JPN_TOWN_Z;
    float d2T = dxT * dxT + dzT * dzT;
    float dx2 = x - JPN_TOWN2_X, dz2 = z - JPN_TOWN2_Z;
    float d22 = dx2 * dx2 + dz2 * dz2;
    float town = 0.0f;
    if (d2T < JPN_TOWN_R * JPN_TOWN_R) town = 1.0f - d2T / (JPN_TOWN_R * JPN_TOWN_R);
    if (d22 < JPN_TOWN2_R * JPN_TOWN2_R) {
        float t2 = 1.0f - d22 / (JPN_TOWN2_R * JPN_TOWN2_R);
        if (t2 > town) town = t2;
    }
    /* parches de repavimentacion: seno lento + hash por tramo de 24 m */
    int seg = (int)(s / 24.0f);
    float h = (float)((seg * 2654435761u) & 0xFFFF) / 65535.0f;
    float patch = 0.06f * sinf(s * 0.011f) + 0.05f * (h - 0.5f);
    float r, g, b;
    if (town > 0.02f) {
        /* hormigon urbano: mas claro y menos saturado */
        r = 236.0f + 14.0f * town + patch * 60.0f;
        g = 234.0f + 14.0f * town + patch * 60.0f;
        b = 228.0f + 14.0f * town + patch * 60.0f;
    } else {
        /* rural/montana: asfalto con un punto calido y los parches */
        r = 244.0f + patch * 60.0f;
        g = 241.0f + patch * 60.0f;
        b = 234.0f + patch * 60.0f;
    }
    if (r < 0.0f) r = 0.0f;
    if (g < 0.0f) g = 0.0f;
    if (b < 0.0f) b = 0.0f;
    if (r > 255.0f) r = 255.0f;
    if (g > 255.0f) g = 255.0f;
    if (b > 255.0f) b = 255.0f;
    Color c = { (unsigned char)r, (unsigned char)g, (unsigned char)b, 255 };
    return c;
}

static void RibbonRow(MeshBuilder *mb, int i, float t, int *vout)
{
    int j = i < s_routeN - 1 ? i + 1 : i;
    float x = s_routeP[i].x + (s_routeP[j].x - s_routeP[i].x) * t;
    float z = s_routeP[i].y + (s_routeP[j].y - s_routeP[i].y) * t;
    float nx, nz;
    SideNormal(i, &nx, &nz);
    float s = s_routeS[i] + (s_routeS[j] - s_routeS[i]) * t;
    /* C3: el asfalto usa la franja v[0,0.875) del atlas; la banda
     * v[0.875,1] esta reservada para los parches planos (blanco/amarillo)
     * que consumen las marcas viales geometricas */
    float vv = (s / 10.0f) * 0.875f;
    float halfL = RouteHalfIP(i, j, t, -1);
    float halfR = RouteHalfIP(i, j, t, 1);
    /* criterio (b) C3: RIBBON_BANDS bandas laterales con Y anclada a la
     * superficie disenada (JapRoadSurf = routeY + peralte + lift): el
     * asfalto ya no hereda el descuelgue del heightmap raw en los cortes de
     * horquilla y la malla fina se satura bajo el (JapTerrainClamp) */
    for (int b = 0; b <= RIBBON_BANDS; b++) {
        float fr = (float)b / (float)RIBBON_BANDS;
        float off = -halfL + (halfL + halfR) * fr;
        float vx = x + nx * off, vz = z + nz * off;
        float y = JapRoadSurf(vx, vz);
        Color c = RibbonTint(vx, vz, s);
        /* B3/#19: u = lateral real en metros anclada al eje (tile 10 m =
         * 2 x JPN_ROAD_HALF); sin cizalla con ancho variable */
        float u = 0.5f + off / (2.0f * JPN_ROAD_HALF);
        vout[b] = MB_VertUV(mb, vx, y, vz, u, vv, c);
    }
}

static bool BuildRibbonChunk(int ci, int cj, Model *out)
{
    float x0 = JPN_WIN_X0 + (float)ci * JPN_CHUNK_SIZE;
    float z0 = JPN_WIN_Z0 + (float)cj * JPN_CHUNK_SIZE;
    MeshBuilder mb;
    MB_Init(&mb);
    for (int i = 0; i < s_routeN - 1; i++) {
        float mx = 0.5f * (s_routeP[i].x + s_routeP[i + 1].x);
        float mz = 0.5f * (s_routeP[i].y + s_routeP[i + 1].y);
        if (mx < x0 || mx >= x0 + JPN_CHUNK_SIZE ||
            mz < z0 || mz >= z0 + JPN_CHUNK_SIZE) continue;
        /* B3/#19: 4 sub-quads por segmento: en horquillas la cuerda de un
         * quad largo corta la curva y el tile se ve facetado/cizallado */
        int rowA[RIBBON_BANDS + 1], rowB[RIBBON_BANDS + 1];
        bool hasA = false;
        for (int k = 0; k < 4; k++) {
            if (hasA) memcpy(rowA, rowB, sizeof(rowA));
            RibbonRow(&mb, i, 0.25f * (float)k, rowB);
            if (hasA) {
                for (int b = 0; b < RIBBON_BANDS; b++) {
                    MB_Tri(&mb, rowA[b], rowA[b + 1], rowB[b]);
                    MB_Tri(&mb, rowA[b + 1], rowB[b + 1], rowB[b]);
                }
            }
            hasA = true;
        }
        memcpy(rowA, rowB, sizeof(rowA));
        RibbonRow(&mb, i, 1.0f, rowB);
        for (int b = 0; b < RIBBON_BANDS; b++) {
            MB_Tri(&mb, rowA[b], rowA[b + 1], rowB[b]);
            MB_Tri(&mb, rowA[b + 1], rowB[b + 1], rowB[b]);
        }
        /* B7: rodadas pulidas por el trafico (4 franjas ~12% mas oscuras,
         * dos por sentido a half/2 -+0.8 m del eje), horneadas sobre el
         * ribbon con su mismo mapeo metrico u/v */
        {
            float nxI, nzI, nxJ, nzJ;
            SideNormal(i, &nxI, &nzI);
            SideNormal(i + 1, &nxJ, &nzJ);
            float hi = RouteHalfIdx(i, 1), hj = RouteHalfIdx(i + 1, 1);
            /* B7: desgaste asimetrico en curva: el carril INTERIOR pisa la
             * trazada corta y se desgasta un 6% mas (r < 60 m) */
            float wearIn = 1.0f;
            int sideIn = 0;
            if (i >= 2 && i + 2 < s_routeN) {
                float ax2 = s_routeP[i - 2].x, az2 = s_routeP[i - 2].y;
                float bx2 = s_routeP[i + 2].x, bz2 = s_routeP[i + 2].y;
                float chL2 = sqrtf((bx2 - ax2) * (bx2 - ax2) +
                                   (bz2 - az2) * (bz2 - az2));
                float Dx2 = bx2 - 2.0f * s_routeP[i].x + ax2;
                float Dz2 = bz2 - 2.0f * s_routeP[i].y + az2;
                float Dl2 = sqrtf(Dx2 * Dx2 + Dz2 * Dz2);
                if (chL2 > 1e-4f && Dl2 > 1e-5f) {
                    float r2 = chL2 * chL2 / (8.0f * Dl2);
                    float dn2 = (Dx2 * nxI + Dz2 * nzI) / Dl2;
                    sideIn = (dn2 > 0.0f) ? 1 : -1;
                    if (r2 < 60.0f) wearIn = 0.94f;
                }
            }
            for (int wsd = -1; wsd <= 1; wsd += 2) {
                float oi = hi * 0.5f - 0.8f;
                float oj = hj * 0.5f - 0.8f;
                if (oi < 0.3f) oi = 0.3f;
                if (oj < 0.3f) oj = 0.3f;
                float pi_ = hi * 0.5f + 0.8f;
                float pj_ = hj * 0.5f + 0.8f;
                float q0x = s_routeP[i].x + nxI * oi * wsd;
                float q0z = s_routeP[i].y + nzI * oi * wsd;
                float q1x = s_routeP[i + 1].x + nxJ * oj * wsd;
                float q1z = s_routeP[i + 1].y + nzJ * oj * wsd;
                float q2x = s_routeP[i + 1].x + nxJ * pj_ * wsd;
                float q2z = s_routeP[i + 1].y + nzJ * pj_ * wsd;
                float q3x = s_routeP[i].x + nxI * pi_ * wsd;
                float q3z = s_routeP[i].y + nzI * pi_ * wsd;
                float sw = s_routeS[i], sw2 = s_routeS[i + 1];
                Color k0 = RibbonTint(q0x, q0z, sw);
                Color k1 = RibbonTint(q1x, q1z, sw2);
                Color k2 = RibbonTint(q2x, q2z, sw2);
                Color k3 = RibbonTint(q3x, q3z, sw);
                float wear = (wsd == sideIn) ? wearIn : 1.0f;
                k0.r = (unsigned char)(k0.r * 0.88f * wear);
                k0.g = (unsigned char)(k0.g * 0.88f * wear);
                k0.b = (unsigned char)(k0.b * 0.88f * wear);
                k1.r = (unsigned char)(k1.r * 0.88f * wear);
                k1.g = (unsigned char)(k1.g * 0.88f * wear);
                k1.b = (unsigned char)(k1.b * 0.88f * wear);
                k2.r = (unsigned char)(k2.r * 0.88f * wear);
                k2.g = (unsigned char)(k2.g * 0.88f * wear);
                k2.b = (unsigned char)(k2.b * 0.88f * wear);
                k3.r = (unsigned char)(k3.r * 0.88f * wear);
                k3.g = (unsigned char)(k3.g * 0.88f * wear);
                k3.b = (unsigned char)(k3.b * 0.88f * wear);
                float uu0 = 0.5f + oi * wsd / (2.0f * JPN_ROAD_HALF);
                float uu1 = 0.5f + oj * wsd / (2.0f * JPN_ROAD_HALF);
                float uu2 = 0.5f + pj_ * wsd / (2.0f * JPN_ROAD_HALF);
                float uu3 = 0.5f + pi_ * wsd / (2.0f * JPN_ROAD_HALF);
                float yw0 = JapRoadSurf(q0x, q0z) + 0.015f;
                float yw1 = JapRoadSurf(q1x, q1z) + 0.015f;
                float yw2 = JapRoadSurf(q2x, q2z) + 0.015f;
                float yw3 = JapRoadSurf(q3x, q3z) + 0.015f;
                int r0 = MB_VertUV(&mb, q0x, yw0, q0z, uu0, sw * 0.0875f, k0);
                int r1 = MB_VertUV(&mb, q1x, yw1, q1z, uu1, sw2 * 0.0875f, k1);
                int r2 = MB_VertUV(&mb, q2x, yw2, q2z, uu2, sw2 * 0.0875f, k2);
                int r3 = MB_VertUV(&mb, q3x, yw3, q3z, uu3, sw * 0.0875f, k3);
                MB_Tri(&mb, r0, r1, r2);
                MB_Tri(&mb, r0, r2, r3);
                MB_Tri(&mb, r0, r2, r1);
                MB_Tri(&mb, r0, r3, r2);
            }
        }
        /* C3 (admin 2026-12-08): marcas viales en GEOMETRIA, fuera del PNG
         * (el atlas queda solo como asfalto base). Patron de referencia:
         * carretera japonesa real (Usui/Myogi/Akagi) — linea de borde
         * continua blanca a 0.45 m del canto y linea central discontinua
         * de 5 m de trazo / 5 m de hueco, ancladas a la metrica s del
         * ribbon (trazo constante en metros, no en UV). UV apuntan al
         * parche plano blanco del atlas (v[0.875,1]); doble cara. */
        {
            int jn = i + 1 < s_routeN ? i + 1 : i;
            float ds = s_routeS[jn] - s_routeS[i];
            float nxI, nzI, nxJ, nzJ;
            SideNormal(i, &nxI, &nzI);
            SideNormal(jn, &nxJ, &nzJ);
            for (int lsd = -1; lsd <= 1; lsd += 2) {
                float hi = RouteHalfIdx(i, lsd) - 0.45f;
                float hj = RouteHalfIdx(jn, lsd) - 0.45f;
                if (hi < 0.6f || hj < 0.6f) continue;
                float ax = s_routeP[i].x + nxI * hi * lsd;
                float az = s_routeP[i].y + nzI * hi * lsd;
                float bx = s_routeP[jn].x + nxJ * hj * lsd;
                float bz = s_routeP[jn].y + nzJ * hj * lsd;
                float cax = ax + nxI * 0.15f * lsd;
                float caz = az + nzI * 0.15f * lsd;
                float cbx = bx + nxJ * 0.15f * lsd;
                float cbz = bz + nzJ * 0.15f * lsd;
                float ay = JapRoadSurf(ax, az) + 0.015f;
                float by = JapRoadSurf(bx, bz) + 0.015f;
                int e0 = MB_VertUV(&mb, ax, ay, az, 0.24f, 0.93f, WHITE);
                int e1 = MB_VertUV(&mb, bx, by, bz, 0.24f, 0.95f, WHITE);
                int e2 = MB_VertUV(&mb, cbx, by, cbz, 0.26f, 0.95f, WHITE);
                int e3 = MB_VertUV(&mb, cax, ay, caz, 0.26f, 0.93f, WHITE);
                MB_Tri(&mb, e0, e1, e2);
                MB_Tri(&mb, e0, e2, e3);
                MB_Tri(&mb, e0, e2, e1);
                MB_Tri(&mb, e0, e3, e2);
            }
            if (ds > 1e-4f) {
                int k0 = (int)floorf(s_routeS[i] / 10.0f);
                int k1 = (int)floorf(s_routeS[jn] / 10.0f);
                for (int k = k0; k <= k1; k++) {
                    float da = (float)k * 10.0f;
                    float db = da + 5.0f;
                    if (da < s_routeS[i]) da = s_routeS[i];
                    if (db > s_routeS[jn]) db = s_routeS[jn];
                    if (db - da < 0.4f) continue;
                    float t0 = (da - s_routeS[i]) / ds;
                    float t1 = (db - s_routeS[i]) / ds;
                    float ax = s_routeP[i].x +
                               (s_routeP[jn].x - s_routeP[i].x) * t0;
                    float az = s_routeP[i].y +
                               (s_routeP[jn].y - s_routeP[i].y) * t0;
                    float bx = s_routeP[i].x +
                               (s_routeP[jn].x - s_routeP[i].x) * t1;
                    float bz = s_routeP[i].y +
                               (s_routeP[jn].y - s_routeP[i].y) * t1;
                    float n0x = nxI + (nxJ - nxI) * t0;
                    float n0z = nzI + (nzJ - nzI) * t0;
                    float n0l = sqrtf(n0x * n0x + n0z * n0z);
                    if (n0l < 1e-5f) continue;
                    n0x /= n0l; n0z /= n0l;
                    float n1x = nxI + (nxJ - nxI) * t1;
                    float n1z = nzI + (nzJ - nzI) * t1;
                    float n1l = sqrtf(n1x * n1x + n1z * n1z);
                    if (n1l < 1e-5f) continue;
                    n1x /= n1l; n1z /= n1l;
                    float cax = ax - n0x * 0.075f, caz = az - n0z * 0.075f;
                    float dax = ax + n0x * 0.075f, daz = az + n0z * 0.075f;
                    float cbx = bx - n1x * 0.075f, cbz = bz - n1z * 0.075f;
                    float dbx = bx + n1x * 0.075f, dbz = bz + n1z * 0.075f;
                    float ay = JapRoadSurf(ax, az) + 0.015f;
                    float by = JapRoadSurf(bx, bz) + 0.015f;
                    int e0 = MB_VertUV(&mb, cax, ay, caz, 0.24f, 0.93f, WHITE);
                    int e1 = MB_VertUV(&mb, cbx, by, cbz, 0.24f, 0.95f, WHITE);
                    int e2 = MB_VertUV(&mb, dbx, by, dbz, 0.26f, 0.95f, WHITE);
                    int e3 = MB_VertUV(&mb, dax, ay, daz, 0.26f, 0.93f, WHITE);
                    MB_Tri(&mb, e0, e1, e2);
                    MB_Tri(&mb, e0, e2, e3);
                    MB_Tri(&mb, e0, e2, e1);
                    MB_Tri(&mb, e0, e3, e2);
                }
            }
        }
    }
    if (MB_Build(&mb, out)) {
        out->materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_roadTex;
        return true;
    }
    return false;
}

/* C3 (admin 2026-12-08): guardarraya W-beam REAL. Referencias: perfil
 * AASHTO M180 (viga ondulada de 0.31 m de canto, dos crestas hacia la
 * calzada, montada con el canto superior a ~0.75 m) y fotos de touge
 * japones (Usui/Myogi/Akagi): viga galvanizada con postes cada ~2 m
 * pegada al canto de la calzada. Antes era un quad con el PNG; ahora el
 * perfil 3D se EXTRUYE a lo largo del ribbon muestreando la altura con
 * peralte en cada seccion, con subdivision adaptativa para que en
 * horquillas la cuerda no corte la curva. */
#define RAIL_PN 5
static const float kRailT[RAIL_PN] = { 0.000f, 0.038f, 0.000f, 0.038f, 0.000f };
static const float kRailY[RAIL_PN] = { 0.44f, 0.51f, 0.60f, 0.69f, 0.75f };
static const unsigned char kRailShade[RAIL_PN] = { 255, 205, 235, 205, 255 };

static Color RailSteel(int k)
{
    unsigned char s = kRailShade[k];
    Color c = { (unsigned char)(150 * s / 255),
                (unsigned char)(152 * s / 255),
                (unsigned char)(156 * s / 255), 255 };
    return c;
}

/* seccion transversal del W-beam en (cx,cz) con normal n; la cresta
 * sobresale hacia la calzada (direccion -side*n) */
static void RailCross(MeshBuilder *mb, float cx, float cz, float nx, float nz,
                      int side, float u, int *vout)
{
    float g = JapRoadSurf(cx, cz);
    for (int k = 0; k < RAIL_PN; k++) {
        float x = cx - nx * (float)side * kRailT[k];
        float z = cz - nz * (float)side * kRailT[k];
        vout[k] = MB_VertUV(mb, x, g + kRailY[k], z, u,
                            (float)k / (float)(RAIL_PN - 1), RailSteel(k));
    }
}

static void RailBands(MeshBuilder *mb, const int *A, const int *B, int side)
{
    for (int k = 0; k + 1 < RAIL_PN; k++) {
        if (side < 0) {
            MB_Tri(mb, A[k], B[k], B[k + 1]);
            MB_Tri(mb, A[k], B[k + 1], A[k + 1]);
        } else {
            MB_Tri(mb, B[k], A[k], A[k + 1]);
            MB_Tri(mb, B[k], A[k + 1], B[k + 1]);
        }
    }
    /* sin cara trasera: raylib no hace culling, desde fuera ya se ven los
     * dorso de las bandas (ahorra 2 tris x sub-seccion por lado) */
    (void)side;
}

/* numero de sub-secciones para que el error de cuerda baje de 5 cm
 * (sagitta de cada sub-tramo: dev/n^2) */
static int RailSubdiv(float ax, float az, float bx, float bz,
                      float cx, float cz, float segLen)
{
    float dx1 = bx - ax, dz1 = bz - az;
    float dx2 = cx - bx, dz2 = cz - bz;
    float cross = dx1 * dz2 - dz1 * dx2;
    float l1 = sqrtf(dx1 * dx1 + dz1 * dz1);
    float l2 = sqrtf(dx2 * dx2 + dz2 * dz2);
    if (l1 < 1e-4f || l2 < 1e-4f) return 1;
    float r = l1 * l2 * (l1 + l2) * 0.5f / (2.0f * fabsf(cross) + 1e-9f);
    if (r > 400.0f) return 1;
    float half = segLen * 0.5f;
    float disc = r * r - half * half;
    float dev = (disc > 0.0f) ? r - sqrtf(disc) : half;
    int n = (int)ceilf(sqrtf(dev * 20.0f));
    if (n < 1) n = 1;
    if (n > 8) n = 8;
    return n;
}

int JaponRailSubdiv(float ax, float az, float bx, float bz,
                    float cx, float cz, float segLen)
{
    return RailSubdiv(ax, az, bx, bz, cx, cz, segLen);
}

/* Hito 3: QA numerica de entorno (guardarraya + rocas) para la sonda
 * tools/japon_entorno_probe.c y el A/B de props (JPN_NO_RAILS /
 * JPN_NO_BUSH3D). Todo determinista: curvatura por sagitta con los puntos
 * i-4,i,i+4 (mismo criterio r<40 m que los delineadores B7), postes de la
 * rejilla global de 4 m del rail, y rocas contadas por chunk de ruta con
 * las mismas funciones deterministas que hornean. */
static int Bushes3DPositions(float ox, float oz, Tree3DInst *out, int max);
static int RocksAOPositions(float x0, float z0, Tree3DInst *out, int max);

void JaponEntornoQA(JpnEntornoQA *out)
{
    if (out == NULL) return;
    memset(out, 0, sizeof(*out));
    if (s_routeN < 8) return;
    out->routeSegs = s_routeN - 1;
    float maxGap = 0.0f;
    for (int i = 4; i + 4 < s_routeN; i++) {
        float ax = s_routeP[i - 4].x, az = s_routeP[i - 4].y;
        float bx = s_routeP[i].x, bz = s_routeP[i].y;
        float cx = s_routeP[i + 4].x, cz = s_routeP[i + 4].y;
        float chL = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
        float Dx = bx - 2.0f * ((ax + cx) * 0.5f) + ax;
        float Dz = bz - 2.0f * ((az + cz) * 0.5f) + az;
        float Dl = sqrtf(Dx * Dx + Dz * Dz);
        float r = (Dl > 1e-5f) ? chL * chL / (8.0f * Dl) : 1e9f;
        bool isCurve = (r < 40.0f);
        if (isCurve) out->curveSegs++;
        bool hasRail = (s_routeWall[i] != 0);
        if (hasRail) {
            out->railSegs++;
            if (isCurve) out->wallCurveSegs++;
            float len = s_routeS[i + 1] - s_routeS[i];
            int q0 = (int)(s_routeS[i] / 4.0f) + 1;
            int q1 = (int)(s_routeS[i + 1] / 4.0f);
            int nP = (q1 >= q0) ? (q1 - q0 + 1) : 0;
            if (nP > 0 && len > 1e-3f) {
                float gap = len / (float)nP;
                if (gap > maxGap) maxGap = gap;
            } else if (len > 1e-3f) {
                /* tramo con rail pero sin poste dentro: hueco = longitud */
                if (len > maxGap) maxGap = len;
            }
        }
    }
    out->maxPostGap = maxGap;

    /* rocas: chunks unicos tocados por la ruta (muestra el corredor de la
     * trazada, que es donde se evaluÃºa la composicion), mismos generadores
     * que el horneado */
    unsigned char seen[4096];
    memset(seen, 0, sizeof(seen));
    Tree3DInst tmp[JPN_BUSH3D_PER_CHUNK];
    int seenN = 0;
    for (int i = 0; i + 1 < s_routeN && seenN < 4096; i++) {
        float mx = 0.5f * (s_routeP[i].x + s_routeP[i + 1].x);
        float mz = 0.5f * (s_routeP[i].y + s_routeP[i + 1].y);
        int ci = (int)floorf(mx / JPN_CHUNK_SIZE);
        int cj = (int)floorf(mz / JPN_CHUNK_SIZE);
        unsigned key = (unsigned)(((ci & 31) << 5) | (cj & 31));
        if (seen[key]) continue;
        seen[key] = 1;
        seenN++;
        float ox = (float)ci * JPN_CHUNK_SIZE;
        float oz = (float)cj * JPN_CHUNK_SIZE;
        int nb = Bushes3DPositions(ox, oz, tmp, JPN_BUSH3D_PER_CHUNK);
        for (int k = 0; k < nb; k++) {
            /* indices roca en BUSH_GLBS: Rock_1=3, Rock_Moss_1=4,
               Rock_2=8, Rock_3=9, Rock_4=10 */
            if (tmp[k].model == 3 || tmp[k].model == 4 ||
                tmp[k].model == 8 || tmp[k].model == 9 || tmp[k].model == 10)
                out->rockBushInst++;
        }
        Tree3DInst ra[32];
        out->rockSlopeInst += RocksAOPositions(ox, oz, ra, 32);
    }
}

/* hooks de QA para el A/B de capturas: sin props (rocas/arbustos) o sin
   rail; se leen una vez en JaponLoadData para que todas las corridas del
   mismo proceso sean consistentes */
static bool s_qaNoBush = false;
static bool s_qaNoRails = false;

static void QaFlagsInit(void)
{
    const char *e = getenv("JPN_NO_BUSH3D");
    s_qaNoBush = (e != NULL && e[0] == '1');
    e = getenv("JPN_NO_RAILS");
    s_qaNoRails = (e != NULL && e[0] == '1');
}


/* poste como 2 quads cruzados (4 tris, visible desde via y desde el
 * lateral); antes era MB_AddBox (12 tris) y dominaba el coste */
static void RailPost(MeshBuilder *mb, float px, float pz, float nx, float nz,
                     int side, float off)
{
    float gx = px + nx * (off + 0.14f) * side;
    float gz = pz + nz * (off + 0.14f) * side;
    float gy = JapShoulderY(gx, gz);
    Color c = { 128, 130, 134, 255 };
    float y0 = gy - 0.06f, y1 = gy + 0.58f;
    /* quad perpendicular a la via */
    int a = MB_VertUV(mb, gx - nx * 0.07f, y0, gz - nz * 0.07f, 0, 0, c);
    int b = MB_VertUV(mb, gx + nx * 0.07f, y0, gz + nz * 0.07f, 0, 0, c);
    int d = MB_VertUV(mb, gx + nx * 0.07f, y1, gz + nz * 0.07f, 0, 1, c);
    int e = MB_VertUV(mb, gx - nx * 0.07f, y1, gz - nz * 0.07f, 0, 1, c);
    MB_Tri(mb, a, b, d);
    MB_Tri(mb, a, d, e);
    MB_Tri(mb, a, d, b);
    MB_Tri(mb, a, e, d);
    /* quad paralelo a la via */
    float px2 = -nz, pz2 = nx;
    int f0 = MB_VertUV(mb, gx - px2 * 0.07f, y0, gz - pz2 * 0.07f, 0, 0, c);
    int f1 = MB_VertUV(mb, gx + px2 * 0.07f, y0, gz + pz2 * 0.07f, 0, 0, c);
    int f2 = MB_VertUV(mb, gx + px2 * 0.07f, y1, gz + pz2 * 0.07f, 0, 1, c);
    int f3 = MB_VertUV(mb, gx - px2 * 0.07f, y1, gz - pz2 * 0.07f, 0, 1, c);
    MB_Tri(mb, f0, f1, f2);
    MB_Tri(mb, f0, f2, f3);
    MB_Tri(mb, f0, f2, f1);
    MB_Tri(mb, f0, f3, f2);
}

static bool BuildRailsChunk(int ci, int cj, Model *out)
{
    /* Hito 3: hook QA para el A/B de capturas (JPN_NO_RAILS=1) */
    if (s_qaNoRails) return false;
    float x0 = JPN_WIN_X0 + (float)ci * JPN_CHUNK_SIZE;
    float z0 = JPN_WIN_Z0 + (float)cj * JPN_CHUNK_SIZE;
    MeshBuilder mb;
    MB_Init(&mb);
    for (int i = 0; i < s_routeN - 1; i++) {
        float mx = 0.5f * (s_routeP[i].x + s_routeP[i + 1].x);
        float mz = 0.5f * (s_routeP[i].y + s_routeP[i + 1].y);
        if (mx < x0 || mx >= x0 + JPN_CHUNK_SIZE ||
            mz < z0 || mz >= z0 + JPN_CHUNK_SIZE) continue;
        for (int side = -1; side <= 1; side += 2) {
            unsigned char bit = side < 0 ? 1u : 2u;
            if (!(s_routeWall[i] & bit) || !(s_routeWall[i + 1] & bit)) continue;
            int ia = i > 0 ? i - 1 : i;
            int ib = i + 1 < s_routeN - 1 ? i + 2 : i + 1;
            int sub = RailSubdiv(s_routeP[ia].x, s_routeP[ia].y,
                                 s_routeP[i + 1].x, s_routeP[i + 1].y,
                                 s_routeP[ib].x, s_routeP[ib].y,
                                 s_routeS[i + 1] - s_routeS[i]);
            float nxI, nzI, nxJ, nzJ;
            SideNormal(i, &nxI, &nzI);
            SideNormal(i + 1, &nxJ, &nzJ);
            int vA[RAIL_PN], vB[RAIL_PN];
            float ds = s_routeS[i + 1] - s_routeS[i];
            for (int k = 0; k <= sub; k++) {
                float t = (float)k / (float)sub;
                float cx = s_routeP[i].x +
                           (s_routeP[i + 1].x - s_routeP[i].x) * t;
                float cz = s_routeP[i].y +
                           (s_routeP[i + 1].y - s_routeP[i].y) * t;
                float nx = nxI + (nxJ - nxI) * t;
                float nz = nzI + (nzJ - nzI) * t;
                float nl = sqrtf(nx * nx + nz * nz);
                if (nl < 1e-5f) { nx = nxI; nz = nzI; } else { nx /= nl; nz /= nl; }
                float off = RouteHalfIP(i, i + 1, t, side);
                cx += nx * off * side;
                cz += nz * off * side;
                float u = (s_routeS[i] + ds * t) * 0.5f;
                RailCross(&mb, cx, cz, nx, nz, side, u, vB);
                if (k > 0)
                    RailBands(&mb, vA, vB, side);
                memcpy(vA, vB, sizeof(int) * RAIL_PN);
            }
            /* postes cada 4 m de arco (patron touge: postes regulares
             * detras de la viga) */
            int q0 = (int)(s_routeS[i] / 4.0f) + 1;
            int q1 = (int)(s_routeS[i + 1] / 4.0f);
            for (int q = q0; q <= q1; q++) {
                float t = (float)q * 4.0f;
                t = (t - s_routeS[i]) / ds;
                if (t < 0.0f || t > 1.0f) continue;
                float cx = s_routeP[i].x +
                           (s_routeP[i + 1].x - s_routeP[i].x) * t;
                float cz = s_routeP[i].y +
                           (s_routeP[i + 1].y - s_routeP[i].y) * t;
                float nx = nxI + (nxJ - nxI) * t;
                float nz = nzI + (nzJ - nzI) * t;
                float nl = sqrtf(nx * nx + nz * nz);
                if (nl > 1e-5f) { nx /= nl; nz /= nl; }
                RailPost(&mb, cx, cz, nx, nz, side,
                         RouteHalfIP(i, i + 1, t, side));
            }
        }
    }
    if (MB_Build(&mb, out)) {
        out->materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_wallTex;
        return true;
    }
    return false;
}

static bool BuildCurbsChunk(int ci, int cj, Model *out)
{
    float x0 = JPN_WIN_X0 + (float)ci * JPN_CHUNK_SIZE;
    float z0 = JPN_WIN_Z0 + (float)cj * JPN_CHUNK_SIZE;
    MeshBuilder mb;
    MB_Init(&mb);
    for (int i = 1; i + 1 < s_routeN; i++) {
        float mx = 0.5f * (s_routeP[i].x + s_routeP[i + 1].x);
        float mz = 0.5f * (s_routeP[i].y + s_routeP[i + 1].y);
        if (mx < x0 || mx >= x0 + JPN_CHUNK_SIZE ||
            mz < z0 || mz >= z0 + JPN_CHUNK_SIZE) continue;
        int a = i > 4 ? i - 4 : 0;
        int b = i + 4 < s_routeN ? i + 4 : s_routeN - 1;
        float Dx = s_routeP[b].x - 2.0f * s_routeP[i].x + s_routeP[a].x;
        float Dz = s_routeP[b].y - 2.0f * s_routeP[i].y + s_routeP[a].y;
        float Dl = sqrtf(Dx * Dx + Dz * Dz);
        if (Dl < 0.55f) continue;
        float nx, nz;
        SideNormal(i, &nx, &nz);
        float dn = (Dx * nx + Dz * nz) / Dl;
        if (fabsf(dn) < 0.30f) continue;
        float sgn = (dn > 0.0f) ? -1.0f : 1.0f;
        for (int k = 0; k < 4; k++) {
            float t0 = (float)k / 4.0f;
            float t1 = (float)(k + 1) / 4.0f;
            float ax = s_routeP[i].x + (s_routeP[i + 1].x - s_routeP[i].x) * t0;
            float az = s_routeP[i].y + (s_routeP[i + 1].y - s_routeP[i].y) * t0;
            float bx = s_routeP[i].x + (s_routeP[i + 1].x - s_routeP[i].x) * t1;
            float bz = s_routeP[i].y + (s_routeP[i + 1].y - s_routeP[i].y) * t1;
            int hside = (sgn > 0.0f) ? -1 : 1;
            float inL = (RouteHalfIdx(i, hside) - 0.90f) * sgn;
            float outL = (RouteHalfIdx(i, hside) - 0.05f) * sgn;
            float pax = ax + nx * inL, paz = az + nz * inL;
            float pox = ax + nx * outL, poz = az + nz * outL;
            float pbx = bx + nx * inL, pbz = bz + nz * inL;
            float pqx = bx + nx * outL, pqz = bz + nz * outL;
            float ya = JapRoadSurf(pax, paz) + 0.07f;
            float yo = JapRoadSurf(pox, poz) + 0.07f;
            float yc = JapRoadSurf(pbx, pbz) + 0.07f;
            float yd = JapRoadSurf(pqx, pqz) + 0.07f;
            Color cc = ((i * 4 + k) & 1) ? (Color) { 198, 42, 42, 255 }
                                         : (Color) { 232, 232, 232, 255 };
            int v0 = MB_VertUV(&mb, pax, ya, paz, 0.0f, 0.0f, cc);
            int v1 = MB_VertUV(&mb, pox, yo, poz, 0.0f, 0.0f, cc);
            int v2 = MB_VertUV(&mb, pqx, yd, pqz, 0.0f, 0.0f, cc);
            int v3 = MB_VertUV(&mb, pbx, yc, pbz, 0.0f, 0.0f, cc);
            if (sgn > 0.0f) {
                MB_Tri(&mb, v0, v3, v2);
                MB_Tri(&mb, v0, v2, v1);
            } else {
                MB_Tri(&mb, v0, v1, v2);
                MB_Tri(&mb, v0, v2, v3);
            }
            int f0 = MB_VertUV(&mb, pox, yo, poz, 0.0f, 0.0f, cc);
            int f1 = MB_VertUV(&mb, pqx, yd, pqz, 0.0f, 0.0f, cc);
            int f2 = MB_VertUV(&mb, pqx, yd - 0.12f, pqz, 0.0f, 0.0f, cc);
            int f3 = MB_VertUV(&mb, pox, yo - 0.12f, poz, 0.0f, 0.0f, cc);
            if (sgn < 0.0f) {
                MB_Tri(&mb, f0, f1, f2);
                MB_Tri(&mb, f0, f2, f3);
            } else {
                MB_Tri(&mb, f1, f0, f3);
                MB_Tri(&mb, f1, f3, f2);
            }
        }
    }
    for (int i = 0; i < s_routeN - 1; i++) {
        if (!(s_routeFlags[i] & 1u) || !(s_routeFlags[i + 1] & 1u)) continue;
        float mx = 0.5f * (s_routeP[i].x + s_routeP[i + 1].x);
        float mz = 0.5f * (s_routeP[i].y + s_routeP[i + 1].y);
        if (mx < x0 || mx >= x0 + JPN_CHUNK_SIZE ||
            mz < z0 || mz >= z0 + JPN_CHUNK_SIZE) continue;
        int side = (RouteHalfIdx(i, 1) > RouteHalfIdx(i, -1)) ? 1 : -1;
        float lat0 = RouteHalfIdx(i, side);
        float lat1 = RouteHalfIdx(i + 1, side);
        float inner0 = lat0 < RouteHalfIdx(i, -side) ? lat0 : RouteHalfIdx(i, -side);
        float inner1 = lat1 < RouteHalfIdx(i + 1, -side) ? lat1 : RouteHalfIdx(i + 1, -side);
        float nx, nz, nx2, nz2;
        SideNormal(i, &nx, &nz);
        SideNormal(i + 1, &nx2, &nz2);
        float ax = s_routeP[i].x + nx * inner0 * side;
        float az = s_routeP[i].y + nz * inner0 * side;
        float bx = s_routeP[i + 1].x + nx2 * inner1 * side;
        float bz = s_routeP[i + 1].y + nz2 * inner1 * side;
        float cx = s_routeP[i].x + nx * lat0 * side;
        float cz = s_routeP[i].y + nz * lat0 * side;
        float dx = s_routeP[i + 1].x + nx2 * lat1 * side;
        float dz = s_routeP[i + 1].y + nz2 * lat1 * side;
        float ya = JapRoadSurf(ax, az) + 0.03f;
        float yb = JapRoadSurf(bx, bz) + 0.03f;
        float yc = JapRoadSurf(cx, cz) + 0.03f;
        float yd = JapRoadSurf(dx, dz) + 0.03f;
        Color cc = (((int)(s_routeS[i] / 4.0f)) & 1) ? (Color) { 198, 42, 42, 255 }
                                                     : (Color) { 232, 232, 232, 255 };
        int v0 = MB_VertUV(&mb, ax, ya, az, 0.0f, 0.0f, cc);
        int v1 = MB_VertUV(&mb, bx, yb, bz, 0.0f, 0.0f, cc);
        int v2 = MB_VertUV(&mb, dx, yd, dz, 0.0f, 0.0f, cc);
        int v3 = MB_VertUV(&mb, cx, yc, cz, 0.0f, 0.0f, cc);
        if (side > 0) {
            MB_Tri(&mb, v0, v3, v2);
            MB_Tri(&mb, v0, v2, v1);
        } else {
            MB_Tri(&mb, v0, v1, v2);
            MB_Tri(&mb, v0, v2, v3);
        }
    }
    return MB_Build(&mb, out);
}

static bool BuildSignsChunk(int ci, int cj, Model *out)
{
    int slot = cj * JPN_CHUNK_N + ci;
    if (!s_signChunkStart || s_signChunkStart[slot] == s_signChunkStart[slot + 1]) return false;
    MeshBuilder mb;
    MB_Init(&mb);
    Color post = { 138, 138, 142, 255 };
    Color back = { 168, 168, 172, 255 };
    Color face = { 255, 255, 255, 255 };
    for (int k = s_signChunkStart[slot]; k < s_signChunkStart[slot + 1]; k++) {
        SignDef *sg = &s_signs[s_signChunkItems[k]];
        if (sg->kind == 2) {
            MB_AddBox(&mb, sg->x, sg->y + 1.55f, sg->z, 0.07f, 1.55f, 0.07f,
                      0.0f, 0.0f, post);
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 2.30f, sg->y + 3.10f, sg->yaw,
                       0.42f, 0.031f, 0.469f, 0.531f, 0.969f, face);
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 2.30f, sg->y + 3.10f,
                       sg->yaw + 3.14159f, 0.42f, 0.005f, 0.005f, 0.005f, 0.005f, back);
        } else if (sg->kind == 0) {
            MB_AddBox(&mb, sg->x, sg->y + 1.00f, sg->z, 0.06f, 1.00f, 0.06f,
                      0.0f, 0.0f, post);
            float u0 = (sg->dir > 0) ? 0.031f : 0.3125f;
            float u1 = (sg->dir > 0) ? 0.281f : 0.5625f;
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 1.45f, sg->y + 2.25f, sg->yaw,
                       0.40f, u0, u1, 0.219f, 0.469f, face);
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 1.45f, sg->y + 2.25f,
                       sg->yaw + 3.14159f, 0.40f, 0.005f, 0.005f, 0.005f, 0.005f, back);
        } else if (sg->kind == 3) {
            /* B7: ceda el paso (triangulo invertido) en la entrada del nucleo */
            MB_AddBox(&mb, sg->x, sg->y + 1.30f, sg->z, 0.06f, 1.30f, 0.06f,
                      0.0f, 0.0f, post);
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 1.85f, sg->y + 2.75f, sg->yaw,
                       0.46f, 0.6328f, 0.8672f, 0.2656f, 0.0469f, face);
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 1.85f, sg->y + 2.75f,
                       sg->yaw + 3.14159f, 0.46f, 0.005f, 0.005f, 0.005f, 0.005f, back);
        } else if (sg->kind == 4 || sg->kind == 5) {
            /* B7: limites de velocidad por zona (50 nucleo, 60 rural) */
            MB_AddBox(&mb, sg->x, sg->y + 1.20f, sg->z, 0.06f, 1.20f, 0.06f,
                      0.0f, 0.0f, post);
            float vb = (sg->kind == 4) ? 0.5469f : 0.8281f;
            float vt = (sg->kind == 4) ? 0.3281f : 0.6094f;
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 1.70f, sg->y + 2.42f, sg->yaw,
                       0.36f, 0.6328f, 0.8672f, vb, vt, face);
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 1.70f, sg->y + 2.42f,
                       sg->yaw + 3.14159f, 0.36f, 0.005f, 0.005f, 0.005f, 0.005f, back);
        } else if (sg->kind == 7) {
            /* B7: velocidad aconsejada 40 antes de horquillas (circulo
             * azul, tile x[140,164] x y[0,24] del atlas) */
            MB_AddBox(&mb, sg->x, sg->y + 1.20f, sg->z, 0.05f, 1.20f, 0.05f,
                      0.0f, 0.0f, post);
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 1.67f, sg->y + 2.03f,
                       sg->yaw, 0.36f, 0.546875f, 0.640625f, 0.09375f, 0.0f,
                       face);
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 1.67f, sg->y + 2.03f,
                       sg->yaw + 3.14159f, 0.36f, 0.005f, 0.005f, 0.005f,
                       0.005f, back);
        } else if (sg->kind == 6) {
            /* B7: cartel de cumbre (panel azul con montanas, tile
             * x[132,252] x y[226,254] del atlas) */
            MB_AddBox(&mb, sg->x, sg->y + 1.45f, sg->z, 0.06f, 1.45f, 0.06f,
                      0.0f, 0.0f, post);
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 2.05f, sg->y + 2.61f, sg->yaw,
                       0.95f, 0.5156f, 0.9844f, 0.9922f, 0.8828f, face);
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 2.05f, sg->y + 2.61f,
                       sg->yaw + 3.14159f, 0.95f, 0.005f, 0.005f, 0.005f, 0.005f, back);
        } else {
            MB_AddBox(&mb, sg->x, sg->y + 0.80f, sg->z, 0.05f, 0.80f, 0.05f,
                      0.0f, 0.0f, post);
            float u0 = 0.031f, u1 = 0.531f;
            if (sg->dir < 0) {
                u0 = 0.531f;
                u1 = 0.031f;
            }
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 0.95f, sg->y + 1.45f, sg->yaw,
                       0.64f, u0, u1, 0.0625f, 0.1875f, face);
            MB_AddFace(&mb, sg->x, sg->z, sg->y + 0.95f, sg->y + 1.45f,
                       sg->yaw + 3.14159f, 0.64f, 0.005f, 0.005f, 0.005f, 0.005f, back);
        }
    }
    if (MB_Build(&mb, out)) {
        out->materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_signTex;
        if (s_cutoutLoaded) out->materials[0].shader = s_cutout;
        return true;
    }
    return false;
}

static void EmitBuilding(MeshBuilder *mb, int b)
{
    int m = s_blds[b].n;
    float base = s_blds[b].base;
    float top = base + s_blds[b].h;
    /* P22a/P22b: hash determinista por INDICE de edificio. El LCG compartido
     * secuencial hacia el tinte dependiente del orden global de emision */
    unsigned int hsh = (unsigned int)b * 2654435761u + 0x9E3779B9u;
    hsh ^= hsh >> 15;
    hsh *= 2246822519u;
    hsh ^= hsh >> 13;
    int tint = (int)((hsh >> 8) & 0x1F);
    Color wall = { (unsigned char)(196 + tint), (unsigned char)(190 + tint),
                   (unsigned char)(176 + tint), 255 };
    Color parapet = { (unsigned char)(167 + tint * 3 / 4),
                      (unsigned char)(161 + tint * 3 / 4),
                      (unsigned char)(149 + tint * 3 / 4), 255 };
    static const Color ROOF3[3] = {
        { 104, 94, 88, 255 }, { 84, 78, 76, 255 }, { 118, 100, 88, 255 }
    };
    Color roof = ROOF3[(hsh >> 14) % 3];
    Color zocalo = { 88, 84, 78, 255 };
    /* UV plano del atlas de fachadas: punto de muro liso (PIL 40,140);
     * techo/zocalo/parapeto/ventanas lo muestrean y su color lo da el
     * color de vertice (multiplicado por el texel ~0.91) */
    float fu = 0.15625f, fv = 0.546875f;
    float zoc = 0.35f * s_blds[b].h;
    if (zoc > 2.2f) zoc = 2.2f;
    if (zoc < 0.5f) zoc = 0.5f;
    float uoff = 0.1f + (float)((hsh >> 20) & 3u) * 0.75f;
    int *ring = (int *)malloc(sizeof(int) * (size_t)m);
    for (int k = 0; k < m; k++) {
        float x = s_blds[b].poly[k * 2 + 0];
        float z = s_blds[b].poly[k * 2 + 1];
        ring[k] = MB_VertUV(mb, x, top, z, fu, fv, roof);
    }
    for (int k = 1; k < m - 1; k++) {
        MB_Tri(mb, ring[0], ring[k], ring[k + 1]);
    }
    for (int k = 0; k < m; k++) {
        int k2 = (k + 1) % m;
        float ax = s_blds[b].poly[k * 2 + 0], az = s_blds[b].poly[k * 2 + 1];
        float bx = s_blds[b].poly[k2 * 2 + 0], bz = s_blds[b].poly[k2 * 2 + 1];
        float ex = bx - ax, ez = bz - az;
        float el = sqrtf(ex * ex + ez * ez);
        float ub = uoff + el / 3.0f;
        float vtop = (top - (base + zoc)) / 3.1f;
        int a0 = MB_VertUV(mb, ax, base + zoc, az, uoff, 0.0f, wall);
        int a1 = MB_VertUV(mb, ax, top, az, uoff, vtop, wall);
        int b0 = MB_VertUV(mb, bx, base + zoc, bz, ub, 0.0f, wall);
        int b1 = MB_VertUV(mb, bx, top, bz, ub, vtop, wall);
        MB_Tri(mb, a0, a1, b0);
        MB_Tri(mb, a1, b1, b0);
        /* zocalo (P22a): franja plana de color de vertice hasta base+zoc */
        int z0 = MB_VertUV(mb, ax, base, az, fu, fv, zocalo);
        int z1 = MB_VertUV(mb, ax, base + zoc, az, fu, fv, zocalo);
        int z2 = MB_VertUV(mb, bx, base + zoc, bz, fu, fv, zocalo);
        int z3 = MB_VertUV(mb, bx, base, bz, fu, fv, zocalo);
        MB_Tri(mb, z0, z1, z2);
        MB_Tri(mb, z0, z2, z3);
        /* parapeto (P22b): cinta perimetral de 0.4 m sobre el peto */
        int p0 = MB_VertUV(mb, ax, top, az, fu, fv, parapet);
        int p1 = MB_VertUV(mb, ax, top + 0.4f, az, fu, fv, parapet);
        int p2 = MB_VertUV(mb, bx, top + 0.4f, bz, fu, fv, parapet);
        int p3 = MB_VertUV(mb, bx, top, bz, fu, fv, parapet);
        MB_Tri(mb, p0, p1, p2);
        MB_Tri(mb, p0, p2, p3);
    }
    /* P22b: cajas de servicio en techos grandes (AC/tanque), budget 12/chunk */
    if (s_roofBoxBudget > 0 && s_blds[b].h > 3.5f) {
        float area2 = 0.0f;
        float cx = 0.0f, cz = 0.0f;
        for (int k = 0; k < m; k++) {
            int k2 = (k + 1) % m;
            float x0 = s_blds[b].poly[k * 2 + 0], z0 = s_blds[b].poly[k * 2 + 1];
            float x1 = s_blds[b].poly[k2 * 2 + 0], z1 = s_blds[b].poly[k2 * 2 + 1];
            area2 += x0 * z1 - x1 * z0;
            cx += x0;
            cz += z0;
        }
        cx /= (float)m;
        cz /= (float)m;
        float area = 0.5f * fabsf(area2);
        if (area > 60.0f) {
            float rad = 0.3f * sqrtf(area);
            float ang = (float)((hsh >> 4) & 255u) * (6.28318f / 255.0f);
            int nbox = (area > 140.0f) ? 2 : 1;
            for (int nb = 0; nb < nbox && s_roofBoxBudget > 0; nb++) {
                float bx = cx + cosf(ang) * rad * (nb == 0 ? 0.4f : -0.5f);
                float bz = cz + sinf(ang) * rad * (nb == 0 ? 0.4f : -0.5f);
                MB_AddBox(mb, bx, top + 0.55f, bz, 0.65f, 0.35f, 0.45f,
                          fu, fv, parapet);
                s_roofBoxBudget--;
            }
        }
    }
    /* ventanas emisivas (M5): quads marcados con alpha 254 que JPN_BLD_FS
     * enciende de noche. Presupuesto: 64 quads por chunk, solo en las 2
     * aristas mas largas y edificios con >= 2 plantas */
    if (s_winBudget > 0 && s_blds[b].h >= 5.5f) {
        float cx = 0.0f, cz = 0.0f;
        for (int k = 0; k < m; k++) {
            cx += s_blds[b].poly[k * 2 + 0];
            cz += s_blds[b].poly[k * 2 + 1];
        }
        cx /= (float)m;
        cz /= (float)m;
        int floors = (int)(s_blds[b].h / 3.1f);
        if (floors > 3) floors = 3;
        int b1st = -1, b2nd = -1;
        float l1st = 3.5f, l2nd = 3.5f;
        for (int k = 0; k < m; k++) {
            int k2 = (k + 1) % m;
            float ex = s_blds[b].poly[k2 * 2 + 0] - s_blds[b].poly[k * 2 + 0];
            float ez = s_blds[b].poly[k2 * 2 + 1] - s_blds[b].poly[k * 2 + 1];
            float el = sqrtf(ex * ex + ez * ez);
            if (el > l1st) {
                l2nd = l1st;
                b2nd = b1st;
                l1st = el;
                b1st = k;
            } else if (el > l2nd) {
                l2nd = el;
                b2nd = k;
            }
        }
        int edges[2] = { b1st, b2nd };
        for (int pass = 0; pass < 2 && s_winBudget > 0; pass++) {
            int bk = edges[pass];
            if (bk < 0) continue;
            int bk2 = (bk + 1) % m;
            float ax = s_blds[b].poly[bk * 2 + 0], az = s_blds[b].poly[bk * 2 + 1];
            float bx = s_blds[b].poly[bk2 * 2 + 0], bz = s_blds[b].poly[bk2 * 2 + 1];
            float ex = bx - ax, ez = bz - az;
            float el = sqrtf(ex * ex + ez * ez);
            if (el < 3.5f) continue;
            float nx = -ez / el, nz = ex / el;
            float mx = 0.5f * (ax + bx), mz = 0.5f * (az + bz);
            if ((mx - cx) * nx + (mz - cz) * nz < 0.0f) {
                nx = -nx;
                nz = -nz;
            }
            float yaw = atanf(ex / ez);
            if (ez < 0.0f) yaw += 3.14159f;
            Color win = { 58, 62, 82, 255 };
            for (int f = 0; f < floors && s_winBudget > 0; f++) {
                float y0 = base + 1.2f + (float)f * 3.1f;
                if (y0 + 0.9f > top) break;
                s_mbAlpha = 254;
                MB_AddFace(mb, mx + nx * 0.05f, mz + nz * 0.05f, y0, y0 + 0.9f,
                           yaw, el * 0.55f, 0.15625f, 0.15625f, 0.546875f,
                           0.546875f, win);
                s_mbAlpha = 0;
                s_winBudget--;
            }
        }
    }
    free(ring);
}

/* B2: roca procedural (2 picos irregulares) para taludes y cortes; rompe
 * la silueta redonda de la montana. Winding: base CCW vista desde arriba
 * y tris (c[k], c[k+1], apex) = caras exteriores */
static void EmitRock(MeshBuilder *mb, float x, float y, float z, float sc,
                     unsigned int h, float alt)
{
    int shade = 96 + (int)((h >> 5) & 15u);
    if (alt > 1000.0f) shade += 22;
    Color rock = { (unsigned char)shade, (unsigned char)(shade - 3),
                   (unsigned char)(shade - 8), 255 };
    for (int pk = 0; pk < 2; pk++) {
        float ax = ((float)((h >> (pk * 7)) & 31u) / 31.0f - 0.5f) * 1.6f * sc;
        float az = ((float)((h >> (pk * 7 + 4)) & 31u) / 31.0f - 0.5f) * 1.6f * sc;
        float ph = (0.55f + 0.45f * (float)((h >> (3 + pk * 9)) & 7u) / 7.0f)
                   * 1.5f * sc;
        float bx = x + ax, bz = z + az;
        float R = 0.85f * sc;
        int c[4];
        c[0] = MB_VertUV(mb, bx - R, y, bz - 0.8f * R, 0.0f, 0.0f, rock);
        c[1] = MB_VertUV(mb, bx - 0.7f * R, y, bz + 0.9f * R, 0.0f, 0.0f, rock);
        c[2] = MB_VertUV(mb, bx + 0.8f * R, y, bz + R, 0.0f, 0.0f, rock);
        c[3] = MB_VertUV(mb, bx + 0.9f * R, y, bz - 0.7f * R, 0.0f, 0.0f, rock);
        int apex = MB_VertUV(mb, bx - ax * 0.4f, y + ph, bz - az * 0.4f,
                             0.0f, 0.0f, rock);
        for (int k = 0; k < 4; k++) MB_Tri(mb, c[k], c[(k + 1) & 3], apex);
    }
}

/* B5/#28: obra de tierra en cortes — muro donde el terreno corta la via
 * (hormigon en cortes altos, tierra en bajos) y cuneta sombreada pegada
 * al borde en el mismo lado */
static bool BuildEarthworksChunk(int ci, int cj, Model *out)
{
    float x0 = JPN_WIN_X0 + (float)ci * JPN_CHUNK_SIZE;
    float z0 = JPN_WIN_Z0 + (float)cj * JPN_CHUNK_SIZE;
    MeshBuilder mb;
    MB_Init(&mb);
    Color ditch = { 58, 55, 50, 255 };
    for (int i = 0; i < s_routeN - 1; i++) {
        float mx = 0.5f * (s_routeP[i].x + s_routeP[i + 1].x);
        float mz = 0.5f * (s_routeP[i].y + s_routeP[i + 1].y);
        if (mx < x0 || mx >= x0 + JPN_CHUNK_SIZE ||
            mz < z0 || mz >= z0 + JPN_CHUNK_SIZE) continue;
        for (int side = -1; side <= 1; side += 2) {
            float h = RouteHalfIdx(i, side);
            float nx, nz;
            SideNormal(i, &nx, &nz);
            float t2x = s_routeP[i].x + nx * (h + 2.2f) * side;
            float t2z = s_routeP[i].y + nz * (h + 2.2f) * side;
            float ry = s_routeY[i];
            float ty = JapHeightRaw(t2x, t2z);
            if (ty - ry < 0.55f) continue;
            float wh = ty - ry + 0.25f;
            if (wh > 2.6f) wh = 2.6f;
            float wx0 = s_routeP[i].x + nx * (h + 0.30f) * side;
            float wz0 = s_routeP[i].y + nz * (h + 0.30f) * side;
            float nx2, nz2;
            SideNormal(i + 1, &nx2, &nz2);
            float h1 = RouteHalfIdx(i + 1, side);
            float wx1 = s_routeP[i + 1].x + nx2 * (h1 + 0.30f) * side;
            float wz1 = s_routeP[i + 1].y + nz2 * (h1 + 0.30f) * side;
            float ry1 = s_routeY[i + 1];
            float p0 = s_routeS[i] * 0.35f;
            float p1 = s_routeS[i + 1] * 0.35f;
            float v1 = wh / 1.4f;
            /* B2: tierra (marron con variacion por tramo) en cortes bajos;
             * hormigon (textura wall.png, WHITE) en cortes altos */
            Color wcol = WHITE;
            if (wh < 1.6f) {
                unsigned int wh2 = (unsigned int)i * 2654435761u;
                wh2 ^= wh2 >> 13;
                wh2 *= 1274126177u;
                int tt = (int)((wh2 >> 7) & 7u);
                wcol = (Color) { (unsigned char)(132 + tt * 4),
                                 (unsigned char)(100 + tt * 3),
                                 (unsigned char)(70 + tt * 2), 255 };
            }
            int w0 = MB_VertUV(&mb, wx0, ry + 0.05f, wz0, p0, 0.0f, wcol);
            int w1 = MB_VertUV(&mb, wx1, ry1 + 0.05f, wz1, p1, 0.0f, wcol);
            int w2 = MB_VertUV(&mb, wx1, ry1 + 0.05f + wh, wz1, p1, v1, wcol);
            int w3 = MB_VertUV(&mb, wx0, ry + 0.05f + wh, wz0, p0, v1, wcol);
            if (side < 0) {
                MB_Tri(&mb, w0, w1, w2);
                MB_Tri(&mb, w0, w2, w3);
            } else {
                MB_Tri(&mb, w1, w0, w3);
                MB_Tri(&mb, w1, w3, w2);
            }
            float d0x = s_routeP[i].x + nx * (h + 0.05f) * side;
            float d0z = s_routeP[i].y + nz * (h + 0.05f) * side;
            float d1x = s_routeP[i].x + nx * (h + 0.80f) * side;
            float d1z = s_routeP[i].y + nz * (h + 0.80f) * side;
            float d2x = s_routeP[i + 1].x + nx2 * (h1 + 0.80f) * side;
            float d2z = s_routeP[i + 1].y + nz2 * (h1 + 0.80f) * side;
            float d3x = s_routeP[i + 1].x + nx2 * (h1 + 0.05f) * side;
            float d3z = s_routeP[i + 1].y + nz2 * (h1 + 0.05f) * side;
            int c0 = MB_Vert(&mb, d0x, ry + 0.03f, d0z, ditch);
            int c1 = MB_Vert(&mb, d3x, ry1 + 0.03f, d3z, ditch);
            int c2 = MB_Vert(&mb, d2x, JapShoulderY(d2x, d2z) + 0.06f, d2z, ditch);
            int c3 = MB_Vert(&mb, d1x, JapShoulderY(d1x, d1z) + 0.06f, d1z, ditch);
            if (side < 0) {
                MB_Tri(&mb, c0, c1, c2);
                MB_Tri(&mb, c0, c2, c3);
            } else {
                MB_Tri(&mb, c1, c0, c3);
                MB_Tri(&mb, c1, c3, c2);
            }
            /* B7 (M12): agua en la cuneta con lluvia (cubo >= 2): tira
             * azulada oscura sobre el fondo de la cuneta; los chunks ya se
             * invalidan al cambiar de cubo de lluvia */
            if ((int)(s_rainLevel * 4.0f) >= 2) {
                float e0x = s_routeP[i].x + nx * (h + 0.18f) * side;
                float e0z = s_routeP[i].y + nz * (h + 0.18f) * side;
                float e1x = s_routeP[i + 1].x + nx2 * (h1 + 0.18f) * side;
                float e1z = s_routeP[i + 1].y + nz2 * (h1 + 0.18f) * side;
                float e2x = s_routeP[i + 1].x + nx2 * (h1 + 0.62f) * side;
                float e2z = s_routeP[i + 1].y + nz2 * (h1 + 0.62f) * side;
                float e3x = s_routeP[i].x + nx * (h + 0.62f) * side;
                float e3z = s_routeP[i].y + nz * (h + 0.62f) * side;
                Color agua = { 34, 40, 52, 255 };
                int q0 = MB_Vert(&mb, e0x, ry + 0.09f, e0z, agua);
                int q1 = MB_Vert(&mb, e1x, ry1 + 0.09f, e1z, agua);
                int q2 = MB_Vert(&mb, e2x, JapShoulderY(e2x, e2z) + 0.11f,
                                 e2z, agua);
                int q3 = MB_Vert(&mb, e3x, JapShoulderY(e3x, e3z) + 0.11f,
                                 e3z, agua);
                if (side < 0) {
                    MB_Tri(&mb, q0, q1, q2);
                    MB_Tri(&mb, q0, q2, q3);
                } else {
                    MB_Tri(&mb, q1, q0, q3);
                    MB_Tri(&mb, q1, q3, q2);
                }
            }
        }
    }
    /* B2: rocas en taludes y cortes cercanos a la via (budget 28/chunk) */
    int rockBudget = 28;
    for (int i = 0; i < s_routeN - 1 && rockBudget > 0; i++) {
        float mx = 0.5f * (s_routeP[i].x + s_routeP[i + 1].x);
        float mz = 0.5f * (s_routeP[i].y + s_routeP[i + 1].y);
        if (mx < x0 || mx >= x0 + JPN_CHUNK_SIZE ||
            mz < z0 || mz >= z0 + JPN_CHUNK_SIZE) continue;
        float dT2 = (mx - JPN_TOWN_X) * (mx - JPN_TOWN_X) +
                    (mz - JPN_TOWN_Z) * (mz - JPN_TOWN_Z);
        if (dT2 < JPN_TOWN_R * JPN_TOWN_R * 0.64f) continue;
        for (int side = -1; side <= 1 && rockBudget > 0; side += 2) {
            unsigned int rh = (unsigned int)(i * 2 + (side > 0 ? 1 : 0) + 7919u)
                              * 2654435761u;
            rh ^= rh >> 13;
            rh *= 1274126177u;
            rh ^= rh >> 16;
            float r0 = (float)(rh & 255) / 255.0f;
            float r1 = (float)((rh >> 8) & 255) / 255.0f;
            float r2 = (float)((rh >> 16) & 255) / 255.0f;
            if (r0 > 0.42f) continue;
            float nx, nz;
            SideNormal(i, &nx, &nz);
            float h = RouteHalfIdx(i, side);
            float off = h + 4.5f + r1 * 7.0f;
            float px = s_routeP[i].x + nx * off * side;
            float pz = s_routeP[i].y + nz * off * side;
            float gy = JapShoulderY(px, pz);
            float ry = s_routeY[i];
            float sA = JapHeightRaw(px + 3.0f, pz) - JapHeightRaw(px - 3.0f, pz);
            float sB = JapHeightRaw(px, pz + 3.0f) - JapHeightRaw(px, pz - 3.0f);
            float slope = sqrtf(sA * sA + sB * sB) / 6.0f;
            bool cut = gy - ry > 0.8f;
            if (!cut && slope < 0.40f) continue;
            float sc = 0.9f + r2 * 1.7f;
            if (ry > 1000.0f) sc *= 1.25f;
            EmitRock(&mb, px, gy - 0.25f, pz, sc, rh, ry);
            rockBudget--;
        }
    }
    if (MB_Build(&mb, out)) {
        out->materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_wallTex;
        return true;
    }
    return false;
}

/* B5/#28: chevron amarillo/negro en horquillas (r < 30 m), cara mirando al
 * conductor que llega: normal de placa = -tangente */
static void EmitChevron(MeshBuilder *mb, float x, float z, float gy, float yaw)
{
    Color yel = { 244, 196, 48, 255 };
    Color blk = { 26, 24, 22, 255 };
    Color bak = { 96, 94, 90, 255 };
    MB_AddBox(mb, x, gy + 0.65f, z, 0.05f, 0.65f, 0.05f, 0.0f, 0.0f, blk);
    float rx = cosf(yaw), rz = -sinf(yaw);
    float y0 = gy + 1.10f, y1 = gy + 1.86f;
    for (int k = 0; k < 3; k++) {
        float off = 0.40f * (float)(k - 1);
        MB_AddFace(mb, x + rx * off, z + rz * off, y0, y1, yaw, 0.20f,
                   0.0f, 0.0f, 0.0f, 0.0f, (k == 1) ? blk : yel);
    }
    MB_AddFace(mb, x - rx * 0.02f, z - rz * 0.02f, y0, y1, yaw + 3.14159f,
               0.60f, 0.0f, 0.0f, 0.0f, 0.0f, bak);
}

static bool BuildChevronsChunk(int ci, int cj, Model *out)
{
    float x0 = JPN_WIN_X0 + (float)ci * JPN_CHUNK_SIZE;
    float z0 = JPN_WIN_Z0 + (float)cj * JPN_CHUNK_SIZE;
    MeshBuilder mb;
    MB_Init(&mb);
    for (int i = 2; i + 2 < s_routeN; i++) {
        float mx = 0.5f * (s_routeP[i].x + s_routeP[i + 1].x);
        float mz = 0.5f * (s_routeP[i].y + s_routeP[i + 1].y);
        if (mx < x0 || mx >= x0 + JPN_CHUNK_SIZE ||
            mz < z0 || mz >= z0 + JPN_CHUNK_SIZE) continue;
        if ((i & 1) != 0) continue;
        float ax = s_routeP[i - 2].x, az = s_routeP[i - 2].y;
        float bx = s_routeP[i + 2].x, bz = s_routeP[i + 2].y;
        float chL = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
        if (chL < 1e-4f) continue;
        float Dx = s_routeP[i + 2].x - 2.0f * s_routeP[i].x + ax;
        float Dz = s_routeP[i + 2].y - 2.0f * s_routeP[i].y + az;
        float Dl = sqrtf(Dx * Dx + Dz * Dz);
        if (Dl < 1e-5f) continue;
        float r = chL * chL / (8.0f * Dl);
        if (r > 30.0f) continue;
        float nx, nz;
        SideNormal(i, &nx, &nz);
        float dn = (Dx * nx + Dz * nz) / Dl;
        int side = (dn > 0.0f) ? -1 : 1;
        float h = RouteHalfIdx(i, side);
        float px = s_routeP[i].x + nx * (h + 1.4f) * side;
        float pz = s_routeP[i].y + nz * (h + 1.4f) * side;
        float gy = JapShoulderY(px, pz);
        float tx = s_routeP[i + 1].x - s_routeP[i].x;
        float tz = s_routeP[i + 1].y - s_routeP[i].y;
        float ln = sqrtf(tx * tx + tz * tz);
        if (ln < 1e-6f) continue;
        tx /= ln;
        tz /= ln;
        EmitChevron(&mb, px, pz, gy, atan2f(-tx, -tz));
    }
    return MB_Build(&mb, out);
}

/* B3: bandas rojas/blancas de emergencia en el borde exterior de las
 * horquillas (r < 30 m), pintadas sobre el ribbon con lift minimo;
 * alternancia por arco global (2.0 m por franja) para empalmar chunks */
static bool BuildHairpinBandsChunk(int ci, int cj, Model *out)
{
    float x0 = JPN_WIN_X0 + (float)ci * JPN_CHUNK_SIZE;
    float z0 = JPN_WIN_Z0 + (float)cj * JPN_CHUNK_SIZE;
    MeshBuilder mb;
    MB_Init(&mb);
    Color red = { 196, 38, 30, 255 };
    Color wht = { 238, 235, 228, 255 };
    for (int i = 2; i + 3 < s_routeN; i++) {
        float mx = 0.5f * (s_routeP[i].x + s_routeP[i + 1].x);
        float mz = 0.5f * (s_routeP[i].y + s_routeP[i + 1].y);
        if (mx < x0 || mx >= x0 + JPN_CHUNK_SIZE ||
            mz < z0 || mz >= z0 + JPN_CHUNK_SIZE) continue;
        float ax = s_routeP[i - 2].x, az = s_routeP[i - 2].y;
        float bx = s_routeP[i + 2].x, bz = s_routeP[i + 2].y;
        float chL = sqrtf((bx - ax) * (bx - ax) + (bz - az) * (bz - az));
        if (chL < 1e-4f) continue;
        float Dx = s_routeP[i + 2].x - 2.0f * s_routeP[i].x + ax;
        float Dz = s_routeP[i + 2].y - 2.0f * s_routeP[i].y + az;
        float Dl = sqrtf(Dx * Dx + Dz * Dz);
        if (Dl < 1e-5f) continue;
        float r = chL * chL / (8.0f * Dl);
        float nx, nz;
        SideNormal(i, &nx, &nz);
        float dn = (Dx * nx + Dz * nz) / Dl;
        int side = (dn > 0.0f) ? -1 : 1;
        float h = RouteHalfIdx(i, side);
        /* B7: postes delineadores en el exterior de la curva (r < 40 m,
         * uno cada ~12 m de arco), blancos con banda roja superior */
        if (r < 40.0f &&
            (int)(s_routeS[i] / 12.0f) != (int)(s_routeS[i - 1] / 12.0f)) {
            float off = h + 0.55f;
            float dpx = s_routeP[i].x + nx * off * side;
            float dpz = s_routeP[i].y + nz * off * side;
            float gy = JapRoadSurf(dpx, dpz);
            MB_AddBox(&mb, dpx, gy + 0.40f, dpz,
                      0.045f, 0.40f, 0.045f, 0.15625f, 0.546875f, wht);
            MB_AddBox(&mb, dpx, gy + 0.71f, dpz,
                      0.048f, 0.09f, 0.048f, 0.15625f, 0.546875f, red);
        }
        float nx2, nz2;
        SideNormal(i + 1, &nx2, &nz2);
        float h1 = RouteHalfIdx(i + 1, side);
        /* B7: marcas de derrapaje en la aproximacion a la horquilla (curva
         * cerrada mas adelante, r < 25 m): dos trazos oscuros siguiendo la
         * trazada hacia el exterior, intermitentes cada 16 m de arco */
        {
            int ja = (i + 8 < s_routeN) ? i + 8 : s_routeN - 1;
            int jb = (ja + 4 < s_routeN) ? ja + 4 : s_routeN - 1;
            int jc = (ja - 4 > 0) ? ja - 4 : 0;
            float ax2 = s_routeP[jb].x, az2 = s_routeP[jb].y;
            float bx2 = s_routeP[jc].x, bz2 = s_routeP[jc].y;
            float cx2 = s_routeP[ja].x, cz2 = s_routeP[ja].y;
            float chL2 = sqrtf((bx2 - ax2) * (bx2 - ax2) +
                               (bz2 - az2) * (bz2 - az2));
            if (chL2 > 1e-4f) {
                float Dx2 = bx2 - 2.0f * cx2 + ax2;
                float Dz2 = bz2 - 2.0f * cz2 + az2;
                float Dl2 = sqrtf(Dx2 * Dx2 + Dz2 * Dz2);
                float r2 = (Dl2 > 1e-5f) ? chL2 * chL2 / (8.0f * Dl2)
                                         : 1e9f;
                if (r2 < 25.0f && (((int)(s_routeS[i] / 16.0f)) & 1)) {
                    Color skid = { 54, 52, 50, 255 };
                    float la[2][2] = { { h - 0.85f, h - 1.15f },
                                       { h - 1.25f, h - 1.55f } };
                    for (int q = 0; q < 2; q++) {
                        float p0x = s_routeP[i].x + nx * la[q][0] * side;
                        float p0z = s_routeP[i].y + nz * la[q][0] * side;
                        float p1x = s_routeP[i].x + nx * la[q][1] * side;
                        float p1z = s_routeP[i].y + nz * la[q][1] * side;
                        float p2x = s_routeP[i + 1].x + nx2 * la[q][0] * side;
                        float p2z = s_routeP[i + 1].y + nz2 * la[q][0] * side;
                        float p3x = s_routeP[i + 1].x + nx2 * la[q][1] * side;
                        float p3z = s_routeP[i + 1].y + nz2 * la[q][1] * side;
                        float ym0 = JapRoadSurf(p0x, p0z) + 0.02f;
                        float ym1 = JapRoadSurf(p1x, p1z) + 0.02f;
                        float ym2 = JapRoadSurf(p2x, p2z) + 0.02f;
                        float ym3 = JapRoadSurf(p3x, p3z) + 0.02f;
                        int w0 = MB_VertUV(&mb, p0x, ym0, p0z, 0.15625f, 0.546875f, skid);
                        int w1 = MB_VertUV(&mb, p1x, ym1, p1z, 0.15625f, 0.546875f, skid);
                        int w2 = MB_VertUV(&mb, p2x, ym2, p2z, 0.15625f, 0.546875f, skid);
                        int w3 = MB_VertUV(&mb, p3x, ym3, p3z, 0.15625f, 0.546875f, skid);
                        if (side > 0) {
                            MB_Tri(&mb, w0, w3, w2);
                            MB_Tri(&mb, w0, w2, w1);
                        } else {
                            MB_Tri(&mb, w0, w1, w2);
                            MB_Tri(&mb, w0, w2, w3);
                        }
                    }
                }
            /* B7: flechas pintadas en los carriles de llegada (r < 25 m
             * adelante, una cada ~48 m de arco, una por sentido) */
            if (r2 < 25.0f &&
                (int)(s_routeS[i] / 48.0f) != (int)(s_routeS[i - 1] / 48.0f)) {
                Color arc = { 240, 238, 232, 255 };
                float tx3 = s_routeP[i + 2].x - s_routeP[i - 2].x;
                float tz3 = s_routeP[i + 2].y - s_routeP[i - 2].y;
                float tl3 = sqrtf(tx3 * tx3 + tz3 * tz3);
                if (tl3 > 1e-4f) {
                    tx3 /= tl3;
                    tz3 /= tl3;
                    float lsc = RouteHalfAtS(s_routeS[i], 0) * (1.0f / 4.0f);
                    float ay = JapRoadSurf(s_routeP[i].x, s_routeP[i].y) +
                               0.05f;
                    for (int d = 1; d >= -1; d -= 2) {
                        float ux = tx3 * (float)d, uz = tz3 * (float)d;
                        float ox = s_routeP[i].x + tz3 * (float)d * 1.9f * lsc;
                        float oz = s_routeP[i].y - tx3 * (float)d * 1.9f * lsc;
                        float pxr = -uz, pzr = ux;
                        float a0x = ox - ux * 0.75f + pxr * 0.10f;
                        float a0z = oz - uz * 0.75f + pzr * 0.10f;
                        float a1x = ox - ux * 0.75f - pxr * 0.10f;
                        float a1z = oz - uz * 0.75f - pzr * 0.10f;
                        float a2x = ox + ux * 0.15f - pxr * 0.10f;
                        float a2z = oz + uz * 0.15f - pzr * 0.10f;
                        float a3x = ox + ux * 0.15f + pxr * 0.10f;
                        float a3z = oz + uz * 0.15f + pzr * 0.10f;
                        int f0 = MB_VertUV(&mb, a0x, ay, a0z, 0.15625f, 0.546875f, arc);
                        int f1 = MB_VertUV(&mb, a1x, ay, a1z, 0.15625f, 0.546875f, arc);
                        int f2 = MB_VertUV(&mb, a2x, ay, a2z, 0.15625f, 0.546875f, arc);
                        int f3 = MB_VertUV(&mb, a3x, ay, a3z, 0.15625f, 0.546875f, arc);
                        MB_Tri(&mb, f0, f1, f2);
                        MB_Tri(&mb, f0, f2, f3);
                        MB_Tri(&mb, f0, f2, f1);
                        MB_Tri(&mb, f0, f3, f2);
                        float b0x = ox + ux * 0.15f + pxr * 0.30f;
                        float b0z = oz + uz * 0.15f + pzr * 0.30f;
                        float b1x = ox + ux * 0.15f - pxr * 0.30f;
                        float b1z = oz + uz * 0.15f - pzr * 0.30f;
                        float b2x = ox + ux * 0.60f;
                        float b2z = oz + uz * 0.60f;
                        int g0 = MB_VertUV(&mb, b0x, ay, b0z, 0.15625f, 0.546875f, arc);
                        int g1 = MB_VertUV(&mb, b1x, ay, b1z, 0.15625f, 0.546875f, arc);
                        int g2 = MB_VertUV(&mb, b2x, ay, b2z, 0.15625f, 0.546875f, arc);
                        MB_Tri(&mb, g0, g1, g2);
                        MB_Tri(&mb, g0, g2, g1);
                    }
                }
            }
            }
        }
        /* B7: pasos de cebra en nucleos urbanos, uno cada ~160 m de arco:
         * 6 franjas blancas cruzando la calzada (0.45 m franja / 0.45 m hueco);
         * la frontera de 160 m detectada cae en el segmento (i-1 -> i) */
        if (TrafficUrbanAt(mx, mz) &&
            (int)(s_routeS[i] / 160.0f) != (int)(s_routeS[i - 1] / 160.0f)) {
            Color zeb = { 232, 230, 224, 255 };
            float segL = s_routeS[i] - s_routeS[i - 1];
            if (segL > 1e-4f) {
                float sB = floorf(s_routeS[i] / 160.0f) * 160.0f;
                float t0 = sB - s_routeS[i - 1];
                if (t0 + 5.4f > segL) t0 = segL - 5.4f;
                if (t0 < 0.0f) t0 = 0.0f;
                float nxm, nzm;
                SideNormal(i - 1, &nxm, &nzm);
                float hm = RouteHalfIdx(i - 1, side);
                for (int k = 0; k < 6; k++) {
                    float ta = t0 + (float)k * 0.9f;
                    float tb = ta + 0.45f;
                    if (tb > segL) break;
                    float fa = ta / segL, fb = tb / segL;
                    float pax = s_routeP[i - 1].x + (s_routeP[i].x - s_routeP[i - 1].x) * fa;
                    float paz = s_routeP[i - 1].y + (s_routeP[i].y - s_routeP[i - 1].y) * fa;
                    float pbx = s_routeP[i - 1].x + (s_routeP[i].x - s_routeP[i - 1].x) * fb;
                    float pbz = s_routeP[i - 1].y + (s_routeP[i].y - s_routeP[i - 1].y) * fb;
                    float nax = nxm + (nx - nxm) * fa, naz = nzm + (nz - nzm) * fa;
                    float nbx = nxm + (nx - nxm) * fb, nbz = nzm + (nz - nzm) * fb;
                    float hal = (hm + (h - hm) * fa) * 0.92f;
                    float hbl = (hm + (h - hm) * fb) * 0.92f;
                    float q0x = pax - nax * hal, q0z = paz - naz * hal;
                    float q1x = pax + nax * hal, q1z = paz + naz * hal;
                    float q2x = pbx + nbx * hbl, q2z = pbz + nbz * hbl;
                    float q3x = pbx - nbx * hbl, q3z = pbz - nbz * hbl;
                    float ya = JapRoadSurf(pax, paz) + 0.045f;
                    float yb = JapRoadSurf(pbx, pbz) + 0.045f;
                    int z0 = MB_VertUV(&mb, q0x, ya, q0z, 0.15625f, 0.546875f, zeb);
                    int z1 = MB_VertUV(&mb, q1x, ya, q1z, 0.15625f, 0.546875f, zeb);
                    int z2 = MB_VertUV(&mb, q2x, yb, q2z, 0.15625f, 0.546875f, zeb);
                    int z3 = MB_VertUV(&mb, q3x, yb, q3z, 0.15625f, 0.546875f, zeb);
                    MB_Tri(&mb, z0, z2, z1);
                    MB_Tri(&mb, z0, z3, z2);
                    MB_Tri(&mb, z0, z1, z2);
                    MB_Tri(&mb, z0, z2, z3);
                }
            }
        }
        /* B7: parches de asfalto reparado (alquitran oscuro) cada ~23 m
         * de arco, 37% de presence por hash; tamano/offset deterministas */
        if ((int)(s_routeS[i] / 23.0f) != (int)(s_routeS[i - 1] / 23.0f)) {
            unsigned int hh = (unsigned int)(s_routeS[i] * 3.71f);
            if ((hh & 7u) < 3u) {
                float tx4 = s_routeP[i + 2].x - s_routeP[i - 2].x;
                float tz4 = s_routeP[i + 2].y - s_routeP[i - 2].y;
                float tl4 = sqrtf(tx4 * tx4 + tz4 * tz4);
                if (tl4 > 1e-4f) {
                    tx4 /= tl4;
                    tz4 /= tl4;
                    float off4 = ((float)((hh >> 4) & 7u) / 7.0f * 2.0f -
                                  1.0f) * (h - 1.2f);
                    float pa4 = 0.9f + (float)((hh >> 8) & 3u) * 0.35f;
                    float pb4 = 0.45f + (float)((hh >> 12) & 1u) * 0.35f;
                    Color tar = { 60, 58, 55, 255 };
                    float cx4 = s_routeP[i].x + nx * off4;
                    float cz4 = s_routeP[i].y + nz * off4;
                    float u4x = cx4 - tx4 * pa4 - nx * pb4;
                    float u4z = cz4 - tz4 * pa4 - nz * pb4;
                    float v4x = cx4 + tx4 * pa4 - nx * pb4;
                    float v4z = cz4 + tz4 * pa4 - nz * pb4;
                    float w4x = cx4 + tx4 * pa4 + nx * pb4;
                    float w4z = cz4 + tz4 * pa4 + nz * pb4;
                    float x4x = cx4 - tx4 * pa4 + nx * pb4;
                    float x4z = cz4 - tz4 * pa4 + nz * pb4;
                    float y4a = JapRoadSurf(u4x, u4z) + 0.03f;
                    float y4b = JapRoadSurf(v4x, v4z) + 0.03f;
                    float y4c = JapRoadSurf(w4x, w4z) + 0.03f;
                    float y4d = JapRoadSurf(x4x, x4z) + 0.03f;
                    int t0 = MB_VertUV(&mb, u4x, y4a, u4z, 0.15625f, 0.546875f, tar);
                    int t1 = MB_VertUV(&mb, v4x, y4b, v4z, 0.15625f, 0.546875f, tar);
                    int t2 = MB_VertUV(&mb, w4x, y4c, w4z, 0.15625f, 0.546875f, tar);
                    int t3 = MB_VertUV(&mb, x4x, y4d, x4z, 0.15625f, 0.546875f, tar);
                    MB_Tri(&mb, t0, t1, t2);
                    MB_Tri(&mb, t0, t2, t3);
                    MB_Tri(&mb, t0, t2, t1);
                    MB_Tri(&mb, t0, t3, t2);
                }
            }
        }
        /* B7: charcos con lluvia (cubo >= 2): quads azulados oscuros sobre
         * el asfalto (el agua refleja el cielo, no el alquitran); los
         * chunks ya se invalidan al cambiar de cubo de lluvia */
        if ((int)(s_rainLevel * 4.0f) >= 2 &&
            (int)(s_routeS[i] / 13.0f) != (int)(s_routeS[i - 1] / 13.0f)) {
            unsigned int hp = (unsigned int)(s_routeS[i] * 5.13f);
            if ((hp & 3u) == 1u) {
                float tx5 = s_routeP[i + 2].x - s_routeP[i - 2].x;
                float tz5 = s_routeP[i + 2].y - s_routeP[i - 2].y;
                float tl5 = sqrtf(tx5 * tx5 + tz5 * tz5);
                if (tl5 > 1e-4f) {
                    tx5 /= tl5;
                    tz5 /= tl5;
                    float off5 = ((float)((hp >> 4) & 7u) / 7.0f * 2.0f -
                                  1.0f) * (h - 1.4f);
                    float pa5 = 0.8f + (float)((hp >> 8) & 3u) * 0.5f;
                    float pb5 = 0.5f + (float)((hp >> 12) & 3u) * 0.4f;
                    unsigned char pv = (unsigned char)(36 + ((hp >> 16) & 3u) * 3);
                    Color pud = { pv, (unsigned char)(pv + 4),
                                  (unsigned char)(pv + 12), 255 };
                    float cx5 = s_routeP[i].x + nx * off5;
                    float cz5 = s_routeP[i].y + nz * off5;
                    for (int pk = 0; pk < 2; pk++) {
                        float la = (pk == 0) ? pa5 : pa5 * 0.55f;
                        float lb = (pk == 0) ? pb5 : pb5 * 0.60f;
                        float dxo = (pk == 0) ? 0.0f : tx5 * pa5 * 0.55f +
                                                       nx * pb5 * 0.45f;
                        float dzo = (pk == 0) ? 0.0f : tz5 * pa5 * 0.55f +
                                                       nz * pb5 * 0.45f;
                        float qx = cx5 + dxo, qz = cz5 + dzo;
                        float u5x = qx - tx5 * la - nx * lb;
                        float u5z = qz - tz5 * la - nz * lb;
                        float v5x = qx + tx5 * la - nx * lb;
                        float v5z = qz + tz5 * la - nz * lb;
                        float w5x = qx + tx5 * la + nx * lb;
                        float w5z = qz + tz5 * la + nz * lb;
                        float x5x = qx - tx5 * la + nx * lb;
                        float x5z = qz - tz5 * la + nz * lb;
                        float y5a = JapRoadSurf(u5x, u5z) +
                                    0.055f;
                        float y5b = JapRoadSurf(v5x, v5z) +
                                    0.055f;
                        float y5c = JapRoadSurf(w5x, w5z) +
                                    0.055f;
                        float y5d = JapRoadSurf(x5x, x5z) +
                                    0.055f;
                        int p0 = MB_VertUV(&mb, u5x, y5a, u5z, 0.15625f,
                                           0.546875f, pud);
                        int p1 = MB_VertUV(&mb, v5x, y5b, v5z, 0.15625f,
                                           0.546875f, pud);
                        int p2 = MB_VertUV(&mb, w5x, y5c, w5z, 0.15625f,
                                           0.546875f, pud);
                        int p3 = MB_VertUV(&mb, x5x, y5d, x5z, 0.15625f,
                                           0.546875f, pud);
                        MB_Tri(&mb, p0, p1, p2);
                        MB_Tri(&mb, p0, p2, p3);
                        MB_Tri(&mb, p0, p2, p1);
                        MB_Tri(&mb, p0, p3, p2);
                    }
                }
            }
        }
        /* B7: postes electricos rurales cada ~90 m de arco (madera con
         * cruceta); fuera de nucleos urbanos, en el lado sin muro/
         * guardarrail (bit 1 = side -1, bit 2 = side +1) */
        unsigned char wboth = (unsigned char)(s_routeWall[i] &
                                              s_routeWall[i + 1] & 3u);
        if (!TrafficUrbanAt(mx, mz) && wboth != 3u &&
            (int)(s_routeS[i] / 90.0f) != (int)(s_routeS[i - 1] / 90.0f)) {
            Color wood = { 96, 74, 58, 255 };
            int ps = (wboth & 2u) ? -1 : 1;
            float hp = RouteHalfIdx(i, ps);
            float offp = hp + 1.6f;
            float ppx = s_routeP[i].x + nx * offp * ps;
            float ppz = s_routeP[i].y + nz * offp * ps;
            float gyp = JapShoulderY(ppx, ppz);
            MB_AddBox(&mb, ppx, gyp + 2.6f, ppz, 0.09f, 2.6f, 0.09f,
                      0.15625f, 0.546875f, wood);
            for (int o = -1; o <= 1; o++) {
                float co = (float)o * 0.42f;
                MB_AddBox(&mb, ppx + nx * co * ps, gyp + 4.95f,
                          ppz + nz * co * ps, 0.24f, 0.045f, 0.24f,
                          0.15625f, 0.546875f, wood);
            }
        }
        /* B7: torii rojo en la ENTRADA de nucleos urbanos (mismo punto
         * que la ceda): 2 postes + kasagi doble + nuki, vigas encadenadas
         * a lo largo de la normal (MB_AddBox es axis-aligned) */
        if (TrafficUrbanAt(mx, mz) &&
            !TrafficUrbanAt(0.5f * (s_routeP[i - 1].x + s_routeP[i].x),
                            0.5f * (s_routeP[i - 1].y + s_routeP[i].y))) {
            Color verm = { 178, 44, 36, 255 };
            float hsp = RouteHalfIdx(i, 1) + 0.9f;
            for (int sp = -1; sp <= 1; sp += 2) {
                float tpx = mx + nx * hsp * (float)sp;
                float tpz = mz + nz * hsp * (float)sp;
                float typ = JapShoulderY(tpx, tpz);
                MB_AddBox(&mb, tpx, typ + 2.7f, tpz, 0.20f, 2.7f, 0.20f,
                          0.15625f, 0.546875f, verm);
            }
            float bl = hsp + 0.5f;
            for (float bt = -bl; bt <= bl; bt += 0.8f) {
                float btx = mx + nx * bt, btz = mz + nz * bt;
                float bty = JapShoulderY(btx, btz);
                MB_AddBox(&mb, btx, bty + 5.05f, btz, 0.42f, 0.20f, 0.42f,
                          0.15625f, 0.546875f, verm);
                MB_AddBox(&mb, btx, bty + 5.42f, btz, 0.50f, 0.16f, 0.50f,
                          0.15625f, 0.546875f, verm);
                if (bt >= -bl + 0.1f && bt <= bl - 0.1f)
                    MB_AddBox(&mb, btx, bty + 3.70f, btz, 0.35f, 0.12f, 0.35f,
                              0.15625f, 0.546875f, verm);
            }
        }
        /* B7: campos de arroz (parcela inundada con dique) cada ~110 m de
         * arco en tramos rurales llanos sin muro, junto a la via */
        if (!TrafficUrbanAt(mx, mz) && wboth != 3u &&
            (int)(s_routeS[i] / 110.0f) != (int)(s_routeS[i - 1] / 110.0f)) {
            int ps2 = (wboth & 2u) ? -1 : 1;
            float hp2 = RouteHalfIdx(i, ps2);
            float pcx = s_routeP[i].x + nx * (hp2 + 7.5f) * ps2;
            float pcz = s_routeP[i].y + nz * (hp2 + 7.5f) * ps2;
            float tx5 = s_routeP[i + 1].x - s_routeP[i].x;
            float tz5 = s_routeP[i + 1].y - s_routeP[i].y;
            float tl5 = sqrtf(tx5 * tx5 + tz5 * tz5);
            if (tl5 > 1e-4f) {
                tx5 /= tl5;
                tz5 /= tl5;
                float c[4][2] = {
                    { pcx - tx5 * 3.5f - nx * 2.5f * ps2,
                      pcz - tz5 * 3.5f - nz * 2.5f * ps2 },
                    { pcx - tx5 * 3.5f + nx * 2.5f * ps2,
                      pcz - tz5 * 3.5f + nz * 2.5f * ps2 },
                    { pcx + tx5 * 3.5f + nx * 2.5f * ps2,
                      pcz + tz5 * 3.5f + nz * 2.5f * ps2 },
                    { pcx + tx5 * 3.5f - nx * 2.5f * ps2,
                      pcz + tz5 * 3.5f - nz * 2.5f * ps2 }
                };
                float hmin = 1e9f, hmax2 = -1e9f;
                for (int c2 = 0; c2 < 4; c2++) {
                    float hh2 = JapHeightRaw(c[c2][0], c[c2][1]);
                    if (hh2 < hmin) hmin = hh2;
                    if (hh2 > hmax2) hmax2 = hh2;
                }
                if (hmax2 - hmin < 0.7f) {
                    Color dike = { 96, 122, 80, 255 };
                    Color water = { 66, 92, 104, 255 };
                    float dy[4];
                    for (int c2 = 0; c2 < 4; c2++)
                        dy[c2] = JapRoadSurf(c[c2][0], c[c2][1]) +
                                 0.06f;
                    int d0 = MB_VertUV(&mb, c[0][0], dy[0], c[0][1], 0.15625f, 0.546875f, dike);
                    int d1 = MB_VertUV(&mb, c[1][0], dy[1], c[1][1], 0.15625f, 0.546875f, dike);
                    int d2 = MB_VertUV(&mb, c[2][0], dy[2], c[2][1], 0.15625f, 0.546875f, dike);
                    int d3 = MB_VertUV(&mb, c[3][0], dy[3], c[3][1], 0.15625f, 0.546875f, dike);
                    MB_Tri(&mb, d0, d1, d2);
                    MB_Tri(&mb, d0, d2, d3);
                    MB_Tri(&mb, d0, d2, d1);
                    MB_Tri(&mb, d0, d3, d2);
                    float wq[4][2];
                    for (int c2 = 0; c2 < 4; c2++) {
                        float wq2 = (c2 == 0 || c2 == 3) ? -2.9f : 2.9f;
                        float wq3 = (c2 == 0 || c2 == 1) ? -2.1f : 2.1f;
                        wq[c2][0] = pcx + tx5 * wq2 - nx * wq3 * ps2;
                        wq[c2][1] = pcz + tz5 * wq2 - nz * wq3 * ps2;
                    }
                    float wy = JapRoadSurf(pcx, pcz) + 0.07f;
                    int e0 = MB_VertUV(&mb, wq[0][0], wy, wq[0][1], 0.15625f, 0.546875f, water);
                    int e1 = MB_VertUV(&mb, wq[1][0], wy, wq[1][1], 0.15625f, 0.546875f, water);
                    int e2 = MB_VertUV(&mb, wq[2][0], wy, wq[2][1], 0.15625f, 0.546875f, water);
                    int e3 = MB_VertUV(&mb, wq[3][0], wy, wq[3][1], 0.15625f, 0.546875f, water);
                    MB_Tri(&mb, e0, e1, e2);
                    MB_Tri(&mb, e0, e2, e3);
                    MB_Tri(&mb, e0, e2, e1);
                    MB_Tri(&mb, e0, e3, e2);
                }
            }
        }
        if (r > 30.0f) continue;
        Color col = (((int)(s_routeS[i] * 0.5f)) & 1) ? red : wht;
        float l0 = h - 0.65f, l1 = h;
        float m0 = h1 - 0.65f, m1 = h1;
        float p0x = s_routeP[i].x + nx * l0 * side;
        float p0z = s_routeP[i].y + nz * l0 * side;
        float p1x = s_routeP[i].x + nx * l1 * side;
        float p1z = s_routeP[i].y + nz * l1 * side;
        float p2x = s_routeP[i + 1].x + nx2 * m1 * side;
        float p2z = s_routeP[i + 1].y + nz2 * m1 * side;
        float p3x = s_routeP[i + 1].x + nx2 * m0 * side;
        float p3z = s_routeP[i + 1].y + nz2 * m0 * side;
        float u = 0.15625f, v = 0.546875f;
        int b0 = MB_VertUV(&mb, p0x, JapRoadSurf(p0x, p0z) + 0.06f, p0z, u, v, col);
        int b1 = MB_VertUV(&mb, p1x, JapRoadSurf(p1x, p1z) + 0.06f, p1z, u, v, col);
        int b2 = MB_VertUV(&mb, p2x, JapRoadSurf(p2x, p2z) + 0.06f, p2z, u, v, col);
        int b3 = MB_VertUV(&mb, p3x, JapRoadSurf(p3x, p3z) + 0.06f, p3z, u, v, col);
        if (side > 0) {
            MB_Tri(&mb, b0, b1, b2);
            MB_Tri(&mb, b0, b2, b3);
        } else {
            MB_Tri(&mb, b1, b0, b3);
            MB_Tri(&mb, b1, b3, b2);
        }
    }
    return MB_Build(&mb, out);
}

static bool BuildBuildingsChunk(int ci, int cj, Model *out)
{
    int slot = cj * JPN_CHUNK_N + ci;
    if (!s_bldChunkStart || s_bldChunkStart[slot] == s_bldChunkStart[slot + 1]) return false;
    MeshBuilder mb;
    MB_Init(&mb);
    s_winBudget = 64;
    s_roofBoxBudget = 12;
    for (int k = s_bldChunkStart[slot]; k < s_bldChunkStart[slot + 1]; k++) {
        EmitBuilding(&mb, s_bldChunkItems[k]);
    }
    if (!MB_Build(&mb, out)) return false;
    if (s_bldTexLoaded) out->materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_bldTex;
    if (s_bldShaderLoaded) out->materials[0].shader = s_bldShader;
    return true;
}

static void SecNormal(int i, int s0, int s1, float *nx, float *nz)
{
    int a = i > s0 ? i - 1 : i;
    int b = i < s1 - 1 ? i + 1 : i;
    float tx = s_secP[b].x - s_secP[a].x;
    float tz = s_secP[b].y - s_secP[a].y;
    float len = sqrtf(tx * tx + tz * tz);
    if (len < 1e-6f) {
        tx = 1.0f;
        tz = 0.0f;
        len = 1.0f;
    }
    *nx = -tz / len;
    *nz = tx / len;
}

static bool BuildSecRailsChunk(int ci, int cj, Model *out)
{
    if (!s_secN) return false;
    float x0 = JPN_WIN_X0 + (float)ci * JPN_CHUNK_SIZE;
    float z0 = JPN_WIN_Z0 + (float)cj * JPN_CHUNK_SIZE;
    MeshBuilder mb;
    MB_Init(&mb);
    for (int r = 0; r < s_secRoadN; r++) {
        int s0 = s_secRoadStart[r], s1 = s_secRoadStart[r + 1];
        float off = s_secHalf[r] + 0.45f;
        for (int i = s0; i < s1; i++) {
            float px = s_secP[i].x, pz = s_secP[i].y;
            if (px < x0 - 12.0f || px >= x0 + JPN_CHUNK_SIZE + 12.0f ||
                pz < z0 - 12.0f || pz >= z0 + JPN_CHUNK_SIZE + 12.0f) continue;
            for (int sd = 0; sd < 2; sd++) {
                unsigned char bit = sd ? 2 : 1;
                int side = sd ? 1 : -1;
                if (!(s_secMask[i] & bit)) continue;
                if (i + 1 >= s1 || !(s_secMask[i + 1] & bit)) continue;
                float nx, nz;
                SecNormal(i, s0, s1, &nx, &nz);
                float nx2, nz2;
                SecNormal(i + 1, s0, s1, &nx2, &nz2);
                /* C3: mismo W-beam extruido que la via principal */
                int sub = RailSubdiv(px, pz,
                                     s_secP[i + 1].x, s_secP[i + 1].y,
                                     i + 2 < s1 ? s_secP[i + 2].x : s_secP[i + 1].x,
                                     i + 2 < s1 ? s_secP[i + 2].y : s_secP[i + 1].y,
                                     3.0f);
                int vA[RAIL_PN], vB[RAIL_PN];
                for (int k = 0; k <= sub; k++) {
                    float t = (float)k / (float)sub;
                    float cx = px + (s_secP[i + 1].x - px) * t;
                    float cz = pz + (s_secP[i + 1].y - pz) * t;
                    float cnx = nx + (nx2 - nx) * t;
                    float cnz = nz + (nz2 - nz) * t;
                    float nl = sqrtf(cnx * cnx + cnz * cnz);
                    if (nl < 1e-5f) { cnx = nx; cnz = nz; }
                    else { cnx /= nl; cnz /= nl; }
                    cx += cnx * off * side;
                    cz += cnz * off * side;
                    float u = (float)(i - s0) * 1.5f + 3.0f * t;
                    RailCross(&mb, cx, cz, cnx, cnz, side, u, vB);
                    if (k > 0)
                        RailBands(&mb, vA, vB, side);
                    memcpy(vA, vB, sizeof(int) * RAIL_PN);
                }
                if (((i - s0) & 1) == 0)
                    RailPost(&mb, px, pz, nx, nz, side, off);
            }
        }
    }
    if (MB_Build(&mb, out)) {
        out->materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_wallTex;
        return true;
    }
    return false;
}

static bool BuildFurnitureChunk(int ci, int cj, Model *out)
{
    int slot = cj * JPN_CHUNK_N + ci;
    if (!s_furnChunkStart || s_furnChunkStart[slot] == s_furnChunkStart[slot + 1])
        return false;
    MeshBuilder mb;
    MB_Init(&mb);
    static const unsigned char SHOPC[4][3] = {
        { 206, 188, 168 }, { 188, 198, 206 }, { 208, 198, 178 }, { 198, 188, 198 }
    };
    static const unsigned char AWN[4][3] = {
        { 168, 52, 44 }, { 44, 88, 148 }, { 208, 148, 40 }, { 60, 128, 84 }
    };
    Color pole = { 92, 96, 104, 255 };
    for (int k = s_furnChunkStart[slot]; k < s_furnChunkStart[slot + 1]; k++) {
        FurnDef *fd = &s_furn[s_furnChunkItems[k]];
        if (fd->kind == 0) {
            MB_AddBox(&mb, fd->x, fd->y + 2.30f, fd->z, 0.06f, 2.30f, 0.06f,
                      0.0f, 0.0f, pole);
            s_mbAlpha = 254;
            MB_AddBox(&mb, fd->x, fd->y + 4.72f, fd->z, 0.26f, 0.07f, 0.26f,
                      0.0f, 0.0f, (Color) { 244, 226, 178, 255 });
            s_mbAlpha = 0;
        } else if (fd->kind == 2) {
            /* basura: cubo metalico + 1-2 bolsas segun var */
            MB_AddBox(&mb, fd->x, fd->y + 0.45f, fd->z, 0.52f, 0.90f, 0.52f,
                      0.0f, 0.0f, (Color) { 74, 80, 88, 255 });
            MB_AddBox(&mb, fd->x, fd->y + 0.94f, fd->z, 0.58f, 0.08f, 0.58f,
                      0.0f, 0.0f, (Color) { 62, 68, 76, 255 });
            Color bag = (fd->var & 1) ? (Color) { 58, 62, 54, 255 }
                                      : (Color) { 70, 64, 56, 255 };
            MB_AddBox(&mb, fd->x + 0.55f, fd->y + 0.22f, fd->z + 0.18f,
                      0.44f, 0.44f, 0.44f, 0.0f, 0.0f, bag);
            if (fd->var & 2) {
                MB_AddBox(&mb, fd->x - 0.48f, fd->y + 0.18f, fd->z - 0.30f,
                          0.36f, 0.36f, 0.36f, 0.0f, 0.0f,
                          (Color) { 64, 58, 62, 255 });
            }
        } else if (fd->kind == 3) {
            /* aviso: poste + panel pintado */
            MB_AddBox(&mb, fd->x, fd->y + 0.60f, fd->z, 0.05f, 1.20f, 0.05f,
                      0.0f, 0.0f, pole);
            Color panel = (fd->var & 1)
                              ? (Color) { 232, 228, 214, 255 }
                              : (Color) { 208, 224, 232, 255 };
            Color marco = (fd->var & 2) ? (Color) { 150, 52, 44, 255 }
                                        : (Color) { 44, 74, 118, 255 };
            MB_AddBox(&mb, fd->x, fd->y + 1.55f, fd->z, 0.82f, 0.62f, 0.06f,
                      0.0f, 0.0f, marco);
            MB_AddBox(&mb, fd->x, fd->y + 1.55f, fd->z + 0.045f, 0.70f, 0.50f,
                      0.02f, 0.0f, 0.0f, panel);
        } else if (fd->kind == 5) {
            /* semaforo: poste + caja con 3 pozos de lampara (las lamparas
             * encendidas las pinta SignalDraw, dinamicas) */
            MB_AddBox(&mb, fd->x, fd->y + 2.10f, fd->z, 0.12f, 4.20f, 0.12f,
                      0.0f, 0.0f, pole);
            MB_AddBox(&mb, fd->x, fd->y + 4.55f, fd->z, 0.52f, 1.30f, 0.36f,
                      0.0f, 0.0f, (Color) { 34, 38, 44, 255 });
            MB_AddBox(&mb, fd->x, fd->y + 5.25f, fd->z, 0.58f, 0.10f, 0.42f,
                      0.0f, 0.0f, (Color) { 28, 30, 36, 255 });
        } else if (fd->kind == 6) {
            /* paso de cebra: 6 franjas blancas cruzando la via (quads
             * rotados por el yaw de la via, sobre la cinta) */
            float fy = fd->yaw;
            float fx2 = -sinf(fy), fz2 = -cosf(fy);
            float rx2 = cosf(fy), rz2 = -sinf(fy);
            RoadHit rh;
            RoadQuery(fd->x, fd->z, &rh);
            float hw = (rh.idx >= 0 ? 0.5f * (RouteHalfIdx(rh.idx, 1) +
                                              RouteHalfIdx(rh.idx, -1))
                                   : JPN_ROAD_HALF) - 0.4f;
            Color zc = { 218, 220, 224, 255 };
            float yz = fd->y + JPN_RIBBON_LIFT + 0.03f;
            for (int st = 0; st < 6; st++) {
                float d0 = 2.75f - 1.05f * (float)st;
                float d1 = d0 + 0.55f;
                int c0 = MB_VertUV(&mb, fd->x + fx2 * d0 + rx2 * hw, yz,
                                   fd->z + fz2 * d0 + rz2 * hw, 0, 0, zc);
                int c1 = MB_VertUV(&mb, fd->x + fx2 * d0 - rx2 * hw, yz,
                                   fd->z + fz2 * d0 - rz2 * hw, 0, 0, zc);
                int c2 = MB_VertUV(&mb, fd->x + fx2 * d1 - rx2 * hw, yz,
                                   fd->z + fz2 * d1 - rz2 * hw, 0, 0, zc);
                int c3 = MB_VertUV(&mb, fd->x + fx2 * d1 + rx2 * hw, yz,
                                   fd->z + fz2 * d1 + rz2 * hw, 0, 0, zc);
                MB_Tri(&mb, c0, c1, c2);
                MB_Tri(&mb, c0, c2, c3);
            }
        } else if (fd->kind == 4) {
            /* marquesina de bus: postes + techo + banco + panel horario */
            MB_AddBox(&mb, fd->x - 1.55f, fd->y + 1.10f, fd->z, 0.09f, 2.20f,
                      0.09f, 0.0f, 0.0f, pole);
            MB_AddBox(&mb, fd->x + 1.55f, fd->y + 1.10f, fd->z, 0.09f, 2.20f,
                      0.09f, 0.0f, 0.0f, pole);
            MB_AddBox(&mb, fd->x, fd->y + 2.30f, fd->z, 3.70f, 0.08f, 1.45f,
                      0.0f, 0.0f, (Color) { 96, 104, 116, 255 });
            MB_AddBox(&mb, fd->x, fd->y + 0.28f, fd->z + 0.40f, 3.10f, 0.14f,
                      0.42f, 0.0f, 0.0f, (Color) { 118, 96, 78, 255 });
            MB_AddBox(&mb, fd->x + 1.40f, fd->y + 1.45f, fd->z + 0.62f,
                      0.55f, 0.75f, 0.05f, 0.0f, 0.0f,
                      (Color) { 40, 44, 52, 255 });
        } else {
            float bx = fd->x, bz = fd->z, by = fd->y;
            Color body = { SHOPC[fd->var & 3][0], SHOPC[fd->var & 3][1],
                           SHOPC[fd->var & 3][2], 255 };
            Color awn = { AWN[fd->var & 3][0], AWN[fd->var & 3][1],
                          AWN[fd->var & 3][2], 255 };
            MB_AddBox(&mb, bx, by + 1.55f, bz, 2.30f, 1.55f, 1.80f,
                      0.0f, 0.0f, body);
            MB_AddBox(&mb, bx, by + 3.20f, bz, 2.55f, 0.10f, 2.05f,
                      0.0f, 0.0f, awn);
            MB_AddBox(&mb, bx, by + 1.05f, bz, 0.65f, 1.05f, 1.84f,
                      0.0f, 0.0f, (Color) { 52, 48, 56, 255 });
        }
    }
    if (MB_Build(&mb, out)) {
        if (s_bldShaderLoaded) out->materials[0].shader = s_bldShader;
        return true;
    }
    return false;
}

static void BuildChunkExtras(int slot)
{
    if (s_extrasBuilt[slot]) return;
    int ci = slot % JPN_CHUNK_N;
    int cj = slot / JPN_CHUNK_N;
    if (!BuildRibbonChunk(ci, cj, &s_ribbonC[slot])) {
        s_ribbonC[slot] = (Model) { 0 };
    }
    if (!BuildRailsChunk(ci, cj, &s_railsC[slot])) {
        s_railsC[slot] = (Model) { 0 };
    }
    if (!BuildSecRailsChunk(ci, cj, &s_secRailsC[slot])) {
        s_secRailsC[slot] = (Model) { 0 };
    }
    if (!BuildBuildingsChunk(ci, cj, &s_bldsC[slot])) {
        s_bldsC[slot] = (Model) { 0 };
    }
    if (!BuildCurbsChunk(ci, cj, &s_curbsC[slot])) {
        s_curbsC[slot] = (Model) { 0 };
    }
    if (!BuildSignsChunk(ci, cj, &s_signsC[slot])) {
        s_signsC[slot] = (Model) { 0 };
    }
    if (!BuildFurnitureChunk(ci, cj, &s_furnC[slot])) {
        s_furnC[slot] = (Model) { 0 };
    }
    if (!BuildEarthworksChunk(ci, cj, &s_earthC[slot])) {
        s_earthC[slot] = (Model) { 0 };
    }
    if (!BuildChevronsChunk(ci, cj, &s_chevC[slot])) {
        s_chevC[slot] = (Model) { 0 };
    }
    if (!BuildHairpinBandsChunk(ci, cj, &s_hairC[slot])) {
        s_hairC[slot] = (Model) { 0 };
    }
    s_extrasBuilt[slot] = true;
}

static float GNoise2(float x, float z)
{
    int ix = (int)floorf(x), iz = (int)floorf(z);
    float fx = x - (float)ix, fz = z - (float)iz;
    fx = fx * fx * (3.0f - 2.0f * fx);
    fz = fz * fz * (3.0f - 2.0f * fz);
    unsigned int h00 = (unsigned int)ix * 374761393u +
                       (unsigned int)iz * 668265263u;
    unsigned int h10 = (unsigned int)(ix + 1) * 374761393u +
                       (unsigned int)iz * 668265263u;
    unsigned int h01 = (unsigned int)ix * 374761393u +
                       (unsigned int)(iz + 1) * 668265263u;
    unsigned int h11 = (unsigned int)(ix + 1) * 374761393u +
                       (unsigned int)(iz + 1) * 668265263u;
    h00 ^= h00 >> 13; h00 *= 1274126177u; h00 ^= h00 >> 16;
    h10 ^= h10 >> 13; h10 *= 1274126177u; h10 ^= h10 >> 16;
    h01 ^= h01 >> 13; h01 *= 1274126177u; h01 ^= h01 >> 16;
    h11 ^= h11 >> 13; h11 *= 1274126177u; h11 ^= h11 >> 16;
    float a = (float)(h00 & 0xFFFFu) / 65535.0f;
    float b = (float)(h10 & 0xFFFFu) / 65535.0f;
    float c = (float)(h01 & 0xFFFFu) / 65535.0f;
    float d = (float)(h11 & 0xFFFFu) / 65535.0f;
    return a + (b - a) * fx + (c - a) * fz + (a - b - c + d) * fx * fz;
}

/* B7: oclusion ambient horneada — factor 0..1 que oscurece el terreno
 * cerca de la base de los edificios (el poligono es una proyeccion 2D
 * sobre el suelo); falloff lineal 4.5 m, minimo 0.60 dentro */
static float GroundAO(float x, float z)
{
    if (!s_bldChunkStart || !s_blds) return 1.0f;
    int ci = (int)((x - JPN_WIN_X0) / JPN_CHUNK_SIZE);
    int cj = (int)((z - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
    float ao = 1.0f;
    for (int nz = cj - 1; nz <= cj + 1; nz++) {
        for (int nx = ci - 1; nx <= ci + 1; nx++) {
            if (nx < 0 || nz < 0 || nx >= JPN_CHUNK_N || nz >= JPN_CHUNK_N)
                continue;
            int slot = nz * JPN_CHUNK_N + nx;
            for (int k = s_bldChunkStart[slot]; k < s_bldChunkStart[slot + 1];
                 k++) {
                BldDef *bd = &s_blds[s_bldChunkItems[k]];
                float cdx = x - bd->cx, cdz = z - bd->cz;
                if (cdx * cdx + cdz * cdz >
                    (bd->rad + 4.5f) * (bd->rad + 4.5f))
                    continue;
                float dmin = 1e9f;
                for (int e = 0; e < bd->n; e++) {
                    int f2 = (e + 1 < bd->n) ? e + 1 : 0;
                    float ax = bd->poly[e * 2 + 0], az = bd->poly[e * 2 + 1];
                    float bx = bd->poly[f2 * 2 + 0], bz = bd->poly[f2 * 2 + 1];
                    float ex = bx - ax, ez = bz - az;
                    float l2 = ex * ex + ez * ez;
                    float t = (l2 > 1e-9f)
                                  ? ((x - ax) * ex + (z - az) * ez) / l2
                                  : 0.0f;
                    if (t < 0.0f) t = 0.0f;
                    if (t > 1.0f) t = 1.0f;
                    float px = ax + ex * t - x;
                    float pz = az + ez * t - z;
                    float d2 = px * px + pz * pz;
                    if (d2 < dmin) dmin = d2;
                }
                float d = sqrtf(dmin);
                if (d < 4.5f) ao *= 1.0f - 0.40f * (1.0f - d / 4.5f);
            }
        }
    }
    return ao;
}

static Color GroundColorH(float x, float z, float h, float slope)
{
    float t1 = GClamp01((h - 680.0f) / 320.0f);
    t1 = t1 * t1 * (3.0f - 2.0f * t1);
    float t2 = GClamp01((h - 1150.0f) / 260.0f);
    t2 = t2 * t2 * (3.0f - 2.0f * t2);
    float tr = GClamp01((slope - 0.38f) / 0.26f);
    tr = tr * tr * (3.0f - 2.0f * tr);
    float ddx = x - JPN_TOWN_X, ddz = z - JPN_TOWN_Z;
    float dtw = GClamp01(1.0f - (sqrtf(ddx * ddx + ddz * ddz) -
                                JPN_TOWN_R * 0.6f) / (JPN_TOWN_R * 1.1f));
    dtw = dtw * dtw * (3.0f - 2.0f * dtw) * 0.7f;
    float ddx2 = x - JPN_TOWN2_X, ddz2 = z - JPN_TOWN2_Z;
    float dtw2 = GClamp01(1.0f - (sqrtf(ddx2 * ddx2 + ddz2 * ddz2) -
                                 JPN_TOWN2_R * 0.6f) / (JPN_TOWN2_R * 1.1f));
    dtw2 = dtw2 * dtw2 * (3.0f - 2.0f * dtw2) * 0.7f;
    if (dtw2 > dtw) dtw = dtw2;
    RoadHit hit;
    RoadQuery(x, z, &hit);
    float sh = 0.0f;
    if (hit.idx >= 0) {
        sh = GClamp01(1.0f - (hit.dist - 4.5f) / 8.5f);
        sh = sh * sh * (3.0f - 2.0f * sh);
    }
    float cr = 134.0f, cg = 182.0f, cb = 92.0f;
    cr += (70.0f - cr) * t1;
    cg += (110.0f - cg) * t1;
    cb += (60.0f - cb) * t1;
    cr += (148.0f - cr) * t2;
    cg += (144.0f - cg) * t2;
    cb += (138.0f - cb) * t2;
    cr += (126.0f - cr) * tr;
    cg += (124.0f - cg) * tr;
    cb += (120.0f - cb) * tr;
    cr += (154.0f - cr) * dtw;
    cg += (142.0f - cg) * dtw;
    cb += (104.0f - cb) * dtw;
    cr += (142.0f - cr) * sh;
    cg += (122.0f - cg) * sh;
    cb += (94.0f - cb) * sh;
    float n1 = GNoise2(x * 0.011f, z * 0.011f);
    float n2 = GNoise2(x * 0.052f + 37.0f, z * 0.052f - 11.0f);
    float frond = GClamp01((n1 - 0.58f) * 4.5f) * (1.0f - t2) * (1.0f - tr);
    cr *= 1.0f - 0.20f * frond;
    cg *= 1.0f - 0.10f * frond;
    cb *= 1.0f - 0.06f * frond;
    float rk = (n2 - 0.5f) * 22.0f;
    cr += rk * (0.35f * tr + 0.65f * t2);
    cg += rk * (0.35f * tr + 0.65f * t2);
    cb += rk * (0.30f * tr + 0.65f * t2);
    cr += (n2 - 0.5f) * 9.0f * (1.0f - tr) * (1.0f - t2);
    cg += (n2 - 0.5f) * 13.0f * (1.0f - tr) * (1.0f - t2);
    /* M9 pulido "páramo": los chunks lod1/lod2 son terreno pelado (sin
     * decor ni arboles 3D) y las montañas de media/larga distancia leian
     * como pradera vacia. Tener el terreno con el MISMO ruido de bosque
     * que usa Tree3DCandidate (cluster > 0.56 lleno) da siluetas de bosque
     * coherentes a cualquier distancia y empalman con los arboles 3D. */
    /* B7: pedrizas (abanicos de derrubios) en parches de pendiente alta:
     * rompen la silueta redonda de la montana con grises claros */
    float scr = GNoise2(x * 0.021f - 77.0f, z * 0.021f + 129.0f);
    float sck = GClamp01((scr - 0.62f) / 0.12f) *
                GClamp01((slope - 0.52f) / 0.20f) * (1.0f - dtw);
    cr += (156.0f - cr) * sck;
    cg += (150.0f - cg) * sck;
    cb += (144.0f - cb) * sck;
    float forest = GNoise2(x * 0.0045f + 91.7f, z * 0.0045f - 44.2f);
    float fk = GClamp01((forest - 0.50f) / 0.14f) *
               (1.0f - t2) * (1.0f - 0.5f * tr) * (1.0f - 0.7f * dtw);
    cr += (56.0f - cr) * fk;
    cg += (92.0f - cg) * fk;
    cb += (48.0f - cb) * fk;
    Color f = FogColor(x, z);
    Color outc;
    outc.r = (unsigned char)(cr * f.r / 255.0f);
    outc.g = (unsigned char)(cg * f.g / 255.0f);
    outc.b = (unsigned char)(cb * f.b / 255.0f);
    outc.a = 255;
    return outc;
}

/* B2/#21: candidato de arbol 3D en (x,z); todo data-driven del heightmap */
/* ---- C4 (admin 2026-12-08): composicion por vista, no relleno.
 * Referencia: fotos de touge real (Usui/Haruna) y Forza Horizon (vistas
 * despejadas en cumbres, arbol solitario como hito en curva famosa):
 * 1) densidad creciente cerca de la via (el bosque apreta el corredor);
 * 2) silencio visual en crestas (radio 55 m sin vegetacion alta: el
 *    mirador lee como panorama, no como tunel);
 * 3) hitos fotograficos: arbol solitario grande en las horquillas mas
 *    cerradas (una por horquilla, lado exterior, junto a la valla).
 * Todo determinista en carga; telemetria y API QA en japon.h. */
#define JPN_CREST_MAX 24
#define JPN_CREST_R   55.0f
#define JPN_LM_MAX    8
static Vector2 s_crests[JPN_CREST_MAX];
static int s_crestN = 0;
static Vector2 s_landmarks[JPN_LM_MAX];
static int s_lmN = 0;

static bool ComposeC4Silence(float x, float z)
{
    for (int i = 0; i < s_crestN; i++) {
        float dx = x - s_crests[i].x, dz = z - s_crests[i].y;
        if (dx * dx + dz * dz < JPN_CREST_R * JPN_CREST_R) return true;
    }
    return false;
}

static void ComposeC4Build(void)
{
    int n = s_routeN;
    if (n < 256) return;
    float stepS = s_routeS[n - 1] / (float)(n - 1);
    int w100 = (int)(150.0f / stepS + 0.5f);
    if (w100 < 8) w100 = 8;
    int wD = (int)(250.0f / stepS + 0.5f);
    if (wD < 32) wD = 32;
    /* crestas: maximo local del perfil (ventana +-150 m) con prominencia
     * > 12 m (calibrado con el perfil real: +-100/25 da 0, +-150/15 da 5);
     * separacion minima 250 m entre crestas */
    s_crestN = 0;
    float lastCrestS = -1e9f;
    for (int i = w100; i + w100 < n; i++) {
        float y = s_routeY[i];
        bool isMax = true;
        float ymin = 1e9f;
        for (int j = i - w100; j <= i + w100; j++) {
            if (j == i) continue;
            if (s_routeY[j] >= y) { isMax = false; break; }
            if (s_routeY[j] < ymin) ymin = s_routeY[j];
        }
        if (!isMax || y - ymin < 12.0f) continue;
        if (s_routeS[i] - lastCrestS < 250.0f) continue;
        lastCrestS = s_routeS[i];
        if (s_crestN >= JPN_CREST_MAX) break;
        s_crests[s_crestN].x = s_routeP[i].x;
        s_crests[s_crestN].y = s_routeP[i].y;
        s_crestN++;
    }
    /* hitos: horquillas mas cerradas (curvatura con la misma base en
     * metros que BuildSigns), una por pico, separadas >= 200 m; el arbol
     * va al LADO EXTERIOR (2*P[i]-P[i-1]-P[i+1] apunta al centro, el
     * hito en la direccion contraria) a hl+14 m del eje; se verifica
     * con Tree3DCandidate (altitud/ciudades) y RoadQuery (dist 12-30 m)
     * antes de aceptarlo, y no se coloca a < 60 m de una cresta (el
     * bypass de hito en Tree3DCandidate rompería el silencio: sonda a
     * 45 m + 9 m de bypass < 60 m) */
    s_lmN = 0;
    int wH = (int)(8.0f / stepS + 0.5f);
    int wC = (int)(16.0f / stepS + 0.5f);
    if (wH < 1) wH = 1;
    if (wC < 1) wC = 1;
    float *kk = (float *)malloc(sizeof(float) * (size_t)n);
    if (!kk) return;
    for (int i = 0; i < n; i++) {
        int a = i > wC ? i - wC : 0;
        int b = i + wC < n ? i + wC : n - 1;
        float dx = s_routeP[b].x - s_routeP[a].x;
        float dz = s_routeP[b].y - s_routeP[a].y;
        float ds = s_routeS[b] - s_routeS[a];
        if (ds < 1.0f) { kk[i] = 0.0f; continue; }
        int a2 = i > wH ? i - wH : 0;
        int b2 = i + wH < n ? i + wH : n - 1;
        float ang = atan2f(s_routeP[b2].x - s_routeP[a2].x,
                           s_routeP[b2].y - s_routeP[a2].y) -
                    atan2f(dx, dz);
        while (ang > 3.14159f) ang -= 2.0f * 3.14159f;
        while (ang < -3.14159f) ang += 2.0f * 3.14159f;
        kk[i] = ang / ds;
    }
    float lastLmS = -1e9f;
    int rejTree = 0, rejDist = 0, rejCrest = 0, apexN = 0;
    for (int i = wC + wH; i + wC + wH < n; i++) {
        float at = fabsf(kk[i]);
        /* horquilla: r < 70 m y maximo local de la curvatura (la horquilla
         * mas cerrada real de la ruta es r ~ 37 m); comparacion no
         * estricta: la curvatura suavizada forma mesetas planas */
        if (at < 1.0f / 70.0f) continue;
        if (at + 1e-6f < fabsf(kk[i - wC]) ||
            at + 1e-6f < fabsf(kk[i + wC])) continue;
        apexN++;
        if (s_routeS[i] - lastLmS < 200.0f) continue;
        float ox = 2.0f * s_routeP[i].x - s_routeP[i - wH].x -
                   s_routeP[i + wH].x;
        float oz = 2.0f * s_routeP[i].y - s_routeP[i - wH].y -
                   s_routeP[i + wH].y;
        float ol = sqrtf(ox * ox + oz * oz);
        if (ol < 1e-4f) continue;
        ox /= ol;
        oz /= ol;
        float half = (s_routeHalfL[i] > s_routeHalfR[i]) ? s_routeHalfL[i]
                                                         : s_routeHalfR[i];
        float lx = s_routeP[i].x + ox * (half + 14.0f);
        float lz = s_routeP[i].y + oz * (half + 14.0f);
        /* si el lado exterior cae sobre otra pata de la horquilla
         * (solape), probar el interior */
        RoadHit hit;
        RoadQuery(lx, lz, &hit);
        if (hit.idx >= 0 && hit.dist < 12.0f) {
            lx = s_routeP[i].x - ox * (half + 14.0f);
            lz = s_routeP[i].y - oz * (half + 14.0f);
            RoadQuery(lx, lz, &hit);
            if (hit.idx >= 0 && hit.dist < 12.0f) continue;
        }
        /* verificacion: el hito debe ser colocable (altitud/ciudades),
         * visible desde la via (12-30 m) y lejos de crestas */
        Tree3DInst probe;
        if (!Tree3DCandidate(lx, lz, &probe)) { rejTree++; continue; }
        if (hit.idx < 0 || hit.dist > 30.0f) { rejDist++; continue; }
        bool nearCrest = false;
        for (int c = 0; c < s_crestN; c++) {
            float dxc = lx - s_crests[c].x, dzc = lz - s_crests[c].y;
            if (dxc * dxc + dzc * dzc < 60.0f * 60.0f) {
                nearCrest = true;
                break;
            }
        }
        if (nearCrest) { rejCrest++; continue; }
        lastLmS = s_routeS[i];
        if (s_lmN >= JPN_LM_MAX) break;
        s_landmarks[s_lmN].x = lx;
        s_landmarks[s_lmN].y = lz;
        s_lmN++;
    }
    free(kk);
    printf("japon: composicion C4: %d crestas (silencio %.0f m), %d hitos "
           "(arbol solitario en horquilla) [apex=%d rejTree=%d rejDist=%d "
           "rejCrest=%d]\n", s_crestN, JPN_CREST_R, s_lmN, apexN, rejTree,
           rejDist, rejCrest);
}

/* C7: secciones nombradas por hitos reales de Gunma, boundaries derivados
 * del perfil (pueblo de Ogo, macizo >= 1350 m, valle <= 600 m, minimo
 * local del valle y reentrada al pueblo): el bucle completo cuenta su
 * propia geografia. GANCHO para ALFA: HUD (indicador de seccion actual)
 * y minimapa (C8, colorear la trazada por seccion) via include/japon.h */
#define JPN_SECTION_MAX 8
typedef struct {
    float s0;
    const char *name;
} JpnSection;
static JpnSection s_sections[JPN_SECTION_MAX];
static int s_sectionN = 0;

static void SectionsAdd(float s0, const char *name, float sEnd)
{
    if (s_sectionN >= JPN_SECTION_MAX) return;
    if (s_sectionN > 0 && s0 < s_sections[s_sectionN - 1].s0 + 400.0f)
        return;
    if (s0 > sEnd - 1000.0f && s_sectionN > 0) return;
    s_sections[s_sectionN].s0 = s0;
    s_sections[s_sectionN].name = name;
    s_sectionN++;
}

static void SectionsBuild(void)
{
    s_sectionN = 0;
    int n = s_routeN;
    if (n < 64) return;
    float sEnd = s_routeS[n - 1];
    float sTownOut = -1.0f, sTownIn = -1.0f;
    float rT = 0.8f * JPN_TOWN_R;
    for (int i = 0; i < n; i++) {
        float dx = s_routeP[i].x - JPN_TOWN_X;
        float dz = s_routeP[i].y - JPN_TOWN_Z;
        if (dx * dx + dz * dz >= rT * rT) continue;
        if (s_routeS[i] < 10000.0f) sTownOut = s_routeS[i];
        if (s_routeS[i] > 0.75f * sEnd && sTownIn < 0.0f)
            sTownIn = s_routeS[i];
    }
    float sCimaIn = -1.0f, sCimaOut = -1.0f;
    for (int i = 0; i < n; i++) {
        if (s_routeY[i] < 1350.0f) continue;
        if (s_routeS[i] > 8000.0f && sCimaIn < 0.0f) sCimaIn = s_routeS[i];
        sCimaOut = s_routeS[i];
    }
    float base = (sCimaOut > 0.0f) ? sCimaOut : 0.5f * sEnd;
    float sPie = -1.0f;
    for (int i = 0; i < n; i++) {
        if (s_routeS[i] > base + 2000.0f && s_routeY[i] <= 600.0f) {
            sPie = s_routeS[i];
            break;
        }
    }
    float sValle = -1.0f, yMin = 1e9f;
    if (sPie > 0.0f) {
        float hi = (sTownIn > 0.0f) ? sTownIn : sEnd;
        for (int i = 0; i < n; i++) {
            if (s_routeS[i] < sPie || s_routeS[i] > hi) continue;
            if (s_routeY[i] < yMin) {
                yMin = s_routeY[i];
                sValle = s_routeS[i];
            }
        }
    }
    SectionsAdd(0.0f, "Pueblo de Ogo", sEnd);
    if (sCimaIn > 0.0f) {
        if (sTownOut > 0.0f)
            SectionsAdd(sTownOut, "Subida al Akagi", sEnd);
        SectionsAdd(sCimaIn, "Cima del Akagi", sEnd);
        SectionsAdd(sCimaOut, "Bajada al Onuma", sEnd);
        if (sPie > 0.0f) {
            SectionsAdd(sPie, "Orilla del Onuma", sEnd);
            if (sValle > 0.0f)
                SectionsAdd(sValle, "Regreso a Ogo", sEnd);
        }
    } else {
        /* sin macizo en el perfil: tercios genericos */
        SectionsAdd(sEnd / 3.0f, "Ladera media", sEnd);
        SectionsAdd(2.0f * sEnd / 3.0f, "Alto de la ruta", sEnd);
    }
    if (sTownIn > 0.0f)
        SectionsAdd(sTownIn, "Pueblo de Ogo", sEnd + 1.0f);
    printf("japon: secciones C7 (%d):", s_sectionN);
    for (int i = 0; i < s_sectionN; i++)
        printf(" %.1fkm %s", s_sections[i].s0 / 1000.0f,
               s_sections[i].name);
    printf("\n");
}

int JaponSectionCount(void)
{
    return s_sectionN;
}

const char *JaponSectionName(int idx)
{
    if (idx < 0 || idx >= s_sectionN) return NULL;
    return s_sections[idx].name;
}

float JaponSectionStart(int idx)
{
    if (idx < 0 || idx >= s_sectionN) return -1.0f;
    return s_sections[idx].s0;
}

int JaponSectionAt(float sMeters)
{
    if (s_sectionN <= 0) return -1;
    int idx = 0;
    for (int i = 0; i < s_sectionN; i++)
        if (s_sections[i].s0 <= sMeters) idx = i;
    return idx;
}

int JaponLandmarkCount(void)
{
    return s_lmN;
}

Vector3 JaponLandmarkPos(int i)
{
    Vector3 out = { 0.0f, 0.0f, 0.0f };
    if (i < 0 || i >= s_lmN) return out;
    out.x = s_landmarks[i].x;
    out.z = s_landmarks[i].y;
    out.y = JapHeightRaw(out.x, out.z);
    return out;
}

int JaponCrestCount(void)
{
    return s_crestN;
}

Vector3 JaponCrestPos(int i)
{
    Vector3 out = { 0.0f, 0.0f, 0.0f };
    if (i < 0 || i >= s_crestN) return out;
    out.x = s_crests[i].x;
    out.z = s_crests[i].y;
    out.y = JapHeightRaw(out.x, out.z);
    return out;
}

int JaponTreeProbe(float x, float z)
{
    Tree3DInst t;
    return Tree3DCandidate(x, z, &t) ? 1 : 0;
}

static bool Tree3DCandidate(float x, float z, Tree3DInst *out)
{
    float y = JapHeightRaw(x, z);
    if (y < 560.0f || y > 1520.0f) return false;
    /* C4: el hito fotografico se coloca SIEMPRE (arbol solitario grande) */
    bool landmark = false;
    for (int i = 0; i < s_lmN; i++) {
        float dx = x - s_landmarks[i].x, dz = z - s_landmarks[i].y;
        if (dx * dx + dz * dz < 81.0f) { landmark = true; break; }
    }
    /* C4: silencio visual en crestas (mirador sin vegetacion alta) */
    if (!landmark && ComposeC4Silence(x, z)) return false;
    /* manchas de bosque: ruido de baja frecuencia (clusters con sentido) */
    float cluster = GNoise2(x * 0.0045f + 91.7f, z * 0.0045f - 44.2f);
    float dxT = x - JPN_TOWN_X, dzT = z - JPN_TOWN_Z;
    if (dxT * dxT + dzT * dzT < JPN_TOWN_R * JPN_TOWN_R * 1.44f) return false;
    float dxT2 = x - JPN_TOWN2_X, dzT2 = z - JPN_TOWN2_Z;
    if (dxT2 * dxT2 + dzT2 * dzT2 < JPN_TOWN2_R * JPN_TOWN2_R * 0.36f) return false;
    RoadHit hit;
    RoadQuery(x, z, &hit);
    if (hit.idx >= 0) {
        if (hit.dist < 11.0f) return false;   /* nunca sobre el lecho */
        if (hit.dist > 80.0f) return false;   /* el bosque acompana la via */
        /* C4: densidad creciente cerca de la via — el umbral de cluster
         * baja junto al corredor (el bosque apreta la carretera: base
         * 0.56, 0.44 a <30 m) y sube lejos (0.62 a >50 m) */
        if (!landmark) {
            float th = (hit.dist < 30.0f) ? 0.44f
                     : (hit.dist < 50.0f) ? 0.56f : 0.62f;
            if (cluster < th) return false;
        }
    } else if (!landmark && cluster < 0.56f) {
        return false;
    }
    float sA = JapHeightRaw(x + 4.0f, z) - JapHeightRaw(x - 4.0f, z);
    float sB = JapHeightRaw(x, z + 4.0f) - JapHeightRaw(x, z - 4.0f);
    float slope = sqrtf(sA * sA + sB * sB) / 8.0f;
    if (slope > 0.50f && !landmark) return false;

    unsigned int h = (unsigned int)(x * 73.0f) * 374761393u ^
                     (unsigned int)(z * 73.0f) * 668265263u;
    h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
    float r0 = (float)(h & 0xFF) / 255.0f;
    float r1 = (float)((h >> 8) & 0xFF) / 255.0f;
    /* especie por altitud: sugi (pino) en alto, frondoso en el pie;
     * M9: parches otonales con su propio campo de ruido (bosque mixto) */
    float autumn = GNoise2(x * 0.0045f + 17.3f, z * 0.0045f + 62.9f);
    int mi;
    if (autumn > 0.60f) {
        mi = (y > 950.0f) ? 12 + (int)(r0 * 2.0f) % 2
                          : 10 + (int)(r0 * 2.0f) % 2;
    } else if (y > 950.0f) mi = (int)(r0 * 5.0f) % 5;
    else if (y > 700.0f) mi = (r0 < 0.40f) ? (int)(r0 * 5.0f) % 5
                                           : 5 + (int)(r0 * 3.0f) % 3;
    else mi = 5 + (int)(r0 * 5.0f) % 5;
    if (mi >= JPN_TREE3D_MODELS) mi = JPN_TREE3D_MODELS - 1;
    out->x = x;
    out->y = y;
    out->z = z;
    out->scale = 0.85f + r1 * 0.5f;
    out->yaw = r0 * 6.2831f;
    out->model = (unsigned char)mi;
    if (landmark) {
        /* C4: hito fotografico = arbol solitario GRANDE (frondoso) */
        out->scale = 2.1f + r1 * 0.4f;
        out->model = (unsigned char)(5 + (int)(r0 * 3.0f) % 3);
        if (out->model >= JPN_TREE3D_MODELS)
            out->model = (unsigned char)(JPN_TREE3D_MODELS - 1);
    }
    return true;
}

/* coloca los arboles 3D de un chunk lod0 en rejilla de 32 m con jitter
 * determinista por celda mundial (estable entre horneados) */
/* B7: posiciones deterministicas de los arboles 3D de un chunk (rejilla
 * de 32 m con jitter por hash + Tree3DCandidate); compartida por el
 * instancing y por la oclusion ambient del terreno */
static int Trees3DPositions(float ox, float oz, Tree3DInst *out, int max)
{
    const float cell = 32.0f;
    int cells = (int)(JPN_CHUNK_SIZE / cell);
    int n = 0;
    for (int j = 0; j < cells && n < max; j++) {
        for (int i = 0; i < cells && n < max; i++) {
            float bx = ox + (float)i * cell;
            float bz = oz + (float)j * cell;
            unsigned int hc = (unsigned int)((bx + bz) * 0.25f) * 2654435761u;
            hc ^= hc >> 13; hc *= 1274126177u; hc ^= hc >> 16;
            float jx = ((float)(hc & 0xFF) / 255.0f - 0.5f) * 20.0f;
            float jz = ((float)((hc >> 8) & 0xFF) / 255.0f - 0.5f) * 20.0f;
            float cx = bx + cell * 0.5f + jx;
            float cz = bz + cell * 0.5f + jz;
            if (!Tree3DCandidate(cx, cz, &out[n])) continue;
            n++;
        }
    }
    return n;
}

static void BuildTrees3D(int slot, float ox, float oz)
{
    s_tree3dTotal -= s_tree3dN[slot];
    s_tree3dN[slot] = 0;
    if (!s_tree3dLoaded) return;
    Tree3DInst tmp[JPN_TREE3D_PER_CHUNK];
    int n = Trees3DPositions(ox, oz, tmp, JPN_TREE3D_PER_CHUNK);
    for (int k = 0; k < n; k++) {
        s_trees3d[slot][s_tree3dN[slot]++] = tmp[k];
        s_tree3dTotal++;
    }
}

void Trees3DUnloadSlot(int slot)
{
    s_tree3dTotal -= s_tree3dN[slot];
    s_tree3dN[slot] = 0;
    s_bush3dTotal -= s_bush3dN[slot];
    s_bush3dN[slot] = 0;
    s_fence3dTotal -= s_fence3dN[slot];
    s_fence3dN[slot] = 0;
    s_field3dTotal -= s_field3dN[slot];
    s_field3dN[slot] = 0;
}

int JaponBush3DCount(void) { return s_bush3dTotal; }

int JaponFence3DCount(void) { return s_fence3dTotal; }

int JaponField3DCount(void) { return s_field3dTotal; }

/* M9: candidato de arbusto/roca en (x,z). Reglas: borde de bosque
 * (cluster en transicion), laderas rocosas (pendiente alta) y mata a pie
 * de via (margen 8.5-20 m, escaso); nunca en nucleo urbano ni lecho */
static bool Bush3DCandidate(float x, float z, Tree3DInst *out)
{
    float y = JapHeightRaw(x, z);
    if (y < 360.0f || y > 1450.0f) return false;
    float dxT = x - JPN_TOWN_X, dzT = z - JPN_TOWN_Z;
    if (dxT * dxT + dzT * dzT < JPN_TOWN_R * JPN_TOWN_R * 1.2f) return false;
    float dxT2 = x - JPN_TOWN2_X, dzT2 = z - JPN_TOWN2_Z;
    if (dxT2 * dxT2 + dzT2 * dzT2 < JPN_TOWN2_R * JPN_TOWN2_R * 0.30f)
        return false;
    /* C4: silencio visual en crestas (los arbustos tapan el mirador) */
    if (ComposeC4Silence(x, z)) return false;
    RoadHit hit;
    RoadQuery(x, z, &hit);
    float rd = -1.0f;
    if (hit.idx >= 0) {
        if (hit.dist < 8.5f) return false;
        rd = hit.dist;
    }
    float sA = JapHeightRaw(x + 4.0f, z) - JapHeightRaw(x - 4.0f, z);
    float sB = JapHeightRaw(x, z + 4.0f) - JapHeightRaw(x, z - 4.0f);
    float slope = sqrtf(sA * sA + sB * sB) / 8.0f;
    if (slope > 0.85f) return false;
    float cluster = GNoise2(x * 0.0045f + 91.7f, z * 0.0045f - 44.2f);
    bool edge = cluster > 0.40f && cluster < 0.60f;
    bool rocky = slope > 0.42f;
    unsigned int h = (unsigned int)(x * 73.0f) * 374761393u ^
                     (unsigned int)(z * 73.0f) * 668265263u;
    h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
    float r0 = (float)(h & 0xFF) / 255.0f;
    float r1 = (float)((h >> 8) & 0xFF) / 255.0f;
    float r2 = (float)((h >> 16) & 0xFF) / 255.0f;
    bool verge = (rd >= 0.0f && rd < 20.0f && r2 < 0.30f);
    if (!edge && !rocky && !verge) return false;
    int mi;
    if (rocky && r0 < 0.55f) {
        static const unsigned char ROCKS[5] = { 3, 4, 8, 9, 10 };
        mi = ROCKS[(int)(r1 * 5.0f) % 5];
    } else if (verge && y < 620.0f && r0 < 0.40f) mi = 5;
    else if (edge && r0 > 0.85f) mi = 6 + (int)(r0 * 2.0f) % 2;
    else if (y < 700.0f && r0 < 0.30f) mi = 2;
    else mi = (int)(r0 * 2.0f) % 2;
    if (mi >= JPN_BUSH3D_MODELS) mi = JPN_BUSH3D_MODELS - 1;
    out->x = x;
    out->y = y;
    out->z = z;
    out->scale = 0.80f + r1 * 0.60f;
    out->yaw = r2 * 6.2831f;
    out->model = (unsigned char)mi;
    return true;
}

/* rejilla de 16 m con jitter determinista; tope por chunk */
/* B7: posiciones deterministicas de arbustos/rocas near-field (rejilla
 * de 16 m + jitter hash + Bush3DCandidate); compartida por el instancing
 * y por la oclusion ambient del terreno */
static int Bushes3DPositions(float ox, float oz, Tree3DInst *out, int max)
{
    const float cell = 16.0f;
    int cells = (int)(JPN_CHUNK_SIZE / cell);
    int n = 0;
    for (int j = 0; j < cells && n < max; j++) {
        for (int i = 0; i < cells && n < max; i++) {
            float bx = ox + (float)i * cell;
            float bz = oz + (float)j * cell;
            unsigned int hc = (unsigned int)((bx + bz) * 0.5f) * 2654435761u;
            hc ^= hc >> 13; hc *= 1274126177u; hc ^= hc >> 16;
            float jx = ((float)(hc & 0xFF) / 255.0f - 0.5f) * 11.0f;
            float jz = ((float)((hc >> 8) & 0xFF) / 255.0f - 0.5f) * 11.0f;
            float cx = bx + cell * 0.5f + jx;
            float cz = bz + cell * 0.5f + jz;
            if (!Bush3DCandidate(cx, cz, &out[n])) continue;
            n++;
        }
    }
    return n;
}

/* B7: posiciones de las rocas de talud/corte (misma seleccion determinista
 * que EmitRock en BuildHairpinBandsChunk) para hornear la AO del terreno
 * bajo su base */
static int RocksAOPositions(float x0, float z0, Tree3DInst *out, int max)
{
    if (s_routeN < 2) return 0;
    int n = 0;
    int budget = 28;
    for (int i = 0; i < s_routeN - 1 && budget > 0; i++) {
        float mx = 0.5f * (s_routeP[i].x + s_routeP[i + 1].x);
        float mz = 0.5f * (s_routeP[i].y + s_routeP[i + 1].y);
        if (mx < x0 || mx >= x0 + JPN_CHUNK_SIZE ||
            mz < z0 || mz >= z0 + JPN_CHUNK_SIZE) continue;
        float dT2 = (mx - JPN_TOWN_X) * (mx - JPN_TOWN_X) +
                    (mz - JPN_TOWN_Z) * (mz - JPN_TOWN_Z);
        if (dT2 < JPN_TOWN_R * JPN_TOWN_R * 0.64f) continue;
        for (int side = -1; side <= 1 && budget > 0 && n < max; side += 2) {
            unsigned int rh = (unsigned int)(i * 2 + (side > 0 ? 1 : 0) + 7919u)
                              * 2654435761u;
            rh ^= rh >> 13;
            rh *= 1274126177u;
            rh ^= rh >> 16;
            float r0 = (float)(rh & 255) / 255.0f;
            float r1 = (float)((rh >> 8) & 255) / 255.0f;
            float r2 = (float)((rh >> 16) & 255) / 255.0f;
            if (r0 > 0.42f) continue;
            float nx, nz;
            SideNormal(i, &nx, &nz);
            float h = RouteHalfIdx(i, side);
            float off = h + 4.5f + r1 * 7.0f;
            float px = s_routeP[i].x + nx * off * side;
            float pz = s_routeP[i].y + nz * off * side;
            float gy = JapHeightRaw(px, pz);
            float ry = s_routeY[i];
            float sA = JapHeightRaw(px + 3.0f, pz) - JapHeightRaw(px - 3.0f, pz);
            float sB = JapHeightRaw(px, pz + 3.0f) - JapHeightRaw(px, pz - 3.0f);
            float slope = sqrtf(sA * sA + sB * sB) / 6.0f;
            bool cut = gy - ry > 0.8f;
            if (!cut && slope < 0.40f) continue;
            float sc = 0.9f + r2 * 1.7f;
            if (ry > 1000.0f) sc *= 1.25f;
            out[n].x = px;
            out[n].y = gy;
            out[n].z = pz;
            out[n].scale = sc;
            out[n].yaw = 0.0f;
            out[n].model = 0;
            n++;
            budget--;
        }
    }
    return n;
}

static void BuildBushes3D(int slot, float ox, float oz)
{
    s_bush3dTotal -= s_bush3dN[slot];
    s_bush3dN[slot] = 0;
    /* Hito 3: hook QA para el A/B de capturas (JPN_NO_BUSH3D=1) */
    if (s_qaNoBush) return;
    if (!s_bush3dLoaded) return;
    Tree3DInst tmp[JPN_BUSH3D_PER_CHUNK];
    int n = Bushes3DPositions(ox, oz, tmp, JPN_BUSH3D_PER_CHUNK);
    for (int k = 0; k < n; k++) {
        s_bushes3d[slot][s_bush3dN[slot]++] = tmp[k];
        s_bush3dTotal++;
    }
}

/* M9: vallas rurales. Colocacion a lo largo de la ruta (no en rejilla):
 * tramos de 90 m con hash determinista (existencia y lado), paneles cada
 * ~2.6 m interpolando entre puntos de ruta (que distan ~8 m), lateral fijo
 * a half+3 m, yaw alineado a la tangente. Solo region rural (criterio M4),
 * sin valla donde haya muro/guardarrail y en pendiente suave. */
static void BuildFences3D(int slot, float ox, float oz)
{
    s_fence3dTotal -= s_fence3dN[slot];
    s_fence3dN[slot] = 0;
    if (!s_fence3dLoaded) return;
    float x1 = ox + JPN_CHUNK_SIZE, z1 = oz + JPN_CHUNK_SIZE;
    for (int i = 0; i < s_routeN - 1; i++) {
        float ax = s_routeP[i].x, az = s_routeP[i].y;
        float bx = s_routeP[i + 1].x, bz = s_routeP[i + 1].y;
        bool inside =
            (ax >= ox - 6.0f && ax < x1 + 6.0f && az >= oz - 6.0f && az < z1 + 6.0f) ||
            (bx >= ox - 6.0f && bx < x1 + 6.0f && bz >= oz - 6.0f && bz < z1 + 6.0f);
        if (!inside) continue;
        float sA = s_routeS[i];
        int run = (int)(sA / 90.0f);
        unsigned int h = (unsigned int)run * 2654435761u;
        h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
        if ((float)(h & 0xFF) / 255.0f > 0.55f) continue;   /* 45% de tramos sin valla */
        int side = ((h >> 8) & 1) ? 1 : -1;
        if (s_routeWall[i] || s_routeWall[i + 1]) continue; /* guardarrail: sin valla */
        float tx = bx - ax, tz = bz - az;
        float tl = sqrtf(tx * tx + tz * tz);
        if (tl < 1e-3f) continue;
        float yaw = atan2f(tx / tl, tz / tl);
        float slA = JapHeightRaw(bx + 4.0f, bz) - JapHeightRaw(bx - 4.0f, bz);
        float slB = JapHeightRaw(bx, bz + 4.0f) - JapHeightRaw(bx, bz - 4.0f);
        if (sqrtf(slA * slA + slB * slB) / 8.0f > 0.35f) continue;
        float nx, nz;
        SideNormal(i, &nx, &nz);
        float half = (side < 0 ? s_routeHalfL[i] : s_routeHalfR[i]);
        float off = half + 3.0f;
        for (int p = 0; p < 3; p++) {
            if (s_fence3dN[slot] >= JPN_FENCE3D_PER_CHUNK) return;
            float t = (float)p / 3.0f;
            float px = ax + tx * t + nx * (float)side * off;
            float pz = az + tz * t + nz * (float)side * off;
            if (px < ox || px >= x1 || pz < oz || pz >= z1) continue;
            if (JaponRegionAt(px, pz) != 2) continue;
            unsigned int hp = (unsigned int)(px * 37.0f) * 668265263u ^
                              (unsigned int)(pz * 37.0f) * 374761393u;
            hp ^= hp >> 13; hp *= 1274126177u; hp ^= hp >> 16;
            Tree3DInst *fi = &s_fences3d[slot][s_fence3dN[slot]];
            fi->x = px;
            fi->y = JapShoulderY(px, pz);
            fi->z = pz;
            fi->scale = 0.90f + (float)(hp & 0xFF) / 255.0f * 0.25f;
            fi->yaw = yaw;
            fi->model = 0;
            s_fence3dN[slot]++;
            s_fence3dTotal++;
        }
    }
}

/* M9: campos de hierba. Manchas del campo de ruido (offset propio) dentro
 * de la region rural, rejilla de 8 m con jitter, nunca sobre el lecho ni en
 * pendiente; usa el Grass del pipeline de arbustos (indice 5) */
static void BuildFields3D(int slot, float ox, float oz)
{
    s_field3dTotal -= s_field3dN[slot];
    s_field3dN[slot] = 0;
    if (!s_bush3dLoaded) return;
    const float cell = 8.0f;
    int cells = (int)(JPN_CHUNK_SIZE / cell);
    for (int j = 0; j < cells; j++) {
        for (int i = 0; i < cells; i++) {
            if (s_field3dN[slot] >= JPN_FIELD3D_PER_CHUNK) return;
            float bx = ox + (float)i * cell;
            float bz = oz + (float)j * cell;
            unsigned int hc = (unsigned int)((bx + bz) * 0.5f) * 2654435761u;
            hc ^= hc >> 13; hc *= 1274126177u; hc ^= hc >> 16;
            float jx = ((float)(hc & 0xFF) / 255.0f - 0.5f) * 5.0f;
            float jz = ((float)((hc >> 8) & 0xFF) / 255.0f - 0.5f) * 5.0f;
            float cx = bx + cell * 0.5f + jx;
            float cz = bz + cell * 0.5f + jz;
            if (JaponRegionAt(cx, cz) != 2) continue;
            float fld = GNoise2(cx * 0.0060f + 7.7f, cz * 0.0060f - 23.1f);
            if (fld < 0.58f) continue;
            unsigned int h = (unsigned int)(cx * 73.0f) * 374761393u ^
                             (unsigned int)(cz * 73.0f) * 668265263u;
            h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
            if ((float)(h & 0xFF) / 255.0f > 0.65f) continue;
            RoadHit hit;
            RoadQuery(cx, cz, &hit);
            if (hit.idx >= 0 && hit.dist < 9.0f) continue;
            float sA = JapHeightRaw(cx + 4.0f, cz) - JapHeightRaw(cx - 4.0f, cz);
            float sB = JapHeightRaw(cx, cz + 4.0f) - JapHeightRaw(cx, cz - 4.0f);
            if (sqrtf(sA * sA + sB * sB) / 8.0f > 0.30f) continue;
            Tree3DInst *fi = &s_fields3d[slot][s_field3dN[slot]];
            fi->x = cx;
            fi->y = JapShoulderY(cx, cz);
            fi->z = cz;
            fi->scale = 0.90f + (float)((h >> 8) & 0xFF) / 255.0f * 0.70f;
            fi->yaw = (float)((h >> 16) & 0xFF) / 255.0f * 6.2831f;
            fi->model = 5;
            s_field3dN[slot]++;
            s_field3dTotal++;
        }
    }
}

int JaponTree3DCount(void) { return s_tree3dTotal; }

/* M11: region para el ambiente sonoro (criterios de la propuesta M4 en su
 * forma C, sin leer el JSON de build: ciudad por radio de pueblo, touge por
 * cota >= base+55 m con base = percentil 12 de la ruta = 505 m) */
int JaponRegionAt(float x, float z)
{
    if (!s_dataLoaded) return 2;
    float dxT = x - JPN_TOWN_X, dzT = z - JPN_TOWN_Z;
    if (dxT * dxT + dzT * dzT < JPN_TOWN_R * JPN_TOWN_R) return 0;
    float dx2 = x - JPN_TOWN2_X, dz2 = z - JPN_TOWN2_Z;
    if (dx2 * dx2 + dz2 * dz2 < JPN_TOWN2_R * JPN_TOWN2_R) return 0;
    if (JapHeightRaw(x, z) >= 560.0f) return 1;
    return 2;
}

const char *JaponRegionName(int region)
{
    switch (region) {
    case 0: return "ciudad";
    case 1: return "touge";
    default: return "rural";
    }
}

void JaponAmbienceQuery(float x, float z, int *region, float *hora,
                        float *lluvia)
{
    if (region) *region = JaponRegionAt(x, z);
    if (hora) *hora = s_timeOfDay;
    if (lluvia) *lluvia = s_rainLevel;
}

static int ExtrasModelCount(const Model *m)
{
    int n = 0;
    for (int slot = 0; slot < JPN_SLOT_N; slot++) {
        if (m[slot].meshCount > 0) n++;
    }
    return n;
}

int JaponEarthworksCount(void) { return ExtrasModelCount(s_earthC); }

int JaponChevronCount(void) { return ExtrasModelCount(s_chevC); }

int JaponHairpinBandsCount(void) { return ExtrasModelCount(s_hairC); }

float JaponCutDepth(int i)
{
    if (i < 0 || i >= s_routeN) return 0.0f;
    float best = 0.0f;
    for (int side = -1; side <= 1; side += 2) {
        float h = RouteHalfIdx(i, side);
        float nx, nz;
        SideNormal(i, &nx, &nz);
        float tx = s_routeP[i].x + nx * (h + 2.2f) * side;
        float tz = s_routeP[i].y + nz * (h + 2.2f) * side;
        float d = JapHeightRaw(tx, tz) - s_routeY[i];
        if (d > best) best = d;
    }
    return best;
}

static bool BuildChunk(int ci, int cj, int lod)
{
    int slot = cj * JPN_CHUNK_N + ci;
    int step = 1 << lod;
    bool fine = (lod == 0 && s_fineOn && s_fineChunk[slot]);
    float stepF = fine ? 0.5f : (float)step;
    int dim = fine ? ((JPN_DIM - 1) * 2 + 1) : ((JPN_DIM - 1) / step + 1);
    int verts = dim * dim;
    float ox = JPN_WIN_X0 + (float)ci * JPN_CHUNK_SIZE;
    float oz = JPN_WIN_Z0 + (float)cj * JPN_CHUNK_SIZE;

    Mesh mesh = { 0 };
    mesh.vertexCount = verts;
    mesh.triangleCount = (dim - 1) * (dim - 1) * 2;
    mesh.vertices = (float *)RL_MALLOC(sizeof(float) * (size_t)verts * 3);
    mesh.texcoords = (float *)RL_MALLOC(sizeof(float) * (size_t)verts * 2);
    mesh.indices = (unsigned short *)RL_MALLOC(sizeof(unsigned short) * (size_t)mesh.triangleCount * 3);
    mesh.colors = (unsigned char *)RL_MALLOC(sizeof(unsigned char) * (size_t)verts * 4);

    /* B7: AO de arboles (lod0): sus posiciones deterministicas se calculan
     * antes del horneado para oscurecer el terreno bajo la copa */
    Tree3DInst aoTrees[JPN_TREE3D_PER_CHUNK];
    int aoTreeN = 0;
    if (lod == 0 && s_tree3dLoaded)
        aoTreeN = Trees3DPositions(ox, oz, aoTrees, JPN_TREE3D_PER_CHUNK);
    Tree3DInst aoBush[JPN_BUSH3D_PER_CHUNK];
    int aoBushN = 0;
    if (lod == 0 && s_bush3dLoaded)
        aoBushN = Bushes3DPositions(ox, oz, aoBush, JPN_BUSH3D_PER_CHUNK);
    Tree3DInst aoRock[32];
    int aoRockN = 0;
    if (lod == 0)
        aoRockN = RocksAOPositions(ox, oz, aoRock, 32);

    float mnY = 1e9f, mxY = -1e9f;
    for (int j = 0; j < dim; j++) {
        for (int i = 0; i < dim; i++) {
            int v = j * dim + i;
            float x = ox + (float)i * (JPN_STEP * stepF);
            float z = oz + (float)j * (JPN_STEP * stepF);
            int gx = ci * (JPN_DIM - 1) + (int)((float)i * stepF);
            int gz = cj * (JPN_DIM - 1) + (int)((float)j * stepF);
            float y, slope;
            if (fine) {
                y = JapHeightRaw(x, z);
                float sA = JapHeightRaw(x + 4.0f, z) - JapHeightRaw(x - 4.0f, z);
                float sB = JapHeightRaw(x, z + 4.0f) - JapHeightRaw(x, z - 4.0f);
                slope = sqrtf(sA * sA + sB * sB) / 8.0f;
            } else if (s_multi) {
                y = JapHeightBase(x, z);
                float sA = JapHeightBase(x + 2.0f * JPN_HM_PX, z)
                         - JapHeightBase(x - 2.0f * JPN_HM_PX, z);
                float sB = JapHeightBase(x, z + 2.0f * JPN_HM_PX)
                         - JapHeightBase(x, z - 2.0f * JPN_HM_PX);
                slope = sqrtf(sA * sA + sB * sB) / 16.0f;
            } else {
                /* criterio (b) C3: la malla no-fina debe usar la MISMA
                 * convencion que raw/ribbon/fisica (nodo = centro de celda,
                 * JapHeightBase bilinear). HmNode(gx,gz) en el vertice
                 * X0+gx*8 muestreaba el nodo desplazado 4 m (convencion de
                 * esquina) y cizallaba lod0/1/2 medio nodo en pendientes:
                 * el terreno atravesaba la calzada de vias secundarias */
                y = JapHeightBase(x, z);
                float sA = HmNode(gx + 2, gz) - HmNode(gx - 2, gz);
                float sB = HmNode(gx, gz + 2) - HmNode(gx, gz - 2);
                slope = sqrtf(sA * sA + sB * sB) / 16.0f;
            }
            /* B4/#27: el terreno de lod1/lod2 acompana el peralte para que
             * la costura de lod junto a la via no muestre un escalon */
            if (lod != 0) y += JapRoadDelta(x, z);
            /* criterio (b) C3: saturacion bajo la calzada disenada en TODOS
             * los lods (margen = paso de rejilla + 1, para cubrir los nodos
             * que influyen en la calzada; pad > amplitud de ruido + error
             * de interpolacion del asfalto => poke imposible) */
            float pad = (stepF < 0.75f) ? 0.35f
                      : (stepF < 1.5f) ? 1.30f
                      : (stepF < 3.0f) ? 1.35f : 1.50f;
            float margin = (stepF < 1.5f)
                               ? JPN_STEP * stepF * 2.6f + 1.0f
                               : JPN_STEP * stepF * 1.5f + 1.0f;
            y = JapTerrainClamp(x, z, y, margin, pad);
            if (y < mnY) mnY = y;
            if (y > mxY) mxY = y;
            mesh.vertices[v * 3 + 0] = x;
            mesh.vertices[v * 3 + 1] = y;
            mesh.vertices[v * 3 + 2] = z;
            mesh.texcoords[v * 2 + 0] = (x - JPN_WIN_X0) / 16.0f;
            mesh.texcoords[v * 2 + 1] = (z - JPN_WIN_Z0) / 16.0f;
            Color c = GroundColorH(x, z, y, slope);
            float ao = GroundAO(x, z);
            for (int tk = 0; tk < aoTreeN; tk++) {
                float tdx = x - aoTrees[tk].x;
                float tdz = z - aoTrees[tk].z;
                float td2 = tdx * tdx + tdz * tdz;
                if (td2 < 9.0f) {
                    float td = sqrtf(td2);
                    ao *= 1.0f - 0.30f * (1.0f - td / 3.0f);
                }
            }
            for (int tk = 0; tk < aoBushN; tk++) {
                float tdx = x - aoBush[tk].x;
                float tdz = z - aoBush[tk].z;
                float td2 = tdx * tdx + tdz * tdz;
                if (td2 < 12.25f) {
                    float td = sqrtf(td2);
                    ao *= 1.0f - 0.30f * (1.0f - td / 3.5f);
                }
            }
            for (int tk = 0; tk < aoRockN; tk++) {
                float tdx = x - aoRock[tk].x;
                float tdz = z - aoRock[tk].z;
                float td2 = tdx * tdx + tdz * tdz;
                if (td2 < 7.84f) {
                    float td = sqrtf(td2);
                    ao *= 1.0f - 0.30f * (1.0f - td / 2.8f);
                }
            }
            for (int fk = 0; fk < s_furnN; fk++) {
                float fdx = x - s_furn[fk].x;
                float fdz = z - s_furn[fk].z;
                float fd2 = fdx * fdx + fdz * fdz;
                float frad = (s_furn[fk].kind == 1) ? 3.0f
                             : (s_furn[fk].kind == 4) ? 2.5f
                             : (s_furn[fk].kind == 0) ? 1.2f : 0.8f;
                if (fd2 < frad * frad) {
                    float fd = sqrtf(fd2);
                    ao *= 1.0f - 0.30f * (1.0f - fd / frad);
                }
            }
            mesh.colors[v * 4 + 0] = (unsigned char)(c.r * ao);
            mesh.colors[v * 4 + 1] = (unsigned char)(c.g * ao);
            mesh.colors[v * 4 + 2] = (unsigned char)(c.b * ao);
            mesh.colors[v * 4 + 3] = 255;
        }
    }

    int idx = 0;
    for (int j = 0; j < dim - 1; j++) {
        for (int i = 0; i < dim - 1; i++) {
            unsigned short v0 = (unsigned short)(j * dim + i);
            unsigned short v1 = (unsigned short)(j * dim + i + 1);
            unsigned short v2 = (unsigned short)((j + 1) * dim + i);
            unsigned short v3 = (unsigned short)((j + 1) * dim + i + 1);
            mesh.indices[idx++] = v0;
            mesh.indices[idx++] = v2;
            mesh.indices[idx++] = v1;
            mesh.indices[idx++] = v1;
            mesh.indices[idx++] = v2;
            mesh.indices[idx++] = v3;
        }
    }

    MeshComputeNormalsFlat(&mesh);
    UploadMesh(&mesh, false);
    Model *dst = (lod == 0) ? &s_chunks[slot]
               : (lod == 1) ? &s_chunksMid[slot] : &s_chunksFar[slot];
    *dst = LoadModelFromMesh(mesh);
    {
        float ccx = ox + JPN_CHUNK_SIZE * 0.5f;
        float ccz = oz + JPN_CHUNK_SIZE * 0.5f;
        float dtx = ccx - JPN_TOWN2_X, dtz = ccz - JPN_TOWN2_Z;
        float tr2 = (JPN_TOWN2_R + JPN_CHUNK_SIZE) * (JPN_TOWN2_R + JPN_CHUNK_SIZE);
        bool town = s_groundTownLoaded && (dtx * dtx + dtz * dtz) < tr2;
        dst->materials[0].maps[MATERIAL_MAP_DIFFUSE].texture =
            town ? s_groundTownTex : s_groundTex;
    }
    if (lod == 0) {
        s_chunkBuilt[slot] = true;
        s_chunkEnvVer[slot] = s_envVersion;
    }
    else if (lod == 1) s_chunkMidBuilt[slot] = true;
    else s_chunkFarBuilt[slot] = true;

    {
        s_chunkMinY[slot] = mnY;
        s_chunkMaxY[slot] = mxY;
        s_chunkBakeX[slot] = s_listener.x;
        s_chunkBakeZ[slot] = s_listener.z;
    }
    BuildChunkExtras(slot);

    if (lod != 0) return true;

    BuildTrees3D(slot, ox, oz);
    BuildBushes3D(slot, ox, oz);
    BuildFences3D(slot, ox, oz);
    BuildFields3D(slot, ox, oz);

    MeshBuilder mb;
    MB_Init(&mb);
    unsigned seed = (unsigned)(slot * 2654435761u + 12345u);
    for (int t = 0; t < 120; t++) {
        bool densSkip = false;
        seed = seed * 1664525u + 1013904223u;
        float r0 = (float)((seed >> 8) & 0xFFFF) / 65535.0f;
        seed = seed * 1664525u + 1013904223u;
        float r1 = (float)((seed >> 8) & 0xFFFF) / 65535.0f;
        seed = seed * 1664525u + 1013904223u;
        float r2 = (float)((seed >> 8) & 0xFFFF) / 65535.0f;
        seed = seed * 1664525u + 1013904223u;
        float r3 = (float)((seed >> 8) & 0xFFFF) / 65535.0f;
        float x = ox + r0 * JPN_CHUNK_SIZE;
        float z = oz + r1 * JPN_CHUNK_SIZE;
        for (int ti = 0; ti < s_tree3dN[slot]; ti++) {
            float tdx = s_trees3d[slot][ti].x - x;
            float tdz = s_trees3d[slot][ti].z - z;
            if (tdx * tdx + tdz * tdz < 64.0f) { densSkip = true; break; }
        }
        if (densSkip) continue;
        float y = JapHeightRaw(x, z);
        float dens = 0.0f;
        if (y < 620.0f) dens = 0.22f;
        else if (y < 1180.0f) dens = 0.72f;
        else if (y < 1480.0f) dens = 0.30f;
        float dx = x - JPN_TOWN_X, dz = z - JPN_TOWN_Z;
        if (dx * dx + dz * dz < JPN_TOWN_R * JPN_TOWN_R) continue;
        RoadHit hit;
        RoadQuery(x, z, &hit);
        if (hit.idx >= 0 && hit.dist < 9.0f) continue;
        /* C4: densidad creciente cerca de la via (x1.7 a <20 m, x0.45
         * lejos) y silencio visual en crestas (mirador despejado) */
        if (hit.idx >= 0) {
            dens *= (hit.dist < 20.0f) ? 1.7f
                  : (hit.dist < 45.0f) ? 1.0f : 0.45f;
        }
        if (ComposeC4Silence(x, z)) dens *= 0.15f;
        if (r2 > dens) continue;
        float sA = JapHeightRaw(x + 4.0f, z) - JapHeightRaw(x - 4.0f, z);
        float sB = JapHeightRaw(x, z + 4.0f) - JapHeightRaw(x, z - 4.0f);
        float slope = sqrtf(sA * sA + sB * sB) / 8.0f;
        if (slope > 0.55f) continue;
        /* M9: vegetacion variada por altitud (atlas veg.png 2x2:
         * q0 sugi, q1 frondoso, q2 arbusto, q3 bambu) */
        float px01 = r1;
        int q;
        if (y > 1180.0f) {
            q = 0;
        } else if (y < 620.0f) {
            if (px01 < 0.34f) q = 1;
            else if (px01 < 0.60f) q = 2;
            else if (px01 < 0.80f) q = 3;
            else q = 1;
        } else {
            if (px01 < 0.55f) q = 0;
            else if (px01 < 0.85f) q = 1;
            else q = 2;
        }
        int qx = q & 1, qy = q >> 1;
        float u0 = (float)qx * 0.5f;
        float v0 = (float)qy * 0.5f;
        float ya = r2 * 3.14159f;
        unsigned char tv = (unsigned char)(200.0f + r3 * 55.0f);
        Color tint = { tv, tv, tv, 255 };
        if (q == 2) {
            float fw = 2.0f + r0 * 2.2f;
            float fh = 1.3f + r1 * 1.1f;
            float cy = y + fh * 0.5f;
            MB_AddFace(&mb, x, z, cy - fh * 0.5f, cy + fh * 0.5f, ya,
                       fw * 0.5f, u0 + 0.005f, u0 + 0.455f, v0 + 0.455f,
                       v0 + 0.005f, tint);
            MB_AddFace(&mb, x, z, cy - fh * 0.42f, cy + fh * 0.42f, ya + 1.5708f,
                       fw * 0.42f, u0 + 0.005f, u0 + 0.455f, v0 + 0.455f,
                       v0 + 0.005f, tint);
            continue;
        }
        float th = (q == 3) ? (1.6f + r3 * 1.6f) : (1.1f + r3 * 1.2f);
        float tw = (q == 3) ? (0.045f + r0 * 0.02f) : (0.11f + r3 * 0.05f);
        MB_AddBox(&mb, x, y + th * 0.5f, z, tw, th * 0.5f, tw,
                  u0 + 0.475f, v0 + 0.475f, WHITE);
        float fw, fh;
        if (q == 0) {
            fw = 2.4f + r0 * 2.6f;
            fh = 3.0f + r1 * 2.8f;
        } else if (q == 1) {
            fw = 2.8f + r0 * 2.4f;
            fh = 2.8f + r1 * 2.2f;
        } else {
            fw = 1.6f + r0 * 1.2f;
            fh = 3.2f + r1 * 2.4f;
        }
        float cy = y + th + fh * 0.42f;
        MB_AddFace(&mb, x, z, cy - fh * 0.5f, cy + fh * 0.5f, ya,
                   fw * 0.5f, u0 + 0.005f, u0 + 0.455f, v0 + 0.455f,
                   v0 + 0.005f, tint);
        MB_AddFace(&mb, x, z, cy - fh * 0.42f, cy + fh * 0.42f, ya + 1.5708f,
                   fw * 0.42f, u0 + 0.005f, u0 + 0.455f, v0 + 0.455f,
                   v0 + 0.005f, tint);
    }
    if (!MB_Build(&mb, &s_decor[slot])) {
        s_decor[slot] = (Model) { 0 };
    } else {
        s_decor[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = s_vegTexLoaded ? s_vegTex : s_treeTex;
        if (s_cutoutLoaded) s_decor[slot].materials[0].shader = s_cutout;
    }
    s_chunkBuilt[slot] = true;
    return true;
}

static void UnloadChunk(int slot)
{
    if (s_chunkBuilt[slot]) {
        UnloadModel(s_chunks[slot]);
        s_chunks[slot] = (Model) { 0 };
        s_chunkBuilt[slot] = false;
    }
    if (s_chunkMidBuilt[slot]) {
        UnloadModel(s_chunksMid[slot]);
        s_chunksMid[slot] = (Model) { 0 };
        s_chunkMidBuilt[slot] = false;
    }
    if (s_chunkFarBuilt[slot]) {
        UnloadModel(s_chunksFar[slot]);
        s_chunksFar[slot] = (Model) { 0 };
        s_chunkFarBuilt[slot] = false;
    }
    if (s_decor[slot].meshCount > 0) UnloadModel(s_decor[slot]);
    s_decor[slot] = (Model) { 0 };
    Trees3DUnloadSlot(slot);
    if (s_extrasBuilt[slot]) {
        if (s_ribbonC[slot].meshCount > 0) UnloadModel(s_ribbonC[slot]);
        if (s_railsC[slot].meshCount > 0) UnloadModel(s_railsC[slot]);
        if (s_secRailsC[slot].meshCount > 0) UnloadModel(s_secRailsC[slot]);
        if (s_bldsC[slot].meshCount > 0) UnloadModel(s_bldsC[slot]);
        if (s_curbsC[slot].meshCount > 0) UnloadModel(s_curbsC[slot]);
        if (s_signsC[slot].meshCount > 0) UnloadModel(s_signsC[slot]);
        if (s_furnC[slot].meshCount > 0) UnloadModel(s_furnC[slot]);
        if (s_earthC[slot].meshCount > 0) UnloadModel(s_earthC[slot]);
        if (s_chevC[slot].meshCount > 0) UnloadModel(s_chevC[slot]);
        if (s_hairC[slot].meshCount > 0) UnloadModel(s_hairC[slot]);
        s_furnC[slot] = (Model) { 0 };
        s_earthC[slot] = (Model) { 0 };
        s_chevC[slot] = (Model) { 0 };
        s_hairC[slot] = (Model) { 0 };
        s_ribbonC[slot] = (Model) { 0 };
        s_railsC[slot] = (Model) { 0 };
        s_secRailsC[slot] = (Model) { 0 };
        s_bldsC[slot] = (Model) { 0 };
        s_curbsC[slot] = (Model) { 0 };
        s_signsC[slot] = (Model) { 0 };
        s_extrasBuilt[slot] = false;
    }
}

static Texture2D MakeRoadTexture(void)
{
    Image img = GenImageColor(64, 128, (Color) { 72, 72, 74, 255 });
    for (int y = 0; y < 128; y++) {
        for (int x = 0; x < 64; x++) {
            unsigned char n = (unsigned char)(rand() % 22);
            Color c = GetImageColor(img, x, y);
            c.r = (unsigned char)(c.r + n - 11);
            c.g = (unsigned char)(c.g + n - 11);
            c.b = (unsigned char)(c.b + n - 11);
            ImageDrawPixel(&img, x, y, c);
        }
    }
    for (int y = 0; y < 128; y++) {
        if ((y / 12) % 2 == 0) {
            for (int x = 30; x < 34; x++) {
                ImageDrawPixel(&img, x, y, (Color) { 208, 202, 160, 255 });
            }
        }
    }
    for (int y = 0; y < 128; y++) {
        for (int x = 0; x < 3; x++) {
            Color edge = { 190, 188, 182, 255 };
            ImageDrawPixel(&img, x, y, edge);
            ImageDrawPixel(&img, 63 - x, y, edge);
        }
    }
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_BILINEAR);
    return tex;
}

static void SideNormal(int i, float *nx, float *nz)
{
    int a = i > 0 ? i - 1 : 0;
    int b = i < s_routeN - 1 ? i + 1 : i;
    float tx = s_routeP[b].x - s_routeP[a].x;
    float tz = s_routeP[b].y - s_routeP[a].y;
    float len = sqrtf(tx * tx + tz * tz);
    if (len < 1e-6f) {
        tx = 1.0f;
        tz = 0.0f;
        len = 1.0f;
    }
    *nx = -tz / len;
    *nz = tx / len;
}

bool JaponBuild(void)
{
    if (!JaponLoadData()) return false;

    if (!s_groundTexLoaded) {
        s_groundTex = LoadTexture(JPN_ASSET_DIR "ground.png");
        GenTextureMipmaps(&s_groundTex);
        SetTextureFilter(s_groundTex, TEXTURE_FILTER_TRILINEAR);
        SetTextureWrap(s_groundTex, TEXTURE_WRAP_REPEAT);
        s_groundTexLoaded = true;
    }
    if (!s_groundTownLoaded && FileExists(JPN_ASSET_DIR "ground_town.png")) {
        s_groundTownTex = LoadTexture(JPN_ASSET_DIR "ground_town.png");
        GenTextureMipmaps(&s_groundTownTex);
        SetTextureFilter(s_groundTownTex, TEXTURE_FILTER_TRILINEAR);
        SetTextureWrap(s_groundTownTex, TEXTURE_WRAP_REPEAT);
        s_groundTownLoaded = true;
    }
    if (!s_roadTexLoaded) {
        FILE *rf = fopen(JPN_ASSET_DIR "road.png", "rb");
        if (rf) {
            fclose(rf);
            s_roadTex = LoadTexture(JPN_ASSET_DIR "road.png");
            GenTextureMipmaps(&s_roadTex);
        } else {
            s_roadTex = MakeRoadTexture();
        }
        SetTextureFilter(s_roadTex, TEXTURE_FILTER_TRILINEAR);
        s_roadTexLoaded = true;
    }
    if (!s_wallTexLoaded) {
        s_wallTex = LoadTexture(JPN_ASSET_DIR "wall.png");
        SetTextureFilter(s_wallTex, TEXTURE_FILTER_BILINEAR);
        s_wallTexLoaded = true;
    }
    if (!s_bldTexLoaded && FileExists(JPN_ASSET_DIR "facades.png")) {
        s_bldTex = LoadTexture(JPN_ASSET_DIR "facades.png");
        GenTextureMipmaps(&s_bldTex);
        SetTextureFilter(s_bldTex, TEXTURE_FILTER_TRILINEAR);
        SetTextureWrap(s_bldTex, TEXTURE_WRAP_REPEAT);
        s_bldTexLoaded = true;
    }
    if (!s_treeTexLoaded) {
        s_treeTex = LoadTexture(JPN_ASSET_DIR "tree.png");
        SetTextureFilter(s_treeTex, TEXTURE_FILTER_BILINEAR);
        s_treeTexLoaded = true;
    }
    if (!s_vegTexLoaded) {
        s_vegTex = LoadTexture(JPN_ASSET_DIR "veg.png");
        SetTextureFilter(s_vegTex, TEXTURE_FILTER_BILINEAR);
        s_vegTexLoaded = true;
    }
    if (!s_signTexLoaded) {
        s_signTex = LoadTexture(JPN_ASSET_DIR "signs.png");
        SetTextureFilter(s_signTex, TEXTURE_FILTER_BILINEAR);
        s_signTexLoaded = true;
    }
    if (!s_cutoutLoaded) {
        if (getenv("JPN_NO_CUTOUT") == NULL) {
            s_cutout = LoadShaderFromMemory(NULL, JPN_CUTOUT_FS);
        }
        if (s_cutout.id != 0) s_cutoutLoaded = true;
    }
    if (!s_tree3dLoaded) {
        static const char *TREE_GLBS[JPN_TREE3D_MODELS] = {
            "assets/decor/nature/PineTree_1.glb",
            "assets/decor/nature/PineTree_2.glb",
            "assets/decor/nature/PineTree_3.glb",
            "assets/decor/nature/PineTree_4.glb",
            "assets/decor/nature/PineTree_5.glb",
            "assets/decor/nature/CommonTree_1.glb",
            "assets/decor/nature/CommonTree_2.glb",
            "assets/decor/nature/CommonTree_3.glb",
            "assets/decor/nature/CommonTree_4.glb",
            "assets/decor/nature/CommonTree_5.glb",
            "assets/decor/nature/CommonTree_Autumn_1.glb",
            "assets/decor/nature/CommonTree_Autumn_2.glb",
            "assets/decor/nature/PineTree_Autumn_1.glb",
            "assets/decor/nature/PineTree_Autumn_2.glb"
        };
        static const float TREE_H[JPN_TREE3D_MODELS] = {
            9.0f, 10.0f, 8.5f, 10.5f, 9.0f,
            8.0f, 9.0f, 8.0f, 8.5f, 9.0f,
            8.5f, 9.0f, 9.0f, 10.0f
        };
        int okN = 0;
        for (int i = 0; i < JPN_TREE3D_MODELS; i++) {
            if (!ModelTryLoadRel(TREE_GLBS[i], &s_tree3d[i])) continue;
            BoundingBox bb = GetModelBoundingBox(s_tree3d[i]);
            float nat = bb.max.y - bb.min.y;
            if (nat < 0.01f) nat = 1.0f;
            /* altura objetivo: escala precalculada por modelo */
            s_tree3dScale[i] = TREE_H[i] / nat;
            s_tree3dBase[i] = s_tree3d[i].materials[0].maps[MATERIAL_MAP_DIFFUSE].color;
            okN++;
        }
        if (okN > 0) {
            s_tree3dLoaded = true;
            TraceLog(LOG_INFO, "japon: arboles 3D cargados (%d/%d)", okN,
                     JPN_TREE3D_MODELS);
        }
    }
    if (!s_bush3dLoaded) {
        static const char *BUSH_GLBS[JPN_BUSH3D_MODELS] = {
            "assets/decor/nature/Bush_1.glb",
            "assets/decor/nature/Bush_2.glb",
            "assets/decor/nature/BushBerries_1.glb",
            "assets/decor/nature/Rock_1.glb",
            "assets/decor/nature/Rock_Moss_1.glb",
            "assets/decor/nature/Grass.glb",
            "assets/decor/nature/TreeStump.glb",
            "assets/decor/nature/WoodLog.glb",
            "assets/decor/nature/Rock_2.glb",
            "assets/decor/nature/Rock_3.glb",
            "assets/decor/nature/Rock_4.glb"
        };
        static const float BUSH_H[JPN_BUSH3D_MODELS] = {
            1.30f, 1.10f, 1.20f, 1.00f, 1.20f,
            0.70f, 0.90f, 1.00f, 1.00f, 1.10f, 1.30f
        };
        int okB = 0;
        for (int i = 0; i < JPN_BUSH3D_MODELS; i++) {
            if (!ModelTryLoadRel(BUSH_GLBS[i], &s_bush3d[i])) continue;
            BoundingBox bb = GetModelBoundingBox(s_bush3d[i]);
            float nat = bb.max.y - bb.min.y;
            if (nat < 0.01f) nat = 1.0f;
            s_bush3dScale[i] = BUSH_H[i] / nat;
            s_bush3dBase[i] = s_bush3d[i].materials[0].maps[MATERIAL_MAP_DIFFUSE].color;
            okB++;
        }
        if (okB > 0) {
            s_bush3dLoaded = true;
            TraceLog(LOG_INFO, "japon: arbustos 3D cargados (%d/%d)", okB,
                     JPN_BUSH3D_MODELS);
        }
    }
    if (!s_fence3dLoaded) {
        if (ModelTryLoadRel("assets/decor/street/construction-fence.glb",
                            &s_fence3d)) {
            BoundingBox bb = GetModelBoundingBox(s_fence3d);
            float nat = bb.max.y - bb.min.y;
            if (nat < 0.01f) nat = 1.0f;
            s_fence3dScale = 1.0f / nat;
            s_fence3dBase = s_fence3d.materials[0].maps[MATERIAL_MAP_DIFFUSE].color;
            s_fence3dLoaded = true;
            TraceLog(LOG_INFO, "japon: vallas rurales cargadas (escala %.1f)",
                     s_fence3dScale);
        }
    }
    if (!s_bldShaderLoaded) {
        if (getenv("JPN_NO_CUTOUT") == NULL) {
            s_bldShader = LoadShaderFromMemory(NULL, JPN_BLD_FS);
        }
        if (s_bldShader.id != 0) {
            s_bldShaderLoaded = true;
            s_bldNightLoc = GetShaderLocation(s_bldShader, "uNight");
            float nf = 0.0f;
            JaponSkyPalette(s_timeOfDay, NULL, NULL, &nf);
            BeginShaderMode(s_bldShader);
            SetShaderValue(s_bldShader, s_bldNightLoc, &nf, SHADER_UNIFORM_FLOAT);
            EndShaderMode();
        }
    }

    int scx = (int)((s_listener.x - JPN_WIN_X0) / JPN_CHUNK_SIZE);
    int scz = (int)((s_listener.z - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
    for (int j = -1; j <= 1; j++) {
        for (int i = -1; i <= 1; i++) {
            int ci = scx + i, cj = scz + j;
            if (ci < 0 || cj < 0 || ci >= JPN_CHUNK_N || cj >= JPN_CHUNK_N) continue;
            int slot = cj * JPN_CHUNK_N + ci;
            if (!s_chunkBuilt[slot]) BuildChunk(ci, cj, 0);
        }
    }
    return true;
}

void JaponSetListener(Vector3 pos)
{
    float ldt = GetFrameTime();
    if (ldt <= 0.0f || ldt < 0.001f) ldt = 1.0f / 60.0f;
    {
        float vx = (pos.x - s_listener.x) / ldt;
        float vz = (pos.z - s_listener.z) / ldt;
        float sp = sqrtf(vx * vx + vz * vz);
        if (sp < 400.0f) s_listenerSpd = sp;
    }
    s_listener = pos;
    JaponTrafficTick(ldt);
    if (s_multi && s_tileSize > 0.0f) {
        float nearR = s_tileSize * 1.5f;
        JaponEnsureTiles(pos.x, pos.z, nearR < s_drawDist ? nearR : s_drawDist);
    }
}

void JaponSetDrawDistance(float d)
{
    if (d < 600.0f) d = 600.0f;
    if (d > 2400.0f) d = 2400.0f;
    s_drawDist = d;
    /* C5: la niebla cerraba a d-300 (900 m con el default 1200) y no se
     * percibia; con d*0.45 (540 m con dd 1200) el velo atmosferico empieza
     * a notarse a mitad de camino y la bruma horneada se lee sin tapar el
     * mundo */
    s_fogDist = d * 0.45f;
    if (s_fogDist < 400.0f) s_fogDist = 400.0f;
}

float JaponGetDrawDistance(void)
{
    return s_drawDist;
}

void JaponDraw(void)
{
    double tDraw = GetTime();
    double buildAtStart = s_perfBuildMs;
    UpdateFrustum();
    Color amb;
    float nightF = 0.0f;
    JaponSkyPalette(s_timeOfDay, NULL, &amb, &nightF);
    /* M6: recorte de dibujado de noche (la niebla lo acompana al rebake) */
    float effDist = s_drawDist * (1.0f - 0.55f * nightF);
    if (effDist < 700.0f) effDist = 700.0f;
    float cullD2 = effDist * effDist;
    float lod1D2 = (0.35f * effDist) * (0.35f * effDist);
    float lod2D2 = (0.70f * effDist) * (0.70f * effDist);
    int budget = 3;
    int rebake = 2;
    int scx = (int)((s_listener.x - JPN_WIN_X0) / JPN_CHUNK_SIZE);
    int scz = (int)((s_listener.z - JPN_WIN_Z0) / JPN_CHUNK_SIZE);
    int reach = (int)(s_drawDist / JPN_CHUNK_SIZE) + 1;
    for (int ring = 0; ring <= reach; ring++) {
        for (int j = scz - ring; j <= scz + ring; j++) {
            for (int i = scx - ring; i <= scx + ring; i++) {
                if (i < 0 || j < 0 || i >= JPN_CHUNK_N || j >= JPN_CHUNK_N) continue;
                if (ring > 0 && abs(i - scx) != ring && abs(j - scz) != ring) continue;
                int slot = j * JPN_CHUNK_N + i;
                float ccx = JPN_WIN_X0 + ((float)i + 0.5f) * JPN_CHUNK_SIZE;
                float ccz = JPN_WIN_Z0 + ((float)j + 0.5f) * JPN_CHUNK_SIZE;
                float dx = ccx - s_listener.x, dz = ccz - s_listener.z;
                float d2 = dx * dx + dz * dz;
                if (d2 > cullD2) continue;
                int lod = (d2 > lod2D2) ? 2 : ((d2 > lod1D2) ? 1 : 0);
                bool built = (lod == 0) ? s_chunkBuilt[slot]
                           : ((lod == 1) ? s_chunkMidBuilt[slot] : s_chunkFarBuilt[slot]);
                float cy = 0.5f * (s_chunkMinY[slot] + s_chunkMaxY[slot]);
                float hy = 0.5f * (s_chunkMaxY[slot] - s_chunkMinY[slot]);
                float rad = 181.0f + ((hy > 0.0f) ? hy : 0.0f);
                if (built) {
                    if (!FrustumSphere(ccx, cy, ccz, rad)) continue;
                } else if (!FrustumSphereH(ccx, ccz, rad)) {
                    continue;
                }
                if (!built) {
                    if (budget > 0) {
                        double tBuild = GetTime();
                        BuildChunk(i, j, lod);
                        s_perfBuildMs += PerfMsSince(tBuild);
                        budget--;
                    }
                    continue;
                }
                if (rebake > 0 &&
                    (s_chunkEnvVer[slot] != s_envVersion ||
                     fabsf(s_listener.x - s_chunkBakeX[slot]) > 256.0f ||
                     fabsf(s_listener.z - s_chunkBakeZ[slot]) > 256.0f)) {
                    double tBuild = GetTime();
                    UnloadChunk(slot);
                    BuildChunk(i, j, lod);
                    s_chunkEnvVer[slot] = s_envVersion;
                    s_perfBuildMs += PerfMsSince(tBuild);
                    rebake--;
                }
                Model *m = (lod == 0) ? &s_chunks[slot]
                         : ((lod == 1) ? &s_chunksMid[slot] : &s_chunksFar[slot]);
                if (m->meshCount > 0) {
                    m->materials[0].maps[MATERIAL_MAP_DIFFUSE].color = amb;
                    DrawModel(*m, (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                }
                if (lod == 0 && s_decor[slot].meshCount > 0) {
                    s_decor[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].color = amb;
                    DrawModel(s_decor[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                }
                if (lod == 0 && s_tree3dN[slot] > 0) {
                    /* B2/#21: arboles 3D near-field; cull por chunk (lod0) y
                     * radio 180 m; tinte = color base del GLB x ambiente */
                    for (int ti = 0; ti < s_tree3dN[slot]; ti++) {
                        Tree3DInst *ti3 = &s_trees3d[slot][ti];
                        float tdx = ti3->x - s_listener.x;
                        float tdz = ti3->z - s_listener.z;
                        if (tdx * tdx + tdz * tdz > 180.0f * 180.0f) continue;
                        Model *tm = &s_tree3d[ti3->model];
                        Color base = s_tree3dBase[ti3->model];
                        Color tint = {
                            (unsigned char)(base.r * amb.r / 255),
                            (unsigned char)(base.g * amb.g / 255),
                            (unsigned char)(base.b * amb.b / 255),
                            255
                        };
                        tm->materials[0].maps[MATERIAL_MAP_DIFFUSE].color = tint;
                        DrawModelEx(*tm, (Vector3) { ti3->x, ti3->y, ti3->z },
                                    (Vector3) { 0.0f, 1.0f, 0.0f },
                                    ti3->yaw * RAD2DEG,
                                    (Vector3) { ti3->scale * s_tree3dScale[ti3->model],
                                                ti3->scale * s_tree3dScale[ti3->model],
                                                ti3->scale * s_tree3dScale[ti3->model] },
                                    WHITE);
                    }
                }
                if (lod == 0 && s_bush3dN[slot] > 0) {
                    /* M9: arbustos/rocas near-field, cull 120 m (son pequenos) */
                    for (int bi = 0; bi < s_bush3dN[slot]; bi++) {
                        Tree3DInst *bi3 = &s_bushes3d[slot][bi];
                        float bdx = bi3->x - s_listener.x;
                        float bdz = bi3->z - s_listener.z;
                        if (bdx * bdx + bdz * bdz > 120.0f * 120.0f) continue;
                        Model *bm = &s_bush3d[bi3->model];
                        Color base = s_bush3dBase[bi3->model];
                        Color tint = {
                            (unsigned char)(base.r * amb.r / 255),
                            (unsigned char)(base.g * amb.g / 255),
                            (unsigned char)(base.b * amb.b / 255),
                            255
                        };
                        bm->materials[0].maps[MATERIAL_MAP_DIFFUSE].color = tint;
                        DrawModelEx(*bm, (Vector3) { bi3->x, bi3->y, bi3->z },
                                    (Vector3) { 0.0f, 1.0f, 0.0f },
                                    bi3->yaw * RAD2DEG,
                                    (Vector3) { bi3->scale * s_bush3dScale[bi3->model],
                                                bi3->scale * s_bush3dScale[bi3->model],
                                                bi3->scale * s_bush3dScale[bi3->model] },
                                    WHITE);
                    }
                }
                if (lod == 0 && s_field3dN[slot] > 0) {
                    /* M9: campos de hierba, cull 120 m igual que arbustos */
                    for (int fi = 0; fi < s_field3dN[slot]; fi++) {
                        Tree3DInst *fd3 = &s_fields3d[slot][fi];
                        float fdx = fd3->x - s_listener.x;
                        float fdz = fd3->z - s_listener.z;
                        if (fdx * fdx + fdz * fdz > 120.0f * 120.0f) continue;
                        Model *fm = &s_bush3d[fd3->model];
                        Color base = s_bush3dBase[fd3->model];
                        Color tint = {
                            (unsigned char)(base.r * amb.r / 255),
                            (unsigned char)(base.g * amb.g / 255),
                            (unsigned char)(base.b * amb.b / 255),
                            255
                        };
                        fm->materials[0].maps[MATERIAL_MAP_DIFFUSE].color = tint;
                        DrawModelEx(*fm, (Vector3) { fd3->x, fd3->y, fd3->z },
                                    (Vector3) { 0.0f, 1.0f, 0.0f },
                                    fd3->yaw * RAD2DEG,
                                    (Vector3) { fd3->scale * s_bush3dScale[fd3->model],
                                                fd3->scale * s_bush3dScale[fd3->model],
                                                fd3->scale * s_bush3dScale[fd3->model] },
                                    WHITE);
                    }
                }
                if (lod == 0 && s_fence3dN[slot] > 0) {
                    /* M9: vallas rurales, mismo cull 120 m que los arbustos */
                    for (int fi = 0; fi < s_fence3dN[slot]; fi++) {
                        Tree3DInst *fn3 = &s_fences3d[slot][fi];
                        float fdx = fn3->x - s_listener.x;
                        float fdz = fn3->z - s_listener.z;
                        if (fdx * fdx + fdz * fdz > 120.0f * 120.0f) continue;
                        Color base = s_fence3dBase;
                        Color tint = {
                            (unsigned char)(base.r * amb.r / 255),
                            (unsigned char)(base.g * amb.g / 255),
                            (unsigned char)(base.b * amb.b / 255),
                            255
                        };
                        s_fence3d.materials[0].maps[MATERIAL_MAP_DIFFUSE].color = tint;
                        DrawModelEx(s_fence3d,
                                    (Vector3) { fn3->x, fn3->y, fn3->z },
                                    (Vector3) { 0.0f, 1.0f, 0.0f },
                                    fn3->yaw * RAD2DEG,
                                    (Vector3) { fn3->scale * s_fence3dScale,
                                                fn3->scale * s_fence3dScale,
                                                fn3->scale * s_fence3dScale },
                                    WHITE);
                    }
                }
                if (s_extrasBuilt[slot]) {
                    if (s_ribbonC[slot].meshCount > 0) {
                        /* M12: asfalto mojado con lluvia (mas oscuro y
                         * azulado, se intensifica con el nivel) */
                        Color wet = amb;
                        float rl = s_rainLevel;
                        wet.r = (unsigned char)(amb.r * (1.0f - 0.30f * rl));
                        wet.g = (unsigned char)(amb.g * (1.0f - 0.28f * rl));
                        wet.b = (unsigned char)(amb.b * (1.0f - 0.20f * rl));
                        s_ribbonC[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].color = wet;
                        DrawModel(s_ribbonC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                    }
                    /* C3: barrera/guardarraya (0.75 m de alto) y lineas:
                     * cull propio a 600 m — sub-pixel mas alla, y el W-beam
                     * extruido triplica los tris del quad viejo */
                    if (d2 < 600.0f * 600.0f) {
                        if (s_railsC[slot].meshCount > 0) {
                            s_railsC[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].color = amb;
                            DrawModel(s_railsC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                        }
                        if (s_secRailsC[slot].meshCount > 0) {
                            s_secRailsC[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].color = amb;
                            DrawModel(s_secRailsC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                        }
                    }
                    if (s_bldsC[slot].meshCount > 0) {
                        s_bldsC[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].color = amb;
                        DrawModel(s_bldsC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                    }
                    if (s_curbsC[slot].meshCount > 0) {
                        s_curbsC[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].color = amb;
                        DrawModel(s_curbsC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                    }
                    if (s_signsC[slot].meshCount > 0) {
                        /* B7: las placas son retroreflectivas (Hoja clase 1):
                         * de noche devuelven la luz de los faros, no siguen
                         * el ambient oscuro al 100% */
                        float snf = 0.0f;
                        JaponSkyPalette(s_timeOfDay, NULL, NULL, &snf);
                        Color sv = amb;
                        if (snf > 0.35f) {
                            float sk = (snf - 0.35f) / 0.65f * 0.55f;
                            sv.r = (unsigned char)(amb.r +
                                   (215.0f - amb.r) * sk);
                            sv.g = (unsigned char)(amb.g +
                                   (214.0f - amb.g) * sk);
                            sv.b = (unsigned char)(amb.b +
                                   (210.0f - amb.b) * sk);
                        }
                        s_signsC[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].color = sv;
                        DrawModel(s_signsC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                    }
                    if (s_furnC[slot].meshCount > 0) {
                        s_furnC[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].color = amb;
                        DrawModel(s_furnC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                    }
                    if (s_earthC[slot].meshCount > 0) {
                        s_earthC[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].color = amb;
                        DrawModel(s_earthC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                    }
                    if (s_chevC[slot].meshCount > 0) {
                        Color cv = amb;
                        if (cv.r < 130) cv.r = 130;
                        if (cv.g < 130) cv.g = 130;
                        if (cv.b < 130) cv.b = 130;
                        s_chevC[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].color = cv;
                        DrawModel(s_chevC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                    }
                    if (s_hairC[slot].meshCount > 0) {
                        Color hv = amb;
                        if (hv.r < 120) hv.r = 120;
                        if (hv.g < 120) hv.g = 120;
                        if (hv.b < 120) hv.b = 120;
                        s_hairC[slot].materials[0].maps[MATERIAL_MAP_DIFFUSE].color = hv;
                        DrawModel(s_hairC[slot], (Vector3) { 0.0f, 0.0f, 0.0f }, 1.0f, WHITE);
                    }
                }
            }
        }
    }
    for (int slot = 0; slot < JPN_SLOT_N; slot++) {
        if (!s_chunkBuilt[slot] && !s_chunkMidBuilt[slot] && !s_chunkFarBuilt[slot]) continue;
        int ci = slot % JPN_CHUNK_N;
        int cj = slot / JPN_CHUNK_N;
        float ccx = JPN_WIN_X0 + ((float)ci + 0.5f) * JPN_CHUNK_SIZE;
        float ccz = JPN_WIN_Z0 + ((float)cj + 0.5f) * JPN_CHUNK_SIZE;
        float dx = ccx - s_listener.x, dz = ccz - s_listener.z;
        if (dx * dx + dz * dz > (s_drawDist + JPN_CHUNK_SIZE * 2.0f) *
            (s_drawDist + JPN_CHUNK_SIZE * 2.0f)) {
            UnloadChunk(slot);
        }
    }
    /* M7: trafico NPC */
    if (TrafficRunning() && s_trafficMeshMade) {
        for (int i = 0; i < JPN_TRAFFIC_N; i++) {
            float dx = s_traffic[i].pos.x - s_listener.x;
            float dz = s_traffic[i].pos.z - s_listener.z;
            if (dx * dx + dz * dz > JPN_TRAFFIC_RECYCLE * JPN_TRAFFIC_RECYCLE) continue;
            Matrix tr = MatrixMultiply(MatrixRotateY(s_traffic[i].yaw),
                                       MatrixTranslate(s_traffic[i].pos.x,
                                                       s_traffic[i].pos.y,
                                                       s_traffic[i].pos.z));
            Model *m = &s_trafficModel[s_traffic[i].variant];
            m->materials[0].maps[MATERIAL_MAP_DIFFUSE].color = amb;
            DrawMesh(m->meshes[0], m->materials[0], tr);
        }
    }
    /* C5: luces de los coches del trafico de noche (trasera roja, delantera
     * blanca calida); la trasera siempre visible como luz de posicion tenue.
     * B7 (M10xM12): con lluvia intensa de dia tambien se encienden */
    if (TrafficRunning()) {
        bool nightLights = nightF > 0.35f || s_rainLevel > 0.55f;
        int pools = 0;
        if (nightLights) {
            for (int i = 0; i < JPN_TRAFFIC_N; i++) {
                if (s_traffic[i].parked) continue; /* B7: aparcado sin luces */
                float dx = s_traffic[i].pos.x - s_listener.x;
                float dz = s_traffic[i].pos.z - s_listener.z;
                if (dx * dx + dz * dz > JPN_TRAFFIC_RECYCLE * JPN_TRAFFIC_RECYCLE)
                    continue;
                float sy = sinf(s_traffic[i].yaw), cy = cosf(s_traffic[i].yaw);
                float rx = sy * 2.02f, rz = cy * 2.02f;
                float fx = -rx, fz = -rz;
                /* B7: luz de freno al decelerar (curva) */
                bool braking = s_traffic[i].spd < s_traffic[i].base - 1.5f;
                float rsz = braking ? 0.19f : 0.14f;
                Color rcol = braking ? (Color) { 255, 66, 40, 255 }
                                     : (Color) { 255, 34, 26, 255 };
                Vector3 pr = { s_traffic[i].pos.x + rx, s_traffic[i].pos.y + 0.10f,
                               s_traffic[i].pos.z + rz };
                Vector3 pf = { s_traffic[i].pos.x + fx, s_traffic[i].pos.y + 0.10f,
                               s_traffic[i].pos.z + fz };
                rlPushMatrix();
                rlTranslatef(pr.x, pr.y, pr.z);
                rlRotatef(s_traffic[i].yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
                DrawCube((Vector3) { 0.60f, 0.0f, 0.0f }, rsz, 0.08f, 0.03f, rcol);
                DrawCube((Vector3) { -0.60f, 0.0f, 0.0f }, rsz, 0.08f, 0.03f, rcol);
                rlPopMatrix();
                if (!s_traffic[i].parked) {
                    rlPushMatrix();
                    rlTranslatef(pf.x, pf.y, pf.z);
                    rlRotatef(s_traffic[i].yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
                    DrawCube((Vector3) { 0.58f, 0.0f, 0.0f }, 0.13f, 0.07f, 0.03f,
                             (Color) { 255, 244, 200, 255 });
                    DrawCube((Vector3) { -0.58f, 0.0f, 0.0f }, 0.13f, 0.07f, 0.03f,
                             (Color) { 255, 244, 200, 255 });
                    rlPopMatrix();
                }
                /* B8/#30: cono de luz solo para el trafico CERCANO, tope 4
                 * quads por frame (presupuesto Celeron) */
                float tdx = s_traffic[i].pos.x - s_listener.x;
                float tdz = s_traffic[i].pos.z - s_listener.z;
                if (!s_traffic[i].parked &&
                    tdx * tdx + tdz * tdz < 70.0f * 70.0f && pools < 4) {
                    pools++;
                    rlPushMatrix();
                    rlTranslatef(s_traffic[i].pos.x, s_traffic[i].pos.y,
                                 s_traffic[i].pos.z);
                    rlRotatef(s_traffic[i].yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
                    DrawPlane((Vector3) { 0.0f, -0.42f, -8.5f },
                              (Vector2) { 5.2f, 13.0f },
                              (Color) { 255, 232, 176,
                                        (unsigned char)(74.0f * nightF + 18.0f) });
                    rlPopMatrix();
                }
            }
        }
    }
    /* C2: rivales IA */
    if (s_rivalOn && s_rivalMeshMade) {
        bool rivalNight = nightF > 0.35f;
        for (int i = 0; i < JPN_RIVAL_N; i++) {
            float dx = s_rivalCar[i].position.x - s_listener.x;
            float dz = s_rivalCar[i].position.z - s_listener.z;
            if (dx * dx + dz * dz > effDist * effDist) continue;
            Matrix tr = MatrixMultiply(MatrixRotateY(s_rivalCar[i].yaw),
                                       MatrixTranslate(s_rivalCar[i].position.x,
                                                       s_rivalCar[i].position.y,
                                                       s_rivalCar[i].position.z));
            Model *m = &s_rivalModel[i % JPN_RIVAL_N];
            m->materials[0].maps[MATERIAL_MAP_DIFFUSE].color = amb;
            DrawMesh(m->meshes[0], m->materials[0], tr);
            /* C5: luces nocturnas de los rivales (trasera roja + frontal
             * blanca calida, igual que el trafico) */
            if (rivalNight) {
                float sy = sinf(s_rivalCar[i].yaw), cyw = cosf(s_rivalCar[i].yaw);
                float rx = sy * 2.02f, rz = cyw * 2.02f;
                Vector3 pr = { s_rivalCar[i].position.x + rx,
                               s_rivalCar[i].position.y + 0.10f,
                               s_rivalCar[i].position.z + rz };
                Vector3 pf = { s_rivalCar[i].position.x - rx,
                               s_rivalCar[i].position.y + 0.10f,
                               s_rivalCar[i].position.z - rz };
                /* B8/#30: freno percibido (rojo vivo al frenar, blanco en
                 * reversa, rojo de posicion el resto de la noche) */
                bool rb = s_rivalBrake[i] > 0.2f;
                float rtS = rb ? 1.35f : 1.0f;
                rlPushMatrix();
                rlTranslatef(pr.x, pr.y, pr.z);
                rlRotatef(s_rivalCar[i].yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
                Color rt = s_rivalCar[i].reversing
                           ? (Color) { 255, 250, 235, 255 }
                           : (rb ? (Color) { 255, 64, 44, 255 }
                                 : (Color) { 255, 34, 26, 255 });
                DrawCube((Vector3) { 0.60f, 0.0f, 0.0f }, 0.14f * rtS,
                         0.08f * rtS, 0.03f, rt);
                DrawCube((Vector3) { -0.60f, 0.0f, 0.0f }, 0.14f * rtS,
                         0.08f * rtS, 0.03f, rt);
                rlPopMatrix();
                rlPushMatrix();
                rlTranslatef(pf.x, pf.y, pf.z);
                rlRotatef(s_rivalCar[i].yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
                DrawCube((Vector3) { 0.58f, 0.0f, 0.0f }, 0.13f, 0.07f, 0.03f,
                         (Color) { 255, 244, 200, 255 });
                DrawCube((Vector3) { -0.58f, 0.0f, 0.0f }, 0.13f, 0.07f, 0.03f,
                         (Color) { 255, 244, 200, 255 });
                rlPopMatrix();
                /* B8/#30: cono de luz del faro del rival (1 quad, solo
                 * de noche y a menos de 90 m del oyente) */
                float rdx = s_rivalCar[i].position.x - s_listener.x;
                float rdz = s_rivalCar[i].position.z - s_listener.z;
                if (rdx * rdx + rdz * rdz < 90.0f * 90.0f) {
                    rlPushMatrix();
                    rlTranslatef(s_rivalCar[i].position.x,
                                 s_rivalCar[i].position.y,
                                 s_rivalCar[i].position.z);
                    rlRotatef(s_rivalCar[i].yaw * RAD2DEG, 0.0f, 1.0f, 0.0f);
                    DrawPlane((Vector3) { 0.0f, -0.42f, -8.5f },
                              (Vector2) { 5.2f, 13.0f },
                              (Color) { 255, 232, 176,
                                        (unsigned char)(74.0f * nightF + 18.0f) });
                    rlPopMatrix();
                }
            }
        }
    }
    /* C6: marcas de neumatico y polvo */
    EffectsDraw();
    /* J4: puertas del sprint */
    SprintGateDraw();
    /* M10: lamparas de los semaforos (dinamicas) */
    SignalDraw();
    /* M10: farolas encendidas de noche */
    LampGlowDraw();
    /* B7: reflectantes de linea central de noche */
    StudsDraw();
    RailsReflectDraw();
    DelinReflectDraw();
    PuddleGlowDraw();
    SprayDraw();
    /* M12: lluvia */
    RainTick(GetFrameTime());
    RainDraw();
    s_perfDrawMs += PerfMsSince(tDraw) - (s_perfBuildMs - buildAtStart);
}

const char *JaponPerfLine(void)
{
    snprintf(s_perfBuf, sizeof(s_perfBuf),
             "japon: hm %.2f ms | build %.1f ms | tiles %.1f ms | draw %.2f ms",
             s_perfHmMs, s_perfBuildMs, s_perfTilesMs, s_perfDrawMs);
    s_perfHmMs = 0.0;
    s_perfBuildMs = 0.0;
    s_perfTilesMs = 0.0;
    s_perfDrawMs = 0.0;
    return s_perfBuf;
}

void JaponUnload(void)
{
    for (int slot = 0; slot < JPN_SLOT_N; slot++) {
        UnloadChunk(slot);
    }
    if (s_trafficMeshMade) {
        for (int v = 0; v < JPN_TRAFFIC_VARIANTS; v++) {
            UnloadModel(s_trafficModel[v]);
        }
        s_trafficMeshMade = false;
        s_trafficOn = false;
    }
    if (s_rivalMeshMade) {
        for (int v = 0; v < JPN_RIVAL_N; v++) {
            UnloadModel(s_rivalModel[v]);
        }
        s_rivalMeshMade = false;
        s_rivalOn = false;
    }
    if (s_tree3dLoaded) {
        for (int i = 0; i < JPN_TREE3D_MODELS; i++) UnloadModel(s_tree3d[i]);
        s_tree3dLoaded = false;
        s_tree3dTotal = 0;
        memset(s_tree3dN, 0, sizeof(s_tree3dN));
    }
    free(s_urban);
    s_urban = NULL;
    s_urbanN = 0;
    if (s_groundTexLoaded) {
        UnloadTexture(s_groundTex);
        s_groundTexLoaded = false;
    }
    if (s_groundTownLoaded) {
        UnloadTexture(s_groundTownTex);
        s_groundTownLoaded = false;
    }
    if (s_roadTexLoaded) {
        UnloadTexture(s_roadTex);
        s_roadTexLoaded = false;
    }
    if (s_wallTexLoaded) {
        UnloadTexture(s_wallTex);
        s_wallTexLoaded = false;
    }
    if (s_bldTexLoaded) {
        UnloadTexture(s_bldTex);
        s_bldTexLoaded = false;
    }
    if (s_vegTexLoaded) {
        UnloadTexture(s_vegTex);
        s_vegTexLoaded = false;
    }
    if (s_treeTexLoaded) {
        UnloadTexture(s_treeTex);
        s_treeTexLoaded = false;
    }
    if (s_signTexLoaded) {
        UnloadTexture(s_signTex);
        s_signTexLoaded = false;
    }
    if (s_cutoutLoaded) {
        UnloadShader(s_cutout);
        s_cutoutLoaded = false;
    }
    JaponDataUnload();
}

float JaponHeightAt(float x, float z)
{
    double t0 = GetTime();
    /* criterio (b) C3: el lecho fisico es la superficie disenada de la
     * via (routeY + peralte + lift = el asfalto renderizado) dentro del
     * corredor; fuera, el campo raw */
    float h = JapGroundY(x, z);
    s_perfHmMs += PerfMsSince(t0);
    return h;
}

void JaponSlopeAt(float x, float z, float *sX, float *sZ)
{
    *sX = 0.0f;
    *sZ = 0.0f;
    if (!s_dataLoaded) return;
    float e = 0.6f;
    float hx1 = JapGroundY(x + e, z);
    float hx0 = JapGroundY(x - e, z);
    float hz1 = JapGroundY(x, z + e);
    float hz0 = JapGroundY(x, z - e);
    *sX = (hx1 - hx0) / (2.0f * e);
    *sZ = (hz1 - hz0) / (2.0f * e);
}

bool JaponOnRoad(float x, float z)
{
    if (!s_dataLoaded) return false;
    RoadHit hit;
    RoadQuery(x, z, &hit);
    if (hit.idx < 0) return false;
    float h = hit.lateral >= 0.0f ? RouteHalfIdx(hit.idx, 1)
                                  : RouteHalfIdx(hit.idx, -1);
    return hit.dist < h + 0.2f;
}

static bool SecWallHit(float x, float z, Vector2 *normal, float *pen)
{
    if (!s_secN || !s_secHashItems) return false;
    int cx = (int)((x - JPN_WIN_X0) / JPN_HASH_CELL);
    int cz = (int)((z - JPN_WIN_Z0) / JPN_HASH_CELL);
    int best = -1;
    float bestD2 = 1e18f;
    for (int nz = cz - 1; nz <= cz + 1; nz++) {
        for (int nx = cx - 1; nx <= cx + 1; nx++) {
            if (nx < 0 || nz < 0 || nx >= JPN_HASH_DIM || nz >= JPN_HASH_DIM) continue;
            int cell = nz * JPN_HASH_DIM + nx;
            for (int k = s_secHashStart[cell]; k < s_secHashStart[cell + 1]; k++) {
                int i = s_secHashItems[k];
                float dx = s_secP[i].x - x;
                float dz = s_secP[i].y - z;
                float d2 = dx * dx + dz * dz;
                if (d2 < bestD2) {
                    bestD2 = d2;
                    best = i;
                }
            }
        }
    }
    if (best < 0) return false;
    int bi = -1;
    float bLat = 0.0f, bD2 = bestD2;
    int lo = 0, hi = s_secRoadN - 1, road = 0;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (s_secRoadStart[mid + 1] <= best) lo = mid + 1;
        else {
            road = mid;
            hi = mid - 1;
        }
    }
    int rs = s_secRoadStart[road], re = s_secRoadStart[road + 1];
    for (int s = (best > rs ? best - 1 : rs); s <= best && s < re - 1; s++) {
        float ax = s_secP[s].x, az = s_secP[s].y;
        float bx = s_secP[s + 1].x, bz = s_secP[s + 1].y;
        float ex = bx - ax, ez = bz - az;
        float len2 = ex * ex + ez * ez;
        if (len2 < 1e-9f) continue;
        float t = ((x - ax) * ex + (z - az) * ez) / len2;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        float px = ax + ex * t;
        float pz = az + ez * t;
        float dx = x - px, dz = z - pz;
        float d2 = dx * dx + dz * dz;
        if (d2 < bD2) {
            bD2 = d2;
            bi = s;
            float cross = ex * (z - az) - ez * (x - ax);
            bLat = sqrtf(d2) * ((cross > 0.0f) ? 1.0f : -1.0f);
        }
    }
    if (bi < 0) {
        bi = (best > rs) ? best - 1 : rs;
        float ax = s_secP[bi].x, az = s_secP[bi].y;
        float ex = s_secP[bi + 1].x - ax, ez = s_secP[bi + 1].y - az;
        float cross = ex * (z - az) - ez * (x - ax);
        bLat = sqrtf(bestD2) * ((cross > 0.0f) ? 1.0f : -1.0f);
        bD2 = bestD2;
    }
    float limit = s_secHalf[road] + JPN_WALL_MARGIN;
    if (bD2 > (limit + 30.0f) * (limit + 30.0f)) return false;
    float absLat = fabsf(bLat);
    if (absLat < limit) return false;
    unsigned char bit = (bLat > 0.0f) ? 2 : 1;
    /* M2: mismo criterio que la visual (bit en bi y bi+1, ver SecRailChunk):
     * sin esto hay muro fantasma de medio segmento al acabar la valla */
    if (!(s_secMask[bi] & bit) ||
        !(bi + 1 < s_secRoadStart[road + 1] && (s_secMask[bi + 1] & bit)))
        return false;
    float ax = s_secP[bi].x, az = s_secP[bi].y;
    float bx = s_secP[bi + 1].x, bz = s_secP[bi + 1].y;
    float tx = bx - ax, tz = bz - az;
    float len = sqrtf(tx * tx + tz * tz);
    if (len < 1e-6f) return false;
    tx /= len;
    tz /= len;
    float sgn = (bLat > 0.0f) ? 1.0f : -1.0f;
    normal->x = -tz * -sgn;
    normal->y = tx * -sgn;
    *pen = absLat - limit;
    return true;
}

bool JaponWallHit(Vector3 pos, float radius, Vector2 *normal, float *pen)
{
    if (!s_dataLoaded || radius <= 0.05f) return false;
    float pdx = pos.x - JPN_PLAZA_X;
    float pdz = pos.z - JPN_PLAZA_Z;
    float pd2 = pdx * pdx + pdz * pdz;
    float ringR = JPN_PLAZA_R - radius;
    if (pd2 > ringR * ringR && pd2 < (ringR + radius + 2.0f) * (ringR + radius + 2.0f)) {
        float pd = sqrtf(pd2);
        float ux = pdx / pd, uz = pdz / pd;
        float dot = ux * JPN_PLAZA_GX + uz * JPN_PLAZA_GZ;
        if (dot < JPN_PLAZA_COS_GATE && fabsf(pos.y - s_plazaY) < 25.0f) {
            normal->x = -ux;
            normal->y = -uz;
            float p = pd - ringR;
            *pen = (p > 0.0f) ? p : 0.0f;
            return true;
        }
    }
    RoadHit hit;
    RoadQuery(pos.x, pos.z, &hit);
    if (hit.idx >= 0 && hit.dist <= JPN_WALL_LIMIT + 30.0f) {
        int i = hit.idx;
        int side = (hit.lateral >= 0.0f) ? 2 : 1;
        float wallHalf = hit.lateral >= 0.0f ? RouteHalfIdx(i, 1)
                                             : RouteHalfIdx(i, -1);
        float limit = wallHalf + JPN_WALL_MARGIN;
        /* M2: la valla VISUAL exige bit en i e i+1 (BuildRibbonChunk);
         * la colision con "o" dejaba medio segmento de MURO FANTASMA en el
         * extremo de cada tramo de valla. Colision == visual: ambos bits. */
        if ((s_routeWall[i] & (unsigned char)side) &&
            (i + 1 < s_routeN && (s_routeWall[i + 1] & (unsigned char)side)) &&
            fabsf(hit.lateral) >= limit) {
            float ax = s_routeP[i].x, az = s_routeP[i].y;
            float bx = s_routeP[i + 1 < s_routeN ? i + 1 : i].x;
            float bz = s_routeP[i + 1 < s_routeN ? i + 1 : i].y;
            float tx = bx - ax, tz = bz - az;
            float len = sqrtf(tx * tx + tz * tz);
            if (len > 1e-6f) {
                tx /= len;
                tz /= len;
                float sgn = (hit.lateral > 0.0f) ? 1.0f : -1.0f;
                normal->x = -tz * -sgn;
                normal->y = tx * -sgn;
                *pen = fabsf(hit.lateral) - limit;
                return true;
            }
        }
    }
    Vector2 tn;
    float tp;
    if (TrafficCollide(pos.x, pos.z, radius, &tn, &tp)) {
        normal->x = tn.x;
        normal->y = tn.y;
        *pen = tp;
        return true;
    }
    if (RivalCollide(pos.x, pos.z, radius, &tn, &tp)) {
        normal->x = tn.x;
        normal->y = tn.y;
        *pen = tp;
        return true;
    }
    return SecWallHit(pos.x, pos.z, normal, pen);
}

Vector3 JaponRespawnNearest(float x, float z, float *yawOut)
{
    Vector3 out = s_start;
    if (yawOut) *yawOut = s_startYaw;
    if (!s_dataLoaded || s_routeN < 2) return out;
    RoadHit hit;
    RoadQuery(x, z, &hit);
    if (hit.idx < 0) return out;
    int i = hit.idx;
    out.x = s_routeP[i].x;
    out.z = s_routeP[i].y;
    out.y = JapGroundY(out.x, out.z) + 0.5f;
    if (yawOut) {
        int a = i > 0 ? i - 1 : i;
        int b = i < s_routeN - 1 ? i + 1 : i;
        *yawOut = atan2f(s_routeP[b].x - s_routeP[a].x,
                         s_routeP[b].y - s_routeP[a].y);
    }
    return out;
}

int JaponRouteCount(void)
{
    return (s_routeP && s_dataLoaded) ? s_routeN : 0;
}

float JaponRouteLength(void)
{
    return (s_routeS && s_dataLoaded && s_routeN > 1) ? s_routeS[s_routeN - 1]
                                                      : 0.0f;
}

Vector3 JaponRoutePoint(int i)
{
    Vector3 out = { 0.0f, 0.0f, 0.0f };
    if (!s_dataLoaded || i < 0 || i >= s_routeN) return out;
    out.x = s_routeP[i].x;
    out.z = s_routeP[i].y;
    out.y = JapGroundY(out.x, out.z);
    return out;
}

unsigned char JaponRouteWall(int i)
{
    if (!s_dataLoaded || i < 0 || i >= s_routeN) return 0;
    return s_routeWall[i];
}

void JaponRouteHalves(int i, float *hlOut, float *hrOut)
{
    if (hlOut) *hlOut = 0.0f;
    if (hrOut) *hrOut = 0.0f;
    if (!s_dataLoaded || i < 0 || i >= s_routeN) return;
    if (hlOut) *hlOut = s_routeHalfL[i];
    if (hrOut) *hrOut = s_routeHalfR[i];
}

void JaponSetSectionFrac(float frac)
{
    s_sectionFrac = frac;
}

Vector3 JaponStartPos(void)
{
    return s_start;
}

float JaponStartYaw(void)
{
    return s_startYaw;
}

float JaponProgressAt(float x, float z, float *distOut)
{
    if (!s_dataLoaded || s_routeN < 2) {
        if (distOut) *distOut = 1000.0f;
        return 0.0f;
    }
    RoadHit hit;
    RoadQuery(x, z, &hit);
    if (hit.idx < 0) {
        if (distOut) *distOut = 1000.0f;
        s_progressHint = 0.0f;
        return 0.0f;
    }
    if (distOut) *distOut = hit.dist;
    if (hit.dist > 2500.0f) {
        s_progressHint = 0.0f;
        return 0.0f;
    }
    s_progressHint = hit.along / (s_routeLen > 0.0f ? s_routeLen : 1.0f);
    return s_progressHint;
}

void JaponProgressReset(void)
{
    s_progressHint = 0.0f;
}

float JaponRoadLength(void)
{
    return s_routeLen;
}

int JaponSignCount(void)
{
    return s_signN;
}

int JaponTriangleCount(void)
{
    int tris = 0;
    for (int slot = 0; slot < JPN_SLOT_N; slot++) {
        Model *lists[4] = { &s_chunks[slot], &s_chunksMid[slot],
                            &s_chunksFar[slot], &s_decor[slot] };
        for (int k = 0; k < 4; k++) {
            for (int m = 0; m < lists[k]->meshCount; m++) {
                tris += lists[k]->meshes[m].triangleCount;
            }
        }
        if (s_extrasBuilt[slot]) {
            Model *ex[9] = { &s_ribbonC[slot], &s_railsC[slot], &s_secRailsC[slot],
                             &s_bldsC[slot], &s_curbsC[slot], &s_signsC[slot],
                             &s_earthC[slot], &s_chevC[slot], &s_hairC[slot] };
            for (int k = 0; k < 9; k++) {
                for (int m = 0; m < ex[k]->meshCount; m++) {
                    tris += ex[k]->meshes[m].triangleCount;
                }
            }
        }
    }
    return tris;
}

/* ---- QA criterio (b) C3/C1: walktest terreno-vs-calzada ---- */

/* Altura Y de la malla de terreno RENDERIZADA en (x,z) para un paso de
 * rejilla dado, replicando la triangulacion de BuildChunk (diagonal
 * v1-v2: triangulos (v0,v2,v1) y (v1,v2,v3)). raw=true replica el
 * lod0-fine (vertices cada 4 m con JapHeightRaw + JapTerrainClamp); si no,
 * los vertices son JapHeightBase cada 'step' metros, y delta=true suma
 * JapRoadDelta por vertice (lod1/lod2). */
static float WalkCornerY(float px, float pz, bool raw, bool delta,
                         float margin, float pad)
{
    float y;
    if (raw) y = JapHeightRaw(px, pz);
    else {
        y = JapHeightBase(px, pz);
        if (delta) y += JapRoadDelta(px, pz);
    }
    return JapTerrainClamp(px, pz, y, margin, pad);
}

static float WalkTerrainHeight(float x, float z, float step, bool raw,
                               bool delta, float margin, float pad)
{
    float u = (x - JPN_WIN_X0) / step;
    float w = (z - JPN_WIN_Z0) / step;
    int ix = (int)floorf(u), iz = (int)floorf(w);
    float tx = u - (float)ix, tz = w - (float)iz;
    float x0 = JPN_WIN_X0 + (float)ix * step, z0 = JPN_WIN_Z0 + (float)iz * step;
    float x1 = x0 + step, z1 = z0 + step;
    float y00 = WalkCornerY(x0, z0, raw, delta, margin, pad);
    float y10 = WalkCornerY(x1, z0, raw, delta, margin, pad);
    float y01 = WalkCornerY(x0, z1, raw, delta, margin, pad);
    float y11 = WalkCornerY(x1, z1, raw, delta, margin, pad);
    if (tx + tz <= 1.0f)
        return y00 + (y10 - y00) * tx + (y01 - y00) * tz;
    return y11 + (y01 - y11) * (1.0f - tx) + (y10 - y11) * (1.0f - tz);
}

static int s_walkFailsByLod[4];
static float s_walkWorstByLod[4];
static bool s_walkDbg;
/* histograma de violaciones por distancia al borde de la calzada
 * (<0.75 = franja del guardarraya) y por magnitud de penetracion */
static int s_walkEdgeBucket[4][4];
static int s_walkMagBucket[4][4];

/* desglose del peor caso por lod (diagnostico JPN_WALKTEST_DEBUG) */
typedef struct WalkWorstInfo {
    float x, z, t, clear, meshY, roadY;
    int idx, lod;
} WalkWorstInfo;
static WalkWorstInfo s_walkWorstInfo[4];

static int WalkSweep(float px, float pz, float nx, float nz, float half,
                     int idx, int *fails, float *worst, int *worstLod)
{
    int local = 0;
    for (float t = -half; t <= half; t += 0.25f) {
        float sx = px + nx * t;
        float sz = pz + nz * t;
        float roadY = JapRoadSurfMax(sx, sz);
        /* li 0 = lod0-fine (4 m, el que renderiza junto a la ruta);
         * 1 = lod0 normal (8 m); 2 = lod1 (16 m, +delta); 3 = lod2
         * (32 m, +delta). worstLod: -1 = fine, 0/1/2 = lod0/1/2 */
        static const float steps[4] = { 4.0f, 8.0f, 16.0f, 32.0f };
        static const bool raws[4] = { true, false, false, false };
        static const bool deltas[4] = { false, false, true, true };
        /* mismos margen/pad que BuildChunk: lod fino y lod0 usan margen
         * 2.2*paso + 1 (esquinas bilineales de celdas adyacentes quedan a
         * hasta ~19 m: el margen 1.5*paso+1 las dejaba sin saturar y una
         * esquina cruda pinchaba la calzada en solapes de horquilla);
         * pad > error de interpolacion del bound (kinks de routeY ~
         * Dpaso/2) + amplitud del ruido (0.047) + error asfalto (0.047) */
        static const float margins[4] = { 7.0f, 22.0f, 25.0f, 49.0f };
        static const float pads[4] = { 0.35f, 1.30f, 1.35f, 1.50f };
        for (int li = 0; li < 4; li++) {
            float ty = WalkTerrainHeight(sx, sz, steps[li], raws[li],
                                         deltas[li], margins[li], pads[li]);
            float clear = roadY - ty;
            if (clear < *worst) {
                *worst = clear;
                *worstLod = (li == 0) ? -1 : (li - 1);
            }
            if (clear < s_walkWorstByLod[li]) {
                s_walkWorstByLod[li] = clear;
                if (s_walkDbg) {
                    WalkWorstInfo *w = &s_walkWorstInfo[li];
                    w->x = sx; w->z = sz; w->t = t; w->clear = clear;
                    w->meshY = ty; w->roadY = roadY;
                    w->idx = idx; w->lod = (li == 0) ? -1 : (li - 1);
                }
            }
            if (clear < 0.0f) {
                local++;
                (*fails)++;
                s_walkFailsByLod[li]++;
                float dEdge = half - fabsf(t);
                int bk = (dEdge < 0.75f) ? 0 : (dEdge < 1.5f) ? 1
                       : (dEdge < 3.0f) ? 2 : 3;
                s_walkEdgeBucket[li][bk]++;
                float pen = -clear;
                int mk = (pen < 0.01f) ? 0 : (pen < 0.05f) ? 1
                       : (pen < 0.20f) ? 2 : 3;
                s_walkMagBucket[li][mk]++;
            }
        }
    }
    return local;
}

/* Criterio (b) de C3 (orden BRAVO 2026-12-09): cero mallas de terreno
 * atravesando la calzada. Recorre la ruta principal comparando la
 * superficie EXACTA del asfalto renderizado (JapRoadSurf: ribbon
 * subdividido anclado a la superficie disenada) contra las mallas de terreno
 * renderizables (lod0-fine 4 m = el campo compartido, lod0 8 m,
 * lod1 16 m, lod2 32 m). Las vias secundarias no tienen asfalto propio
 * (solo guardarraya W-beam sobre terreno): ahi la superficie rodable ES
 * la malla y el criterio no aplica. Devuelve el numero de muestras con
 * holgura < 0 (tolerancia 0); worstOut = peor holgura en m (negativa =
 * penetracion), worstLodOut = lod del peor caso (-1 = lod0-fine). */
int JaponWalktestCalzada(float *worstOut, int *worstLodOut)
{
    if (worstOut) *worstOut = 1e9f;
    if (worstLodOut) *worstLodOut = -1;
    if (!s_dataLoaded) return 0;
    int fails = 0;
    float worst = 1e9f;
    int worstLod = -1;
    s_walkDbg = getenv("JPN_WALKTEST_DEBUG") != NULL;
    memset(s_walkFailsByLod, 0, sizeof(s_walkFailsByLod));
    memset(s_walkWorstInfo, 0, sizeof(s_walkWorstInfo));
    for (int li = 0; li < 4; li++) {
        s_walkWorstByLod[li] = 1e9f;
        s_walkFailsByLod[li] = 0;
        for (int bk = 0; bk < 4; bk++) {
            s_walkEdgeBucket[li][bk] = 0;
            s_walkMagBucket[li][bk] = 0;
        }
    }

    for (int i = 0; i < s_routeN; i++) {
        float nx, nz;
        SideNormal(i, &nx, &nz);
        float hl = RouteHalfIdx(i, -1), hr = RouteHalfIdx(i, 1);
        WalkSweep(s_routeP[i].x, s_routeP[i].y, nx, nz, fminf(hl, hr),
                  i, &fails, &worst, &worstLod);
    }
    if (worstOut) *worstOut = worst;
    if (worstLodOut) *worstLodOut = worstLod;
    if (s_walkDbg) {
        /* verificacion del swap a superficie disenada: fidelidad de
         * routeY al campo raw en el eje y en el borde del corredor */
        float maxAx = 0.0f, maxEdge = 0.0f;
        int nAx = 0, nEdge = 0;
        for (int i = 0; i < s_routeN; i++) {
            float dAx = fabsf(s_routeY[i] -
                              JapHeightRaw(s_routeP[i].x, s_routeP[i].y));
            if (dAx > maxAx) maxAx = dAx;
            if (dAx > 0.3f) nAx++;
            float dnx, dnz;
            SideNormal(i, &dnx, &dnz);
            float dh = s_routeHalfL[i] > s_routeHalfR[i]
                ? s_routeHalfL[i] : s_routeHalfR[i];
            for (int sd = -1; sd <= 1; sd += 2) {
                float ex = s_routeP[i].x + dnx * (dh + 0.5f) * (float)sd;
                float ez = s_routeP[i].y + dnz * (dh + 0.5f) * (float)sd;
                RoadHit rh;
                RoadQuery(ex, ez, &rh);
                if (rh.idx < 0) continue;
                float dE = fabsf(JapRoadYHit(&rh) - JapHeightRaw(ex, ez));
                if (dE > maxEdge) maxEdge = dE;
                if (dE > 0.5f) nEdge++;
            }
        }
        fprintf(stderr,
                "[walktest-fidelidad] routeY-vs-raw eje: max=%.3f m "
                ">30cm=%d/%d | borde(+0.5m): max=%.3f m >50cm=%d/%d\n",
                maxAx, nAx, s_routeN, maxEdge, nEdge, 2 * s_routeN);
        if (s_bank) {
            float bmax = 0.0f, dmax = 0.0f, bsum = 0.0f;
            for (int i = 0; i < s_routeN; i++) {
                float ab = fabsf(s_bank[i]);
                if (ab > bmax) bmax = ab;
                bsum += ab;
                float lat = s_routeHalfL[i] > s_routeHalfR[i]
                    ? s_routeHalfL[i] : s_routeHalfR[i];
                float d = ab * lat;
                if (d > dmax) dmax = d;
            }
            fprintf(stderr,
                    "[peralte] |bank| max=%.3f medio=%.3f | delta de borde "
                    "max=%.3f m\n",
                    bmax, bsum / (float)s_routeN, dmax);
        }
        static const char *lodName[4] = {
            "lod0-fine (4 m)", "lod0 (8 m)", "lod1 (16 m)", "lod2 (32 m)"
        };
        for (int li = 0; li < 4; li++) {
            fprintf(stderr,
                    "[walktest-bordes] lod=%d: <0.75m=%d 0.75-1.5=%d "
                    "1.5-3=%d >3=%d | magnitud: <1cm=%d 1-5cm=%d "
                    "5-20cm=%d >20cm=%d\n",
                    li - 1, s_walkEdgeBucket[li][0], s_walkEdgeBucket[li][1],
                    s_walkEdgeBucket[li][2], s_walkEdgeBucket[li][3],
                    s_walkMagBucket[li][0], s_walkMagBucket[li][1],
                    s_walkMagBucket[li][2], s_walkMagBucket[li][3]);
        }
        for (int li = 0; li < 4; li++) {
            const WalkWorstInfo *w = &s_walkWorstInfo[li];
            fprintf(stderr,
                    "[walktest] %s: violaciones=%d peor=%.3f m | ruta idx=%d "
                    "(x=%.1f z=%.1f t=%.2f) meshY=%.2f roadY=%.2f\n",
                    lodName[li], s_walkFailsByLod[li], s_walkWorstByLod[li],
                    w->idx, w->x, w->z, w->t, w->meshY, w->roadY);
        }
        if (getenv("JPN_WALKTEST_DEBUG") &&
            strcmp(getenv("JPN_WALKTEST_DEBUG"), "2") == 0) {
            const WalkWorstInfo *w = &s_walkWorstInfo[0];
            float px = s_routeP[w->idx].x, pz = s_routeP[w->idx].y;
            float nx, nz;
            SideNormal(w->idx, &nx, &nz);
            fprintf(stderr, "[perfil] idx=%d t=%c%.2f\n", w->idx,
                    (w->t >= 0) ? '+' : '-', fabsf(w->t));
            for (float tt = -12.0f; tt <= 12.0f; tt += 0.5f) {
                float qx = px + nx * tt, qz = pz + nz * tt;
                float m4 = WalkTerrainHeight(qx, qz, 4.0f, true, false,
                                             7.0f, 0.35f);
                fprintf(stderr,
                        "[perfil] t=%+.1f raw=%.3f surf=%.3f "
                        "mesh4=%.3f dev=%+.3f\n",
                        tt, JapHeightRaw(qx, qz),
                        JapRoadSurf(qx, qz), m4, m4 - JapHeightRaw(qx, qz));
            }
        }
    }
    return fails;
}
