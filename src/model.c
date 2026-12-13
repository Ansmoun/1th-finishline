#define _POSIX_C_SOURCE 200809L

#include "model.h"
#include "bajo.h"
#include "interior.h"
#include "model_vd.h"
#include "paint.h"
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

/* B6: registro del array de slots para el contrato por carId (ALFA llama
 * con el indice; el array vive en main.c, aqui solo apuntamos). */
static ModelSlot *g_slots = NULL;

/* --- B6/#24/#25/#26: motor de mascaras por region ------------------------
 * Clasificacion determinista en carga. Fuente primaria: nombres de
 * material del JSON del GLB (los 14 coches usan body/carpaint, glass,
 * interior, wheel/tire/brake). La posicion del material en el JSON
 * coincide con el indice de raylib (LoadGLTF los recorre en orden); se
 * exige conteo igual para no colar el mapa en cargas VD. Fallbacks:
 * ruedas geometricas (ModelSplitWheels), alpha<200 = cristal, y el mesh
 * mas grande es siempre carroceria (sr_hr nombra "interior" al cuerpo). */

static int RegionOfName(const char *n)
{
    if (n == NULL || n[0] == '\0') return -1;
    /* E1/B1: las luces van primero ("brakelight" contiene "brake"). */
    if (strstr(n, "light") || strstr(n, "lamp") || strstr(n, "beam")
        || strstr(n, "fog"))
        return MODEL_REGION_LIGHTS;
    if (strstr(n, "glass") || strstr(n, "window") || strstr(n, "wind"))
        return MODEL_REGION_GLASS;
    if (strstr(n, "wheel") || strstr(n, "tire") || strstr(n, "brake"))
        return MODEL_REGION_WHEELS;
    if (strstr(n, "interior") || strstr(n, "seat") || strstr(n, "dash")
        || strstr(n, "cabin"))
        return MODEL_REGION_INTERIOR;
    /* QA admin: los submeshes _exterior (SX_exterior del BRZ) son trim con
     * arte propio (pilotos rojos, molduras): teñirlos con la pintura del
     * jugador mataba el rojo de los pilotos (rojo x azul = oscuro). Sin
     * tinte, igual que el interior. */
    if (strstr(n, "exterior"))
        return MODEL_REGION_INTERIOR;
    if (strstr(n, "body") || strstr(n, "carpaint") || strstr(n, "paint"))
        return MODEL_REGION_BODY;
    return -1;
}

/* Extrae los "name" de primer nivel del array "materials" del JSON del
 * GLB. Devuelve false si el archivo no es GLB legible o hay > maxNames. */
static bool GlbMaterialNames(const char *path, char names[][32], int maxNames,
                             int *outCount)
{
    *outCount = 0;
    FILE *f = fopen(path, "rb");
    if (f == NULL) return false;
    unsigned char hdr[20];
    if (fread(hdr, 1, 20, f) != 20 || hdr[0] != 'g' || hdr[1] != 'l'
        || hdr[2] != 'T' || hdr[3] != 'F') {
        fclose(f);
        return false;
    }
    unsigned int jsonLen = (unsigned int)hdr[12]
                         | ((unsigned int)hdr[13] << 8)
                         | ((unsigned int)hdr[14] << 16)
                         | ((unsigned int)hdr[15] << 24);
    if (jsonLen == 0 || jsonLen > 8u * 1024u * 1024u) {
        fclose(f);
        return false;
    }
    char *js = (char *)malloc((size_t)jsonLen + 1);
    if (js == NULL) {
        fclose(f);
        return false;
    }
    bool ok = fread(js, 1, jsonLen, f) == jsonLen;
    fclose(f);
    if (!ok) {
        free(js);
        return false;
    }
    js[jsonLen] = '\0';
    const char *p = strstr(js, "\"materials\"");
    if (p == NULL) {
        free(js);
        return false;
    }
    const char *arr = strchr(p, '[');
    if (arr == NULL) {
        free(js);
        return false;
    }
    int count = 0;
    const char *c = arr;
    while (*c != '\0' && count <= maxNames) {
        if (*c == ']') break;
        if (*c != '{') {
            c++;
            continue;
        }
        const char *e = c + 1;
        int d2 = 1;
        while (*e != '\0' && d2 > 0) {
            if (*e == '{') d2++;
            else if (*e == '}') d2--;
            e++;
        }
        const char *nm = NULL;
        for (const char *s = c; s + 6 < e; s++) {
            if (strncmp(s, "\"name\"", 6) == 0) {
                nm = s + 6;
                break;
            }
        }
        if (nm != NULL) {
            while (*nm && *nm != ':' && nm < e) nm++;
            if (*nm == ':') nm++;
            while (*nm && (*nm == ' ' || *nm == '\t') && nm < e) nm++;
            if (*nm == '"' && count < maxNames) {
                nm++;
                int k = 0;
                while (*nm && *nm != '"' && nm < e && k < 31)
                    names[count][k++] = *nm++;
                names[count][k] = '\0';
                count++;
            }
        }
        c = e;
    }
    free(js);
    if (count > maxNames) return false;
    *outCount = count;
    return count > 0;
}

static void ClassifyRegions(ModelSlot *slot, const char *glbPath)
{
    Model *m = &slot->model;
    if (slot->meshRegion != NULL) {
        MemFree(slot->meshRegion);
        slot->meshRegion = NULL;
    }
    slot->meshRegionCount = 0;
    if (m->meshCount <= 0) return;
    slot->meshRegion = (unsigned char *)MemAlloc((size_t)m->meshCount);
    slot->meshRegionCount = m->meshCount;
    for (int i = 0; i < m->meshCount; i++) slot->meshRegion[i] = MODEL_REGION_BODY;

    if (slot->wheelMask != NULL) {
        for (int i = 0; i < m->meshCount && i < slot->wheelMaskCount; i++)
            if (slot->wheelMask[i]) slot->meshRegion[i] = MODEL_REGION_WHEELS;
    }

    /* E1: sr_N1/sr_S1 traen 22 materiales; con 16 el mapping de nombres
     * fallaba entero y su cristal ("*_window") quedaba como BODY. */
    char names[32][32];
    int nm = 0;
    /* raylib agrega 1 material default tras los del JSON (aqui mats=7 con 6
     * nombres): aceptamos nm == materialCount o nm+1 == materialCount y
     * mapeamos por orden; el sobrante queda como BODY. */
    if (GlbMaterialNames(glbPath, names, 32, &nm)
        && (nm == m->materialCount || nm + 1 == m->materialCount)) {
        int mreg[32];
        for (int j = 0; j < nm; j++) mreg[j] = RegionOfName(names[j]);
        /* raylib hornea el material default en el indice 0 y corre los del
         * JSON un puesto (rmodels.c: meshMaterial = matJSON + 1) */
        int off = (nm + 1 == m->materialCount) ? 1 : 0;
        for (int i = 0; i < m->meshCount; i++) {
            if (slot->meshRegion[i] != MODEL_REGION_BODY) continue;
            int mi = m->meshMaterial[i] - off;
            if (mi >= 0 && mi < nm && mreg[mi] >= 0)
                slot->meshRegion[i] = (unsigned char)mreg[mi];
        }
    }

    for (int i = 0; i < m->meshCount; i++) {
        if (slot->meshRegion[i] != MODEL_REGION_BODY) continue;
        int mi = m->meshMaterial[i];
        if (mi < 0 || mi >= m->materialCount || m->materials[mi].maps == NULL)
            continue;
        Color c = m->materials[mi].maps[MATERIAL_MAP_ALBEDO].color;
        if (m->materials[mi].maps[MATERIAL_MAP_ALBEDO].texture.id != 0
            && c.a < 200)
            slot->meshRegion[i] = MODEL_REGION_GLASS;
    }

    int big = -1;
    long bigTris = -1;
    for (int i = 0; i < m->meshCount; i++) {
        long tris = (long)m->meshes[i].triangleCount;
        if (tris > bigTris) {
            bigTris = tris;
            big = i;
        }
    }
    /* Promocion big->BODY solo si el modelo quedaria sin carroceria:
     * en evo9 el mesh mayor ES el interior (ES_interior) y promoverlo
     * dejaba interior=0 -> InteriorFalta dibuja el interior parametrico
     * (cubos + barra) sobre el coche real. */
    if (big >= 0 && slot->meshRegion[big] == MODEL_REGION_INTERIOR) {
        int bodyCount = 0;
        for (int i = 0; i < m->meshCount; i++)
            if (i != big && slot->meshRegion[i] == MODEL_REGION_BODY)
                bodyCount++;
        if (bodyCount == 0) slot->meshRegion[big] = MODEL_REGION_BODY;
    }

    int hist[MODEL_REGION_COUNT] = { 0 };
    for (int i = 0; i < m->meshCount; i++) hist[slot->meshRegion[i]]++;
    TraceLog(LOG_INFO,
             "Regiones %s: body=%d interior=%d glass=%d wheels=%d lights=%d (%d meshes)",
             GetFileName(glbPath), hist[MODEL_REGION_BODY],
             hist[MODEL_REGION_INTERIOR], hist[MODEL_REGION_GLASS],
             hist[MODEL_REGION_WHEELS], hist[MODEL_REGION_LIGHTS],
             m->meshCount);
}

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
    "assets/cars/r34_toon.glb",
    "assets/cars/ae86_toon.glb",
    "assets/cars/gt86.glb",
    "assets/cars/rx8_toon.glb",
    "assets/cars/elise_toon.glb",
    "assets/cars/dc2_toon.glb",
    "assets/cars/rsx_toon.glb",
    "assets/cars/fto_toon.glb",
    "assets/cars/s13_toon.glb",
    "assets/cars/s15_toon.glb",
    "assets/cars/alto2_toon.glb",
    "assets/cars/beat_toon.glb",
    "assets/cars/s14lx_toon.glb",
    "assets/cars/fc_toon.glb",
    "assets/cars/mx5_toon.glb",
    "assets/cars/nsx_toon.glb",
    "assets/cars/p930_toon.glb",
    "assets/cars/evo9h_toon.glb",
    "assets/cars/evo6h_toon.glb",
    "assets/cars/s2k_toon.glb",
    "assets/cars/r32dh_toon.glb",
    "assets/cars/focusrs_toon.glb",
    "assets/cars/p964_toon.glb",
    "assets/cars/veneno_toon.glb",
    "assets/cars/escudo_toon.glb",
    "assets/cars/m3gt2_toon.glb",
    "assets/cars/i20_toon.glb",
    "assets/cars/mazda3_toon.glb",
    "assets/cars/impreza08_toon.glb",
    "assets/cars/celica_toon.glb",
    "assets/cars/f360_toon.glb",
    "assets/cars/f11_toon.glb",
    "assets/cars/s15lp_toon.glb",
    "assets/cars/mr2lp_toon.glb",
    "assets/cars/evo8lp_toon.glb",
    "assets/cars/evo5toon_toon.glb",
    "assets/cars/altezzalp_toon.glb",
    "assets/cars/rx7toon_toon.glb",
    "assets/cars/r34cw_toon.glb",
    "assets/cars/rx7ft_toon.glb",
    "assets/cars/ae86mm_toon.glb",
    "assets/cars/civiceg_toon.glb",
    "assets/cars/evo9mf_toon.glb",
    "assets/cars/hover_toon.glb",
    "assets/cars/keidel_toon.glb",
    "assets/cars/mira_toon.glb",
    "assets/cars/nsx90_toon.glb",
    "assets/cars/rx7h_toon.glb",
    "assets/cars/rx7st_toon.glb",
    "assets/cars/s14st_toon.glb",
    "assets/cars/sx180_toon.glb",
    "assets/cars/mr2sw20_toon.glb",
    "assets/cars/s15or_toon.glb",
    "assets/cars/s15var_toon.glb",
    "assets/cars/az1_toon.glb",
    "assets/cars/keitruck_toon.glb",
    "assets/cars/impreza06_toon.glb",
    "assets/cars/is200t_toon.glb",
    "assets/cars/nsxr02_toon.glb",
    "assets/cars/s13lx_toon.glb",
    "assets/cars/supraa80_toon.glb",
    "assets/cars/mr2b_toon.glb",
    "assets/cars/civictc1_toon.glb",
    "assets/cars/casini75_toon.glb",
    "assets/cars/fairlady_toon.glb",
    "assets/cars/hb2k_toon.glb",
    "assets/cars/hbpsx_toon.glb",
    "assets/cars/hcr2_toon.glb",
    "assets/cars/imprdh_toon.glb",
    "assets/cars/imprgrb_toon.glb",
    "assets/cars/kpgc10_toon.glb",
    "assets/cars/p206r_toon.glb",
    "assets/cars/rsc01_toon.glb",
    "assets/cars/rx7sr_toon.glb",
    "assets/cars/evorally_toon.glb",
    "assets/cars/kiri94_toon.glb",
    "assets/cars/tiara83_toon.glb",
    "assets/cars/tozzo98_toon.glb",
    "assets/cars/accordch9_toon.glb",
    "assets/cars/db8_toon.glb",
    "assets/cars/hatch80s_toon.glb",
    "assets/cars/hatchcon_toon.glb",
    "assets/cars/hatchmg_toon.glb",
    "assets/cars/mr2sw20b_toon.glb",
    "assets/cars/nsx86g_toon.glb",
    "assets/cars/r32lx_toon.glb",
    "assets/cars/r34vs2_toon.glb",
    "assets/cars/rx7fd3s_toon.glb",
    "assets/cars/rx7veil_toon.glb",
    "assets/cars/s13dx_toon.glb",
    "assets/cars/kiri86_toon.glb",
    "assets/cars/kiri94r_toon.glb",
    "assets/cars/sialiasw_toon.glb",
    "assets/cars/tozzo98t_toon.glb",
    "assets/cars/chaserwb_toon.glb",
    "assets/cars/civicdx_toon.glb",
    "assets/cars/crowns170_toon.glb",
    "assets/cars/evo6tme_toon.glb",
    "assets/cars/impreza22b_toon.glb",
    "assets/cars/isf_toon.glb",
    "assets/cars/mazda626_toon.glb",
    "assets/cars/mr2spy_toon.glb",
    "assets/cars/nsxrna2_toon.glb",
    "assets/cars/rx7fc85_toon.glb",
    "assets/cars/s15aero_toon.glb",
    "assets/cars/s30_toon.glb",
    "assets/cars/sunny16_toon.glb",
    "assets/cars/z33_toon.glb",
    "assets/cars/capuc91.glb",
    "assets/cars/sera90.glb",
    "assets/cars/n18089.glb",
    "assets/cars/onevia92.glb",
    "assets/cars/r33gtr95.glb",
    "assets/cars/stagea00.glb",
    "assets/cars/soarer81.glb",
    "assets/cars/prelude00.glb",
    "assets/cars/prelude85.glb",
    "assets/cars/starion87.glb",
    "assets/cars/mark290.glb",
    "assets/cars/mark200.glb",
    "assets/cars/sile80.glb",
    "assets/cars/r33lm95.glb",
    "assets/cars/soarerz30.glb",
    "assets/cars/prelude97.glb",
    "assets/cars/evox08.glb",
};

static const char *g_modelNames[MODEL_COUNT] = {
    "Tsurugi 34 GT Legend (toon)",
    "Hoshino 86 Sprint (toon)",
    "Hoshino 86 GT (toon)",
    "Tsubasa SE-8 (toon)",
    "Horizon S2 Roadster (toon)",
    "Kurogane DC-2R (toon)",
    "Kurogane RS-X (toon)",
    "Raijin GT Coupe (toon)",
    "Tsurugi 13 Classic (toon)",
    "Tsurugi 15 Spec (toon)",
    "Hana W-70 Kei (toon)",
    "Hana PP-1 Kei (toon)",
    "Tsurugi 14 K's (toon)",
    "Tsubasa FC Classic (toon)",
    "Hoshino NA Roadster (toon)",
    "Kurogane NS-X NA1 (toon)",
    "Horizon 930 Turbo (toon)",
    "Raijin IX Street (toon)",
    "Raijin VI RS (toon)",
    "Kurogane AP-1 (toon)",
    "Tsurugi R-32 Twin (toon)",
    "Horizon RS-II (toon)",
    "Horizon 964 Classic (toon)",
    "Horizon V-Nero (toon)",
    "Hana Escudo Peak (toon)",
    "Horizon GT-2 M (toon)",
    "Fujin 20 WRC (toon)",
    "Hoshino 3 Sedan (toon)",
    "Kaze GD WRC (toon)",
    "Hoshino ST-205 GT (toon)",
    "Horizon 360 GT (toon)",
    "Horizon F-Touring (toon)",
    "Tsurugi GT-S Turbo (toon)",
    "Hoshino MR-Mid (toon)",
    "Raijin VIII Rally (toon)",
    "Fujin V Rally (toon)",
    "Kurogane KS-200 (toon)",
    "Tsubasa FD-R (toon)",
    "Tsurugi 34R C-West (toon)",
    "Tsubasa FT Speed (toon)",
    "Hoshino 86 Touge (toon)",
    "Kaze EG Rally (toon)",
    "Raijin IX MF (toon)",
    "Horizon Hover-X (toon)",
    "Keito K-V Delivery (toon)",
    "Hana L70 Kei (toon)",
    "Kurogane NA-X (toon)",
    "Tsubasa FC Wide (toon)",
    "Tsubasa SA Street (toon)",
    "Tsurugi 14 Street (toon)",
    "Hoshino SX-180 (toon)",
    "Hoshino M-2 Midship (toon)",
    "Tsurugi 15 Origin (toon)",
    "Tsurugi 15 Vario (toon)",
    "Hana A-Z Kei (toon)",
    "Keito K-T Bed (toon)",
    "Kaze G4 Rally (toon)",
    "Kurogane AS-200 (toon)",
    "Kurogane NR-X 02 (toon)",
    "Tsurugi 13 Luxe (toon)",
    "Raijin A-80 Turbo (toon)",
    "Hoshino M-2 Classic (toon)",
    "Kaze CT-R Racing (toon)",
    "Horizon C-75 Coupe (toon)",
    "Hoshino FL Roadster (toon)",
    "Kaze HB-2000 (toon)",
    "Kaze HB-SX (toon)",
    "Kaze CR-2 Targa (toon)",
    "Raijin DH Hatch (toon)",
    "Raijin GR Rally (toon)",
    "Tsurugi 10 Hako (toon)",
    "Fujin P-206 Rally (toon)",
    "Kurogane RS-01 (toon)",
    "Tsubasa VII Spirit (toon)",
    "Raijin VI Rally (toon)",
    "Kaze Kiri 94 (toon)",
    "Tsubasa Tiara 83 (toon)",
    "Kurogane Tozzo 98 (toon)",
    "Kurogane CH-9 Sedan (toon)",
    "Kaze DB-8 Four (toon)",
    "Hoshino 80 Hatch (toon)",
    "Horizon Concept HB (toon)",
    "Kaze MG Hatch (toon)",
    "Hoshino M-2 Sport (toon)",
    "Kurogane NS-X 90 (toon)",
    "Tsurugi R-32 GT (toon)",
    "Tsurugi 34 V-Spec (toon)",
    "Tsubasa FD3-S (toon)",
    "Tsubasa Veil Wide (toon)",
    "Tsurugi 13 DX (toon)",
    "Kaze Kiri 86 (toon)",
    "Kaze Kiri 94 Race (toon)",
    "Horizon Sialia SW 68 (toon)",
    "Horizon Tozzo 98 GT (toon)",
    "Tsurugi Chaser Wide (toon)",
    "Kaze DX Hatch 89 (toon)",
    "Kurogane 170 Majesty (toon)",
    "Raijin VI GSR (toon)",
    "Kaze 22B STi (toon)",
    "Kurogane IS-500 (toon)",
    "Hoshino 626 GF (toon)",
    "Hoshino M-2 Spyder (toon)",
    "Kurogane NR-X NA2 (toon)",
    "Tsubasa FC-85 (toon)",
    "Tsurugi 15 Aero (toon)",
    "Hoshino S30 Z (toon)",
    "Tsurugi Sunny N16 (toon)",
    "Hoshino Z-33 (toon)",
    "Hana C-91 Kei Roadster (toon)",
    "Hoshino EX Butterfly (toon)",
    "Tsurugi RPS-13 Drift (toon)",
    "Tsurugi SV-80 Mix (toon)",
    "Tsurugi 33 GT Legend (toon)",
    "Tsurugi WG-34 RS (toon)",
    "Hoshino Z-10 Wangan (toon)",
    "Kurogane BB-6 Type S (toon)",
    "Kurogane BA Classic (toon)",
    "Raijin ST-87 Turbo (toon)",
    "Hoshino JZX-90 Sedan (toon)",
    "Hoshino JZX-100 Sedan (toon)",
    "Tsurugi 13-S Mix (toon)",
    "Tsurugi 33 LM GT (toon)",
    "Hoshino Z-30 D1 (toon)",
    "Kurogane BB-6 VTEC (toon)",
    "Raijin CZ-4A GSR (toon)",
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

/* Tinte global del save antiguo (paleta kTints); usado como fallback por
 * la pintura inteligente cuando no hay tonos 1/2 activos. */
void ModelApplySavedTint(ModelSlot *slot, const char *carId)
{
    if (slot == NULL || carId == NULL) return;
    int ti = SaveGetCarColor(carId);
    if (ti > 0 && ti < TINT_COUNT)
        ApplyTint(slot, kTints[ti], kTintNames[ti]);
    else
        ApplyTint(slot, WHITE, "original");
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
    int quadCount[4] = { 0, 0, 0, 0 };

    for (int i = 0; i < m->meshCount; i++) {
        if (slot->wheelCount >= CAR_MAX_WHEEL_MESHES) break;
        BoundingBox wb = GetMeshBoundingBox(m->meshes[i]);
        float ex = wb.max.x - wb.min.x, ey = wb.max.y - wb.min.y;
        float ez = wb.max.z - wb.min.z;
        float cx = 0.5f * (wb.min.x + wb.max.x);
        float cy = 0.5f * (wb.min.y + wb.max.y);
        float cz = 0.5f * (wb.min.z + wb.max.z);
        if (ex > 0.65f * half.x || ez > 0.75f * half.z) continue;
        /* 1.30: el is200t trae ruedas de 0.90 m (62% de la altura);
           el filtro de centro bajo (cy) evita falsos positivos.
           1.45: el mark II JZX90 trae cortes de rueda de 0.67 m sobre
           una carroceria de 1.01 m; 1.30 dejaba las delanteras fuera */
#ifndef WHEEL_EY_FACTOR
#define WHEEL_EY_FACTOR 1.45f
#endif
        if (ey > WHEEL_EY_FACTOR * half.y) continue;
        if (fabsf(cx) < 0.35f * half.x) continue;
        if (cy > 0.10f * half.y) continue;
        /* equilibrio por cuadrante: el nsx86g trae 24 mallas de rueda
           (rin+disco+logo+tuerca+neumatico+caliper por esquina) y las
           izquierdas listadas primero agotaban el cupo de 12 */
        {
            int q = (cz < 0.0f ? 0 : 2) + (cx < 0.0f ? 0 : 1);
            if (quadCount[q] >= CAR_MAX_WHEEL_MESHES / 4) continue;
            quadCount[q]++;
        }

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

void ModelDrawPlaceholder(Color body)
{
    const float w = 1.8f, len = 4.0f;
    Color dark = { (unsigned char)(body.r * 55 / 100),
                   (unsigned char)(body.g * 55 / 100),
                   (unsigned char)(body.b * 55 / 100), 255 };
    DrawCube((Vector3){ 0, 0.55f, 0 }, w, 0.55f, len, body);
    DrawCube((Vector3){ 0, 1.05f, 0.15f }, w * 0.82f, 0.48f, len * 0.45f, dark);
    DrawCube((Vector3){ 0, 0.55f, -len * 0.5f - 0.03f }, w * 0.92f, 0.30f, 0.06f,
             (Color){ 240, 240, 210, 255 });
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2)
            DrawCylinder((Vector3){ sx * w * 0.5f, 0.34f, sz * 1.35f },
                         0.34f, 0.34f, 0.24f, 12, (Color){ 22, 22, 24, 255 });
}

void ModelDrawBody(const ModelSlot *slot, Vector3 offset, Color tint)
{
    if (slot == 0 || !slot->loaded) return;
    ApplyUvFlipForSlot(slot);
    const Model *m = &slot->model;
    rlPushMatrix();
    rlTranslatef(offset.x, offset.y, offset.z);
    /* E1: interior parametrico si el GLB no trae meshes de interior (9/16
     * coches; el cristal translucido deja ver el hueco). ANTES de las
     * mallas: el cristal se dibuja despues y blendea encima; al reves el
     * depth test del cristal lo tapaba. */
    BajoDrawPlate(slot);
    InteriorDrawMissing(slot);
    /* QUEJAS 2026-12-12 "interior vacio, se ve el piso a traves del coche":
       rlglInit activa backface culling (rlgl.h rlglInit) y raylib no expone
       doubleSided del glTF; en carrocero de pared simple la cara interna se
       descarta y el piso del mundo atraviesa el coche. Sin culling la misma
       pared muestra su cara interna. */
    rlDisableBackfaceCulling();
    for (int i = 0; i < m->meshCount; i++) {
        if (slot->wheelMask != NULL && i < slot->wheelMaskCount
            && slot->wheelMask[i]) continue;
        Material mat = m->materials[m->meshMaterial[i]];
        Color colDiffuse = mat.maps[MATERIAL_MAP_DIFFUSE].color;
        /* B6: color por region. BODY = tinte del slot (los llamadores pasan
         * WHITE, el color real vive en slot->tint); regiones tocadas usan
         * su color propio; el resto conserva el color original del material
         * (cristal e interior ya NO heredan el tinte de la carroceria). */
        Color use = colDiffuse;
        int reg = MODEL_REGION_BODY;
        if (slot->meshRegion != NULL && i < slot->meshRegionCount)
            reg = slot->meshRegion[i];
        if (reg == MODEL_REGION_BODY) {
            /* WHITE = neutro: manda el color del slot (ModelSetPaintRegion/
             * ModelCycleTint); un tinte explicito del llamador gana. */
            Color t = (tint.r == 255 && tint.g == 255 && tint.b == 255
                       && tint.a == 255) ? slot->tint : tint;
            if (mat.maps[MATERIAL_MAP_ALBEDO].texture.id != 0)
                use = t;
            else {
                /* QA 2026-12-11 (admin): materiales de BODY SIN textura
                   (Grille/Black/DarkPlastic del Focus 2000; trim de
                   Veneno/Escudo) salian BLANCOS: el reemplazo pisa su
                   color propio. Multiplicar conserva el color y el tinte
                   del jugador sigue aplicando. */
                use = (Color){
                    (unsigned char)(colDiffuse.r * t.r / 255),
                    (unsigned char)(colDiffuse.g * t.g / 255),
                    (unsigned char)(colDiffuse.b * t.b / 255),
                    colDiffuse.a };
            }
        } else if (slot->regionTouched[reg]) {
            use = slot->regionCol[reg];
        }
        mat.maps[MATERIAL_MAP_DIFFUSE].color = use;
        DrawMesh(m->meshes[i], mat, m->transform);
        mat.maps[MATERIAL_MAP_DIFFUSE].color = colDiffuse;
    }
    rlEnableBackfaceCulling();
    rlPopMatrix();
}



/* A3b: travelF/travelR = desplazamiento vertical de las ruedas por eje en
 * espacio del cuerpo (m, +arriba): el salto visual del juego pasa -defl
 * del muelle (car.c sus_deflF/R), asi las ruedas siguen el terreno y el
 * cuerpo se mueve sobre ellas. 0,0 = comportamiento de siempre. */
void ModelDrawWheels(ModelSlot *slot, Vector3 offset, float steerAngle, float spinAngle,
                     float travelF, float travelR)
{
    if (!slot->loaded || !slot->hasWheels) return;
    ApplyUvFlipForSlot(slot);
    Color colW = slot->regionTouched[MODEL_REGION_WHEELS]
                     ? slot->regionCol[MODEL_REGION_WHEELS] : WHITE;
    for (int k = 0; k < slot->wheelCount; k++) {
        Model *w = &slot->wheelM[k];
        Vector3 ctr = slot->wheelCtr[k];
        float travel = slot->wheelFront[k] ? travelF : travelR;
        /* convencion raylib: Multiply(A,B) aplica A primero, luego B.
           Pivote en ctr: alejar del pivote -> girar -> volver. B6: las
           ruedas prestadas conservan el pivote del src y se recolocan con
           wheelOff (dstCtr - srcCtr) al final. */
        Matrix t = MatrixTranslate(-ctr.x, -ctr.y, -ctr.z);
        t = MatrixMultiply(t, MatrixRotateX(spinAngle));
        if (slot->wheelFront[k] && fabsf(steerAngle) > 0.0001f)
            /* Veredicto visual del admin: las ruedas apuntaban al lado
               contrario del giro. steerAngle>0 = giro a derecha (car.c),
               pero MatrixRotateY(+t) voltea el morro de la rueda hacia -X
               (izquierda del coche): se niega aqui, unico punto de dibujo. */
            t = MatrixMultiply(t, MatrixRotateY(-steerAngle));
        t = MatrixMultiply(t, MatrixTranslate(ctr.x, ctr.y, ctr.z));
        Vector3 off = slot->wheelOff[k];
        if (off.x != 0.0f || off.y != 0.0f || off.z != 0.0f)
            t = MatrixMultiply(t, MatrixTranslate(off.x, off.y, off.z));
        if (travel != 0.0f)
            t = MatrixMultiply(t, MatrixTranslate(0.0f, travel, 0.0f));
        w->transform = t;
        DrawModel(*w, offset, 1.0f, colW);
    }
}

static bool TryLoadModel(const char *rel, Model *out)
{
    return TryOneRel(rel, out);
}

static void ModelFreeSlot(ModelSlot *slot);

static bool LoadSlotModel(int i, ModelSlot *slot) {
    /* Carga idempotente: si el slot ya tenia un modelo (recarga de save,
       harnesses, ModelLoadSlot publico), liberarlo ANTES de pisar
       slot->model; si no, el modelo viejo se fuga y wheelOrig queda
       apuntando a datos de la carga anterior. */
    if (slot->loaded) ModelFreeSlot(slot);
    slot->attempted = true;
    slot->loaded = false;
    if (TryLoadModel(g_modelPaths[i], &slot->model)) {
        snprintf(slot->path, sizeof(slot->path), "%s", g_modelPaths[i]);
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
        ClassifyRegions(slot, g_modelPaths[i]);
        /* E1: bbox de carroceria disponible siempre (la placa de bajo
           depende de dims; antes solo se activaba con spoiler). Una sola
           vez por carga. */
        if (!slot->tuning.dimsValid) {
            BoundingBox bb = GetModelBoundingBox(slot->model);
            slot->tuning.bmin = bb.min;
            slot->tuning.bmax = bb.max;
            slot->tuning.len = bb.max.z - bb.min.z;
            slot->tuning.wid = bb.max.x - bb.min.x;
            slot->tuning.hgt = bb.max.y - bb.min.y;
            slot->tuning.dimsValid = true;
        }
        /* E1: bbox SOLO carroceria (excluye mallas de rueda); la placa
           de bajo lo usa para no colgar por debajo del cuerpo. NO toca
           tuning.bmin/bmax (semantica de BRAVO para el spoiler). */
        if (!slot->dimsBodyValid) {
            bool first = true;
            BoundingBox bb = { { 0, 0, 0 }, { 0, 0, 0 } };
            for (int mi = 0; mi < slot->model.meshCount; mi++) {
                if (slot->wheelMask != NULL && mi < slot->wheelMaskCount
                    && slot->wheelMask[mi]) continue;
                BoundingBox mb = GetMeshBoundingBox(slot->model.meshes[mi]);
                if (first) { bb = mb; first = false; }
                else {
                    bb.min.x = bb.min.x < mb.min.x ? bb.min.x : mb.min.x;
                    bb.min.y = bb.min.y < mb.min.y ? bb.min.y : mb.min.y;
                    bb.min.z = bb.min.z < mb.min.z ? bb.min.z : mb.min.z;
                    bb.max.x = bb.max.x > mb.max.x ? bb.max.x : mb.max.x;
                    bb.max.y = bb.max.y > mb.max.y ? bb.max.y : mb.max.y;
                    bb.max.z = bb.max.z > mb.max.z ? bb.max.z : mb.max.z;
                }
            }
            if (!first) {
                slot->bminBody = bb.min;
                slot->bmaxBody = bb.max;
                slot->dimsBodyValid = true;
            }
        }
        TuningRestore(slot, g_modelPaths[i]);
        VinylRestore(&slot->vinyl, &slot->model, g_modelPaths[i]);
        PaintRestoreSlot(slot, g_modelPaths[i]);
        {
            int wsrc = SaveGetCarWheelFrom(g_modelPaths[i]);
            if (wsrc > 0 && wsrc < MODEL_COUNT && wsrc != i) {
                /* Las mallas de rueda se comparten por puntero con el
                   slot fuente: si no esta cargado (el juego solo carga el
                   coche actual), cargarlo bajo demanda o el montaje
                   fallaba en silencio (queja: "sigue sin cambiar las
                   ruedas" tras cerrar y abrir). */
                if (g_slots != NULL && !g_slots[wsrc].loaded)
                    LoadSlotModel(wsrc, &g_slots[wsrc]);
                if (g_slots != NULL && g_slots[wsrc].loaded)
                    ModelSetWheelFrom(i, wsrc, 1);
            }
        }
        return true;
    }
    snprintf(g_status, sizeof(g_status), "no encontrado: %s", g_modelPaths[i]);
    TraceLog(LOG_WARNING, "NINGUNA ruta funciono para: %s", g_modelPaths[i]);
    return false;
}

void ModelInitSlots(ModelSlot *slots) {
    g_slots = slots;
    for (int i = 0; i < MODEL_COUNT; i++) {
        /* Inicializacion completa: harnesses y herramientas declaran el
           array en pila sin {0}; un 'loaded' con basura hacia que
           ModelFreeSlot liberase datos inexistentes (SEGV en UnloadModel). */
        memset(&slots[i], 0, sizeof(ModelSlot));
        slots[i].scale     = 1.5f;
        slots[i].uvFlip    = 0;
        slots[i].yOffset   = 0.0f;
        slots[i].yawOffset = 0.0f;
        slots[i].tint      = WHITE;
        snprintf(slots[i].tintName, sizeof(slots[i].tintName), "original");
        slots[i].meshRegion = NULL;
        slots[i].meshRegionCount = 0;
        for (int r = 0; r < MODEL_REGION_COUNT; r++) {
            slots[i].regionCol[r] = WHITE;
            slots[i].regionTouched[r] = false;
        }
        for (int k = 0; k < CAR_MAX_WHEEL_MESHES; k++) {
            slots[i].wheelOff[k] = (Vector3) { 0, 0, 0 };
            slots[i].wheelShared[k] = false;
        }
        VinylInit(&slots[i].vinyl);
        TuningInit(&slots[i].tuning);
        slots[i].intBaseHas = false;
        slots[i].intMat = -1;
        slots[i].paintIntIdx[0] = 0;
        slots[i].paintIntIdx[1] = 0;
        slots[i].whBaseHas = false;
        slots[i].whMat = -1;
        slots[i].paintWhIdx = 0;
    }
}

/* ---- Pintura inteligente (peticion del admin) -------------------------- */

VinylState *ModelVinyl(int carId)
{
    if (g_slots == NULL || carId < 0 || carId >= MODEL_COUNT) return NULL;
    return &g_slots[carId].vinyl;
}

ModelSlot *ModelSlotAt(int carId)
{
    if (g_slots == NULL || carId < 0 || carId >= MODEL_COUNT) return NULL;
    return &g_slots[carId];
}

static void SlotFreePaintImages(ModelSlot *s)
{
    if (s->intBaseHas) UnloadImage(s->intBase);
    if (s->whBaseHas) UnloadImage(s->whBase);
    s->intBaseHas = false;
    s->whBaseHas = false;
    s->intMat = -1;
    s->whMat = -1;
}

/* Material exclusivo de una region: el usado SOLO por meshes de esa
   region (con albedo texturizado); -1 si la region no tiene material
   propio (compartido con la carroceria: repintarlo por bake tocaria
   tambien el cuerpo, se cae al color plano por region de siempre). */
static int ExclusiveMatOf(const ModelSlot *s, int region)
{
    int cand = -1;
    bool candHasTex = false;
    for (int i = 0; i < s->model.meshCount && i < s->meshRegionCount; i++) {
        int mi = s->model.meshMaterial[i];
        if (mi < 0 || mi >= s->model.materialCount) continue;
        bool isWheel = (s->wheelMask != NULL && i < s->wheelMaskCount
                        && s->wheelMask[i]);
        int reg = s->meshRegion[i];
        if (isWheel) reg = MODEL_REGION_WHEELS;
        if (reg == region && cand < 0) {
            cand = mi;
            candHasTex = (s->model.materials[mi].maps != NULL
                          && s->model.materials[mi].maps[MATERIAL_MAP_ALBEDO].texture.id != 0);
        } else if (reg == region && mi != cand) {
            return -1;
        } else if (reg != region && mi == cand) {
            return -1;
        }
    }
    return candHasTex ? cand : -1;
}

static bool SlotEnsureIntBase(ModelSlot *s)
{
    if (s->intBaseHas) return true;
    s->intMat = ExclusiveMatOf(s, MODEL_REGION_INTERIOR);
    if (s->intMat < 0) return false;
    Texture2D tex = s->model.materials[s->intMat].maps[MATERIAL_MAP_ALBEDO].texture;
    s->intBase = LoadImageFromTexture(tex);
    if (s->intBase.data == NULL) return false;
    s->intBaseHas = true;
    return true;
}

static bool SlotEnsureWhBase(ModelSlot *s)
{
    if (s->whBaseHas) return true;
    s->whMat = ExclusiveMatOf(s, MODEL_REGION_WHEELS);
    if (s->whMat < 0) return false;
    Texture2D tex = s->model.materials[s->whMat].maps[MATERIAL_MAP_ALBEDO].texture;
    s->whBase = LoadImageFromTexture(tex);
    if (s->whBase.data == NULL) return false;
    s->whBaseHas = true;
    return true;
}

static void BakeUpload(Image *img, Texture2D *tex)
{
    if (tex->id == 0 || img->data == NULL) return;
    if (tex->format == img->format && tex->width == img->width
        && tex->height == img->height) {
        UpdateTexture(*tex, img->data);
        Image rb = LoadImageFromTexture(*tex);
        if (rb.data != NULL) {
            int n1 = GetPixelDataSize(img->width, img->height, img->format);
            int n2 = GetPixelDataSize(rb.width, rb.height, rb.format);
            bool ok = (n1 == n2) && (memcmp(rb.data, img->data, (size_t)n1) == 0);
            UnloadImage(rb);
            if (ok) return;
        } else {
            return;
        }
    }
    UnloadTexture(*tex);
    *tex = LoadTextureFromImage(*img);
}

void ModelBakeInteriorRepaint(ModelSlot *s, int idx1, int idx2)
{
    if (s == NULL || !s->loaded) return;
    if (idx1 <= 0 && idx2 <= 0) {
        if (s->intBaseHas && s->intMat >= 0)
            BakeUpload(&s->intBase,
                       &s->model.materials[s->intMat].maps[MATERIAL_MAP_ALBEDO].texture);
        return;
    }
    if (!SlotEnsureIntBase(s)) {
        /* Sin material exclusivo de interior: color plano por region. */
        snprintf(g_status, sizeof(g_status),
                 "interior compartido con carroceria: color plano");
        return;
    }
    Color d1, d2;
    PaintDominant(&s->intBase, &d1, &d2);
    Image cv = ImageCopy(s->intBase);
    if (idx1 > 0) PaintRecolorImage(&cv, &s->intBase, d1, PaintColor(idx1), 90.0f);
    if (idx2 > 0) PaintRecolorImage(&cv, &s->intBase, d2, PaintColor(idx2), 70.0f);
    BakeUpload(&cv, &s->model.materials[s->intMat].maps[MATERIAL_MAP_ALBEDO].texture);
    UnloadImage(cv);
}

void ModelBakeWheelRepaint(ModelSlot *s, int idx)
{
    if (s == NULL || !s->loaded) return;
    if (idx <= 0) {
        if (s->whBaseHas && s->whMat >= 0)
            BakeUpload(&s->whBase,
                       &s->model.materials[s->whMat].maps[MATERIAL_MAP_ALBEDO].texture);
        return;
    }
    if (!SlotEnsureWhBase(s)) {
        snprintf(g_status, sizeof(g_status),
                 "rueda compartida con carroceria: color plano");
        return;
    }
    /* Rin = tono dominante BRILLANTE del albedo de la rueda (el neumatico
       oscuro queda fuera del corte de luminancia y se conserva). */
    Image bright = ImageCopy(s->whBase);
    ImageFormat(&bright, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    int n = bright.width * bright.height;
    unsigned char *p = (unsigned char *)bright.data;
    for (int i = 0; i < n; i++, p += 4) {
        int mx = p[0];
        if (p[1] > mx) mx = p[1];
        if (p[2] > mx) mx = p[2];
        if (mx < 70) p[3] = 0;   /* excluir el tono oscuro del conteo */
    }
    Color d1, d2;
    PaintDominant(&bright, &d1, &d2);
    UnloadImage(bright);
    Image cv = ImageCopy(s->whBase);
    PaintRecolorImage(&cv, &s->whBase, d1, PaintColor(idx), 90.0f);
    BakeUpload(&cv, &s->model.materials[s->whMat].maps[MATERIAL_MAP_ALBEDO].texture);
    UnloadImage(cv);
}

/* Carga un coche concreto por la ruta real (LoadSlotModel: shader,
 * uvFlip, ClassifyRegions, Tuning/Vinyl/Paint restore). Para harnesses
 * que fuerzan un coche distinto del preferente. */
bool ModelLoadSlot(ModelSlot *slots, int i) {
    if (i < 0 || i >= MODEL_COUNT) return false;
    return LoadSlotModel(i, &slots[i]);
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

/* Libera TODO el estado GPU/CPU de un slot y lo deja reutilizable:
   loaded/attempted a false, Model a cero y wheelOrig anulado. Sin esto,
   un slot tras unload conserva punteros colgantes con loaded=true y
   cualquier uso posterior (redibujado, recarga, re-unload) es
   use-after-free/double-free (crash del selector de coches). */
static void ModelFreeSlot(ModelSlot *slot) {
    if (!slot->loaded) return;
    TuningResetWheels(slot);
    for (int k = 0; k < slot->wheelCount; k++) {
        if (slot->wheelShared[k]) continue; /* buffers del src: no liberar aqui */
        MemFree(slot->wheelM[k].meshes);
        MemFree(slot->wheelM[k].meshMaterial);
    }
    if (slot->meshRegion != NULL) {
        MemFree(slot->meshRegion);
        slot->meshRegion = NULL;
    }
    slot->meshRegionCount = 0;
    if (slot->wheelMask != NULL) {
        MemFree(slot->wheelMask);
        slot->wheelMask = NULL;
    }
    slot->wheelCount = 0;
    slot->hasWheels = false;
    SlotFreePaintImages(slot);
    slot->paintIntIdx[0] = 0;
    slot->paintIntIdx[1] = 0;
    slot->paintWhIdx = 0;
    VinylUnload(&slot->vinyl);
    TuningUnload(&slot->tuning);
    UnloadModel(slot->model);
    memset(&slot->model, 0, sizeof(Model));
    memset(slot->wheelOrig, 0, sizeof(Model) * CAR_MAX_WHEEL_MESHES);
    slot->wheelOrigSaved = false;
    slot->loaded = false;
    slot->attempted = false;
}

void ModelUnloadAll(ModelSlot *slots) {
    for (int i = 0; i < MODEL_COUNT; i++) {
        ModelFreeSlot(&slots[i]);
    }
}

/* Libera UN slot (vitrina del menu, previews puntuales): liberacion
   completa + reset, igual que ModelUnloadAll pero para un solo slot. */
void ModelUnloadSlot(ModelSlot *slots, int i) {
    if (i < 0 || i >= MODEL_COUNT) return;
    ModelFreeSlot(&slots[i]);
}

/* --- C8: rines procedurales --------------------------------------------
   3 estilos generados por codigo (sin GLB): la malla se construye en CPU
   con pushQuad/pushTri y colores por vertico (tinte del coche). El eje del
   rin es X (convencion de las ruedas del coche: diametro en Y/Z, ancho en
   X), igual que los sub-Modelos de ModelSplitWheels.
   API para ALFA: en TuningCycleWheels (tuning.c) se puede extender el
   rango de wheelSet por encima de TUNING_WHEELSET_COUNT llamando
   ModelRimMake(style = wheelSet - TUNING_WHEELSET_COUNT - 1, dia, wid,
   tint, &out) y sustituyendo cada sub-Modelo de slot->wheelM[k]
   (PENDIENTE conectar por ALFA; el estilo y la escala ya quedan listos). */

#define RIM_STYLE_COUNT 3
#define RIM_SEGS 24

static const char *kRimNames[RIM_STYLE_COUNT] = {
    "deportiva 5x2", "turbofan", "malla 12",
};

const char *ModelRimName(int style)
{
    if (style < 0 || style >= RIM_STYLE_COUNT) return "?";
    return kRimNames[style];
}

int ModelRimStyleCount(void)
{
    return RIM_STYLE_COUNT;
}

typedef struct {
    float *v;
    float *n;
    unsigned char *c;
    unsigned short *idx;
    int nv, ni, cap;
} RimBuf;

static bool RimPush(RimBuf *b, int addV, int addI)
{
    if (b->nv + addV > 60000 || b->ni + addI > 90000) return false;
    if (b->nv + addV > b->cap) {
        int nc = b->cap ? b->cap * 2 : 4096;
        while (nc < b->nv + addV) nc *= 2;
        float *nv = (float *)realloc(b->v, sizeof(float) * 3 * (size_t)nc);
        if (!nv) return false;
        b->v = nv;
        nv = (float *)realloc(b->n, sizeof(float) * 3 * (size_t)nc);
        if (!nv) return false;
        b->n = nv;
        unsigned char *ncol =
            (unsigned char *)realloc(b->c, 4u * (size_t)nc);
        if (!ncol) return false;
        b->c = ncol;
        b->cap = nc;
    }
    unsigned short *nidx =
        (unsigned short *)realloc(b->idx, sizeof(unsigned short) * (size_t)(b->ni + addI));
    if (!nidx) return false;
    b->idx = nidx;
    return true;
}

static void RimQuad(RimBuf *b, float v[4][3], float r, float g, float bl)
{
    if (!RimPush(b, 4, 6)) return;
    float e1[3] = { v[1][0] - v[0][0], v[1][1] - v[0][1], v[1][2] - v[0][2] };
    float e2[3] = { v[3][0] - v[0][0], v[3][1] - v[0][1], v[3][2] - v[0][2] };
    float nx = e1[1] * e2[2] - e1[2] * e2[1];
    float ny = e1[2] * e2[0] - e1[0] * e2[2];
    float nz = e1[0] * e2[1] - e1[1] * e2[0];
    float len = sqrtf(nx * nx + ny * ny + nz * nz);
    if (len > 1e-8f) {
        nx /= len; ny /= len; nz /= len;
    } else {
        nx = 0.0f; ny = 1.0f; nz = 0.0f;
    }
    int base = b->nv;
    for (int i = 0; i < 4; i++) {
        b->v[(base + i) * 3 + 0] = v[i][0];
        b->v[(base + i) * 3 + 1] = v[i][1];
        b->v[(base + i) * 3 + 2] = v[i][2];
        b->n[(base + i) * 3 + 0] = nx;
        b->n[(base + i) * 3 + 1] = ny;
        b->n[(base + i) * 3 + 2] = nz;
        b->c[(base + i) * 4 + 0] = (unsigned char)(r * 255.0f + 0.5f);
        b->c[(base + i) * 4 + 1] = (unsigned char)(g * 255.0f + 0.5f);
        b->c[(base + i) * 4 + 2] = (unsigned char)(bl * 255.0f + 0.5f);
        b->c[(base + i) * 4 + 3] = 255;
    }
    b->idx[b->ni + 0] = (unsigned short)(base + 0);
    b->idx[b->ni + 1] = (unsigned short)(base + 1);
    b->idx[b->ni + 2] = (unsigned short)(base + 2);
    b->idx[b->ni + 3] = (unsigned short)(base + 0);
    b->idx[b->ni + 4] = (unsigned short)(base + 2);
    b->idx[b->ni + 5] = (unsigned short)(base + 3);
    b->nv += 4;
    b->ni += 6;
}

static void RimBand(RimBuf *b, float hw, float r1, float r, float g, float bl)
{
    /* banda extruida a lo largo de X entre los radios r0 y r1 */
    for (int s = 0; s < RIM_SEGS; s++) {
        float a0 = (float)s / RIM_SEGS * 2.0f * PI;
        float a1 = (float)(s + 1) / RIM_SEGS * 2.0f * PI;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        float q[4][3] = {
            { hw, r1 * c0, r1 * s0 },
            { hw, r1 * c1, r1 * s1 },
            { -hw, r1 * c1, r1 * s1 },
            { -hw, r1 * c0, r1 * s0 },
        };
        RimQuad(b, q, r, g, bl);
    }
}

static void RimFace(RimBuf *b, float x, float r0, float r1, float r, float g,
                    float bl)
{
    for (int s = 0; s < RIM_SEGS; s++) {
        float a0 = (float)s / RIM_SEGS * 2.0f * PI;
        float a1 = (float)(s + 1) / RIM_SEGS * 2.0f * PI;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        float q[4][3] = {
            { x, r0 * c0, r0 * s0 },
            { x, r1 * c0, r1 * s0 },
            { x, r1 * c1, r1 * s1 },
            { x, r0 * c1, r0 * s1 },
        };
        RimQuad(b, q, r, g, bl);
    }
}

static void RimHub(RimBuf *b, float hw, float rHub, float r, float g, float bl)
{
    /* barril del rin: banda central de 0 a rHub */
    RimBand(b, hw, rHub, 0.70f * r, 0.70f * g, 0.70f * bl);
    RimFace(b, hw, 0.0f, rHub, r, g, bl);
    RimFace(b, -hw, 0.0f, rHub, 0.80f * r, 0.80f * g, 0.80f * bl);
}

static void RimSpoke(RimBuf *b, float hw, float rHub, float rIn, float ang,
                     float tangW, float depth, float r, float g, float bl)
{
    float mid = 0.5f * (rHub + rIn);
    float len = rIn - rHub;
    float ca = cosf(ang), sa = sinf(ang);
    /* caja orientada radialmente en el plano Y/Z, a profundidad hw */
    float c[8][3];
    float lcy = mid * ca, lcz = mid * sa;
    float hy = 0.5f * len * ca, hz = 0.5f * len * sa;
    float py = -0.5f * len * sa, pz = 0.5f * len * ca;
    float dx = depth, dyw = tangW;
    for (int side = 0; side < 2; side++) {
        float x = side ? hw : hw - dx;
        c[side * 4 + 0][0] = x; c[side * 4 + 0][1] = lcy + hy + py * dyw; c[side * 4 + 0][2] = lcz + hz + pz * dyw;
        c[side * 4 + 1][0] = x; c[side * 4 + 1][1] = lcy + hy - py * dyw; c[side * 4 + 1][2] = lcz + hz - pz * dyw;
        c[side * 4 + 2][0] = x; c[side * 4 + 2][1] = lcy - hy - py * dyw; c[side * 4 + 2][2] = lcz - hz - pz * dyw;
        c[side * 4 + 3][0] = x; c[side * 4 + 3][1] = lcy - hy + py * dyw; c[side * 4 + 3][2] = lcz - hz + pz * dyw;
    }
    float q[4][3];
    /* cara frontal (x=hw) */
    for (int i = 0; i < 4; i++) {
        q[i][0] = c[i][0]; q[i][1] = c[i][1]; q[i][2] = c[i][2];
    }
    RimQuad(b, q, r, g, bl);
    /* cara trasera */
    for (int i = 0; i < 4; i++) {
        q[i][0] = c[4 + i][0]; q[i][1] = c[4 + i][1]; q[i][2] = c[4 + i][2];
    }
    RimQuad(b, q, 0.75f * r, 0.75f * g, 0.75f * bl);
    /* laterales: 4 caras */
    static const int ED[4][2] = { { 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 0 } };
    for (int e = 0; e < 4; e++) {
        for (int i = 0; i < 4; i++) {
            int src = (i == 0 || i == 3) ? ED[e][0] : ED[e][1];
            int side = (i < 2) ? 0 : 4;
            q[i][0] = c[side + src][0];
            q[i][1] = c[side + src][1];
            q[i][2] = c[side + src][2];
        }
        RimQuad(b, q, 0.85f * r, 0.85f * g, 0.85f * bl);
    }
}

bool ModelRimBuildMesh(int style, float dia, float wid, Color tint, Mesh *out)
{
    if (!out || style < 0 || style >= RIM_STYLE_COUNT) return false;
    if (dia <= 0.05f || wid <= 0.02f) return false;
    float rO = 0.5f * dia;
    float hw = 0.5f * wid;
    float rIn = 0.62f * rO;
    float rHub = 0.30f * rO;
    float r = (float)tint.r / 255.0f;
    float g = (float)tint.g / 255.0f;
    float bl = (float)tint.b / 255.0f;

    RimBuf b = { 0 };
    /* banda exterior de neumatico no: solo el rin (la rueda base sigue
     * existiendo); banda del aro + bara del barril */
    RimBand(&b, hw, rO, 0.88f * r, 0.88f * g, 0.88f * bl);
    RimFace(&b, -hw, rIn, rO, 0.40f * r, 0.40f * g, 0.45f * bl);
    RimHub(&b, hw * 0.95f, rHub, r, g, bl);

    if (style == 0) {
        /* deportiva: 5 pares de radios */
        for (int s = 0; s < 5; s++) {
            float a = (float)s / 5.0f * 2.0f * PI;
            RimSpoke(&b, hw * 0.95f, rHub, rIn, a + 0.10f, 0.09f * rO, 0.10f * hw, r, g, bl);
            RimSpoke(&b, hw * 0.95f, rHub, rIn, a - 0.10f, 0.09f * rO, 0.10f * hw, r, g, bl);
        }
    } else if (style == 1) {
        /* turbofan: disco cerrado con ranuras oscuras */
        RimFace(&b, hw, rHub * 0.9f, rO * 0.99f, r, g, bl);
        for (int s = 0; s < 8; s++) {
            float a = (float)s / 8.0f * 2.0f * PI + 0.15f;
            float rm0 = rHub + 0.55f * (rO - rHub);
            float rm1 = rO - 0.08f * rO;
            float c0 = cosf(a), s0 = sinf(a);
            float tx = -s0 * 0.035f * rO, tz = c0 * 0.035f * rO;
            float q[4][3] = {
                { hw + 0.01f, rm0 * c0 + tx, rm0 * s0 + tz },
                { hw + 0.01f, rm1 * c0 + tx, rm1 * s0 + tz },
                { hw + 0.01f, rm1 * c0 - tx, rm1 * s0 - tz },
                { hw + 0.01f, rm0 * c0 - tx, rm0 * s0 - tz },
            };
            RimQuad(&b, q, 0.25f * r, 0.25f * g, 0.28f * bl);
        }
    } else {
        /* malla: 12 radios finos alternando cruce */
        for (int s = 0; s < 12; s++) {
            float a = (float)s / 12.0f * 2.0f * PI;
            float a2 = a + ((s & 1) ? 0.16f : -0.16f);
            RimSpoke(&b, hw * 0.95f, rHub, rIn, a2, 0.05f * rO, 0.08f * hw, r, g, bl);
        }
    }

    Mesh m = { 0 };
    m.vertexCount = b.nv;
    m.triangleCount = b.ni / 3;
    m.vertices = b.v;
    m.normals = b.n;
    m.indices = b.idx;
    m.colors = b.c;
    if (b.nv < 8 || b.ni < 12) {
        free(b.v); free(b.n); free(b.c); free(b.idx);
        return false;
    }
    *out = m;
    return true;
}

bool ModelRimMake(int style, float dia, float wid, Color tint, Model *out)
{
    Mesh m;
    if (!ModelRimBuildMesh(style, dia, wid, tint, &m)) return false;
    UploadMesh(&m, false);
    *out = LoadModelFromMesh(m);
    return true;
}

/* --- B6/#24/#25/#26: contrato fijo §2 (pintura por region, vinilo en
 * carroceria, ruedas de otro coche). Ver include/model.h. --------------- */

/* B2: mesh de carroceria segun el NOMBRE de material del GLB (sin el
 * fallback del mesh mas grande, que en evo9 clasifica el interior de
 * 12.6k tris como carroceria). Devuelve -1 si no hay candidato. */
int ModelBodyMeshNamed(const char *glbPath, const Model *m)
{
    if (m == NULL || m->meshCount <= 0 || glbPath == NULL) return -1;
    char names[16][32];
    int nm = 0;
    if (!GlbMaterialNames(glbPath, names, 16, &nm)) return -1;
    if (nm != m->materialCount && nm + 1 != m->materialCount) return -1;
    int off = (nm + 1 == m->materialCount) ? 1 : 0;
    int best = -1;
    long bestTris = -1;
    for (int i = 0; i < m->meshCount; i++) {
        int mi = m->meshMaterial[i] - off;
        if (mi < 0 || mi >= nm) continue;
        if (RegionOfName(names[mi]) != MODEL_REGION_BODY) continue;
        if (m->materials[m->meshMaterial[i]].maps == NULL
            || m->materials[m->meshMaterial[i]].maps[MATERIAL_MAP_ALBEDO].texture.id == 0)
            continue;
        long tris = (long)m->meshes[i].triangleCount;
        if (tris > bestTris) {
            bestTris = tris;
            best = i;
        }
    }
    return best;
}

void ModelSetPaintRegion(int carId, int region, Color c)
{
    if (g_slots == NULL || carId < 0 || carId >= MODEL_COUNT) return;
    ModelSlot *s = &g_slots[carId];
    if (!s->loaded || region < 0 || region >= MODEL_REGION_COUNT) return;
    s->regionCol[region] = c;
    s->regionTouched[region] = true;
    if (region == MODEL_REGION_BODY) {
        s->tint = c;
        snprintf(s->tintName, sizeof(s->tintName), "personalizado");
    }
    snprintf(g_status, sizeof(g_status), "Pintura region %d: (%d,%d,%d)",
             region, c.r, c.g, c.b);
}

/* B1: restaurar una region a su color/material original (la paleta usa
 * indice 0 = "original", y tocar la region con un color ficticio la
 * renderizaria mal: el color {0,0,0,0} de la paleta no es un color). */
void ModelClearPaintRegion(int carId, int region)
{
    if (g_slots == NULL || carId < 0 || carId >= MODEL_COUNT) return;
    ModelSlot *s = &g_slots[carId];
    if (!s->loaded || region < 0 || region >= MODEL_REGION_COUNT) return;
    s->regionCol[region] = WHITE;
    s->regionTouched[region] = false;
    if (region == MODEL_REGION_BODY) {
        int ti = SaveGetCarColor(ModelPathOf(carId));
        s->tint = (ti > 0 && ti < TINT_COUNT) ? kTints[ti] : WHITE;
        snprintf(s->tintName, sizeof(s->tintName), "%s",
                 (ti > 0 && ti < TINT_COUNT) ? kTintNames[ti] : "original");
    }
    snprintf(g_status, sizeof(g_status), "Pintura region %d: original", region);
}

int ModelApplyVinyl(int carId, int vinylId, float escala, int region)
{
    if (g_slots == NULL || carId < 0 || carId >= MODEL_COUNT) return -1;
    ModelSlot *s = &g_slots[carId];
    if (!s->loaded) return -1;
    if (region != MODEL_REGION_BODY) return -2;
    if (!isfinite(escala) || escala <= 0.0f || escala > 4.0f) return -1;
    if (VinylCount() <= 0 && !VinylScan()) return -1;
    if (vinylId < 0 || vinylId >= VinylCount()) return -1;
    /* API de una capa: reemplaza todo por una sola pegatina. */
    VinylClearLayers(&s->vinyl);
    VinylLayer *l = &s->vinyl.lay[0];
    s->vinyl.layCount = 1;
    s->vinyl.active = 0;
    l->decal = vinylId;
    l->x = 0.5f;
    l->y = 0.5f;
    l->scale = escala;
    l->rotSteps = 0;
    l->flipH = false;
    s->vinyl.bodyMeshHint = ModelBodyMeshNamed(g_modelPaths[carId], &s->model);
    if (!VinylEnsureBase(&s->vinyl, &s->model)) return -1;
    VinylBake(&s->vinyl, &s->model);
    snprintf(g_status, sizeof(g_status), "Vinilo %s en carroceria (esc %.2f)",
             VinylNameOf(vinylId), escala);
    return 0;
}

int ModelSetWheelFrom(int carId, int srcCarId, int wheelSet)
{
    if (g_slots == NULL || carId < 0 || carId >= MODEL_COUNT
        || srcCarId < 0 || srcCarId >= MODEL_COUNT) return -1;
    ModelSlot *d = &g_slots[carId];
    ModelSlot *s = &g_slots[srcCarId];
    if (!d->loaded) return -1;
    if (wheelSet <= 0 || srcCarId == carId || !s->loaded || !s->hasWheels
        || !d->hasWheels) {
        for (int k = 0; k < d->wheelCount && k < CAR_MAX_WHEEL_MESHES; k++) {
            if (d->wheelShared[k]) {
                d->wheelM[k].meshes = NULL;
                d->wheelM[k].meshMaterial = NULL;
            }
            d->wheelShared[k] = false;
            d->wheelOff[k] = (Vector3) { 0, 0, 0 };
        }
        ModelSplitWheels(d);
        snprintf(g_status, sizeof(g_status), "Ruedas originales restauradas");
        return (wheelSet <= 0) ? 0 : -1;
    }
    int n = d->wheelCount < s->wheelCount ? d->wheelCount : s->wheelCount;
    if (n <= 0) return -1;
    for (int k = 0; k < d->wheelCount && k < CAR_MAX_WHEEL_MESHES; k++) {
        if (d->wheelShared[k]) {
            d->wheelM[k].meshes = NULL;
            d->wheelM[k].meshMaterial = NULL;
            d->wheelShared[k] = false;
        } else {
            MemFree(d->wheelM[k].meshes);
            MemFree(d->wheelM[k].meshMaterial);
        }
        d->wheelOff[k] = (Vector3) { 0, 0, 0 };
        d->wheelM[k] = (Model) { 0 };
    }
    for (int k = 0; k < n; k++) {
        Vector3 dstCtr = d->wheelCtr[k];
        d->wheelM[k] = s->wheelM[k];
        d->wheelShared[k] = true;
        d->wheelCtr[k] = s->wheelCtr[k];
        d->wheelOff[k] = (Vector3) { dstCtr.x - s->wheelCtr[k].x,
                                     dstCtr.y - s->wheelCtr[k].y,
                                     dstCtr.z - s->wheelCtr[k].z };
    }
    d->hasWheels = true;
    snprintf(g_status, sizeof(g_status), "Ruedas de %s montadas (%d esquinas)",
             ModelDisplayName(srcCarId), n);
    return 0;
}

/* ---- C7 (infra): anclas por coche para el pipeline Wings->juego --------
 * Puntos derivados del bbox del GLB (deterministas por coche): morro -Z,
 * cola +Z (ModelSplitWheels clasifica wheelFront con cz<0), ancho X, alto Y.
 * No tocan geometria; el receptor de piezas del admin coloca cada modelo
 * en pos con su normal outward y la transformacion mundial la pone el
 * draw del coche (main.c). */
const char *ModelAnchorName(int anchor)
{
    switch (anchor) {
    case CAR_ANCHOR_FRONT: return "parachoques-delantero";
    case CAR_ANCHOR_REAR: return "parachoques-trasero";
    case CAR_ANCHOR_LEFT: return "aleta-izquierda";
    case CAR_ANCHOR_RIGHT: return "aleta-derecha";
    case CAR_ANCHOR_ROOF: return "techo";
    case CAR_ANCHOR_HOOD: return "capo";
    default: return "?";
    }
}

bool ModelAnchorGet(const ModelSlot *slot, int anchor, ModelAnchor *out)
{
    if (slot == 0 || !slot->loaded || out == 0 ||
        anchor < 0 || anchor >= CAR_ANCHOR_COUNT) return false;
    BoundingBox bb = GetModelBoundingBox(slot->model);
    float len = bb.max.z - bb.min.z;
    float wid = bb.max.x - bb.min.x;
    float hgt = bb.max.y - bb.min.y;
    if (len < 1e-4f || wid < 1e-4f || hgt < 1e-4f) return false;
    float cx = 0.5f * (bb.min.x + bb.max.x);
    float cz = 0.5f * (bb.min.z + bb.max.z);
    float bumperY = bb.min.y + 0.30f * hgt;
    float fenderY = bb.min.y + 0.48f * hgt;
    float fenderZ = bb.min.z + 0.32f * len;
    switch (anchor) {
    case CAR_ANCHOR_FRONT:
        out->pos = (Vector3) { cx, bumperY, bb.min.z + 0.02f * len };
        out->normal = (Vector3) { 0.0f, 0.0f, -1.0f };
        break;
    case CAR_ANCHOR_REAR:
        out->pos = (Vector3) { cx, bumperY, bb.max.z - 0.02f * len };
        out->normal = (Vector3) { 0.0f, 0.0f, 1.0f };
        break;
    case CAR_ANCHOR_LEFT:
        out->pos = (Vector3) { bb.min.x + 0.06f * wid, fenderY, fenderZ };
        out->normal = (Vector3) { -1.0f, 0.0f, 0.0f };
        break;
    case CAR_ANCHOR_RIGHT:
        out->pos = (Vector3) { bb.max.x - 0.06f * wid, fenderY, fenderZ };
        out->normal = (Vector3) { 1.0f, 0.0f, 0.0f };
        break;
    case CAR_ANCHOR_ROOF:
        out->pos = (Vector3) { cx, bb.max.y, cz - 0.05f * len };
        out->normal = (Vector3) { 0.0f, 1.0f, 0.0f };
        break;
    case CAR_ANCHOR_HOOD:
        out->pos = (Vector3) { cx, bb.max.y - 0.10f * hgt, bb.min.z + 0.24f * len };
        out->normal = (Vector3) { 0.0f, 1.0f, 0.0f };
        break;
    default:
        return false;
    }
    return true;
}
