/* vrm_viewer — visor de personajes VRM (M1 de ALFA-PENDIENTES).
   Estilo car_viewer/carsnap: lista de los .vrm de assets/characters, camara
   orbital, suelo/grid, vistas fijas y capturas PNG.

   Modos:
     vrm_viewer                    — interactivo (orbita, navegar, capturar)
     vrm_viewer --snap <outdir>    — batch: 4 vistas por modelo -> PNG
     vrm_viewer <archivo.vrm>      — un solo modelo en interactivo

   Teclas interactivo:
     [1] frontal  [2] lateral  [3] trasera  [4] 3/4  [5] orbita libre
     [A/D] o [izq/der] cambiar modelo   [F] captura 4 vistas del modelo
     [W] wireframe   [ESC] salir

   RLSW (sandbox): screenshots salen invertidos en Y -> se corrigen al vuelo
   (ver docs/TECNICAS.md). El canal R/B de texturas se ve intercambiado solo
   en el sandbox; en la maquina del admin los colores son correctos. */
#define _POSIX_C_SOURCE 200809L

#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include "anim_vrm.h"
#include "vrm_loader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#define MAX_VRM 64
#define BAR_H 150
/* raylib define MAX_MATERIAL_MAPS solo en rmodels.c (12); el array de maps
   de Material se asigna siempre con ese tamaño. */
#define VRM_MAX_MATERIAL_MAPS 12

typedef struct {
    char ruta[512];
    char nombre[160];
    long sizeBytes;
    int meshes, verts, tris;
    BoundingBox bb;
    bool ok;
} VrmItem;

static VrmItem g_items[MAX_VRM];
static int g_n = 0;
static int g_actual = 0;
static Model g_modelo;
static bool g_cargado = false;

static float g_orbitYaw = 0.9f;
static float g_orbitPitch = 0.35f;
static float g_dist = 4.0f;
static int g_vista = 5; /* 5 = orbita libre */
static bool g_wire = false;

/* M2: reproduccion de clips .anim (recurso externo, sin tocar los .vrm) */
#define MAX_CLIPS 64
static VrmClip g_clips[MAX_CLIPS];
static char g_clipNombres[MAX_CLIPS][128];
static int g_clipN = 0;
static int g_clipActual = -1;
static VrmPlayer g_player;
static ModelAnimation g_anim;
static bool g_animValido = false;
static float g_relojAnim = 0.0f;
static bool g_play = true;
static const char *g_bonemap = 0;
static float g_poseT = -1.0f;

static void CargarClips(const char *dir)
{
    FilePathList lista = LoadDirectoryFilesEx(dir, ".anim", false);
    for (unsigned int i = 0; i < lista.count && g_clipN < MAX_CLIPS; i++) {
        if (VrmClipLoad(lista.paths[i], &g_clips[g_clipN])) {
            snprintf(g_clipNombres[g_clipN], sizeof(g_clipNombres[0]), "%s",
                     GetFileName(lista.paths[i]));
            g_clipN++;
        } else {
            TraceLog(LOG_WARNING, "clip ilegible: %s", lista.paths[i]);
        }
    }
    UnloadDirectoryFiles(lista);
}

static void RebindAnim(Model *m)
{
    if (g_animValido) {
        VrmModelAnimUnload(&g_anim);
        g_animValido = false;
    }
    if (g_clipActual < 0) return;
    int mapped = VrmPlayerBind(&g_player, &g_clips[g_clipActual], m, g_bonemap);
    if (mapped <= 0) {
        TraceLog(LOG_WARNING, "sin mapeo de huesos (mapeados=%d)", mapped);
        return;
    }
    g_animValido = VrmPlayerBuildAnim(&g_player, m, &g_anim);
    g_relojAnim = 0.0f;
    TraceLog(LOG_WARNING, "clip %s: %d/%d huesos mapeados", g_clipNombres[g_clipActual],
             mapped, VRM_CLIP_BONES);
}

static int CmpItems(const void *a, const void *b)
{
    return strcmp(((const VrmItem *)a)->ruta, ((const VrmItem *)b)->ruta);
}

static void Escanear(const char *base)
{
    FilePathList lista = LoadDirectoryFilesEx(base, ".vrm", true);
    for (unsigned int i = 0; i < lista.count && g_n < MAX_VRM; i++) {
        VrmItem *it = &g_items[g_n];
        memset(it, 0, sizeof(*it));
        snprintf(it->ruta, sizeof(it->ruta), "%s", lista.paths[i]);
        snprintf(it->nombre, sizeof(it->nombre), "%s", GetFileName(lista.paths[i]));
        it->sizeBytes = (long)GetFileLength(lista.paths[i]);
        g_n++;
    }
    UnloadDirectoryFiles(lista);
    qsort(g_items, (size_t)g_n, sizeof(VrmItem), CmpItems);
}

static void CargarActual(void)
{
    if (g_cargado) {
        /* UnloadModel NO libera las texturas de los materiales (contrato de
           raylib: "the user is responsible"); en RLSW el pool es de 128
           texturas (RLSW_MAX_TEXTURES) y cada VRM sube ~50 (albedo/normal/
           emissive por material, sin deduplicar), asi que al segundo modelo
           del ciclo/batch el pool se agota y todo lo demas carga sin
           texturas (gris plano). Liberar los maps a mano antes de
           UnloadModel (que solo hace RL_FREE de maps: nunca UnloadMaterial
           aqui, seria doble free). */
        for (int i = 0; i < g_modelo.materialCount; i++) {
            if (g_modelo.materials[i].maps == NULL) continue;
            for (int k = 0; k < VRM_MAX_MATERIAL_MAPS; k++) {
                unsigned int texId = g_modelo.materials[i].maps[k].texture.id;
                if (texId != 0 && texId != rlGetTextureIdDefault())
                    rlUnloadTexture(texId);
            }
        }
        UnloadModel(g_modelo);
        g_cargado = false;
    }
    VrmItem *it = &g_items[g_actual];
    g_modelo = VrmLoadModel(it->ruta);
    if (g_modelo.meshCount > 0) {
        g_cargado = true;
        it->ok = true;
        it->meshes = g_modelo.meshCount;
        it->verts = 0;
        it->tris = 0;
        for (int k = 0; k < g_modelo.meshCount; k++) {
            it->verts += g_modelo.meshes[k].vertexCount;
            it->tris += g_modelo.meshes[k].triangleCount;
        }
        it->bb = GetModelBoundingBox(g_modelo);
    } else {
        it->ok = false;
        TraceLog(LOG_WARNING, "VRM ilegible: %s", it->ruta);
    }
    RebindAnim(&g_modelo);
}

static Vector3 CentroBB(void)
{
    BoundingBox bb = g_items[g_actual].bb;
    return (Vector3){ (bb.min.x + bb.max.x) * 0.5f,
                      (bb.min.y + bb.max.y) * 0.5f,
                      (bb.min.z + bb.max.z) * 0.5f };
}

static float AlturaBB(void)
{
    BoundingBox bb = g_items[g_actual].bb;
    return bb.max.y - bb.min.y;
}

static Camera3D CamaraVista(int vista)
{
    Vector3 ctr = CentroBB();
    float h = AlturaBB();
    float d = (g_dist > 0.05f) ? h * g_dist : h * 4.0f;
    float dy = h * 0.12f;
    Camera3D cam = { 0 };
    cam.fovy = 40.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    cam.up = (Vector3){ 0, 1, 0 };
    cam.target = ctr;
    /* VRM estandar mira a -Z (como el juego: forward = -Z). */
    switch (vista) {
    case 1: cam.position = (Vector3){ ctr.x, ctr.y + dy, ctr.z - d }; break;   /* frontal */
    case 2: cam.position = (Vector3){ ctr.x - d, ctr.y + dy, ctr.z }; break;   /* lateral */
    case 3: cam.position = (Vector3){ ctr.x, ctr.y + dy, ctr.z + d }; break;   /* trasera */
    case 4: cam.position = (Vector3){ ctr.x - d * 0.7f, ctr.y + dy + d * 0.25f,
                                      ctr.z - d * 0.7f }; break;               /* 3/4 */
    default: {
        float cy = cosf(g_orbitPitch), sy = sinf(g_orbitPitch);
        cam.position = (Vector3){ ctr.x + d * cy * sinf(g_orbitYaw),
                                  ctr.y + dy + d * sy,
                                  ctr.z - d * cy * cosf(g_orbitYaw) };
        break;
    }
    }
    return cam;
}

/* NOTA: sin correccion flip-Y. Con GL real (Xorg+llvmpipe en sandbox, o la
   GPU del admin) TakeScreenshot sale derecho; el flip era un parche del
   renderer RLSW de sesiones sin GLX (ver docs/TECNICAS.md). */

static const char *NombreVista(int v)
{
    switch (v) {
    case 1: return "front";
    case 2: return "side";
    case 3: return "rear";
    case 4: return "34";
    default: return "orbit";
    }
}

static void SnapVista(const char *dir, const char *name, int vista)
{
    Camera3D cam = CamaraVista(vista);
    BeginDrawing();
    ClearBackground((Color){ 72, 82, 96, 255 });
    BeginMode3D(cam);
    DrawGrid(40, 1.0f);
    if (g_cargado)
        DrawModel(g_modelo, (Vector3){ 0, -g_items[g_actual].bb.min.y, 0 }, 1.0f, WHITE);
    EndMode3D();
    const char *labels[6] = { "", "FRONTAL (VRM mira a -Z)", "LATERAL",
                              "TRASERA", "3/4", "ORBITA" };
    DrawText(labels[vista], 12, 10, 20, RAYWHITE);
    EndDrawing();
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s_%s.png", dir, name, NombreVista(vista));
    TakeScreenshot(path);
}

/* --- UI inferior --------------------------------------------------------- */

static void DibujarBarra(void)
{
    int w = GetScreenWidth(), h = GetScreenHeight();
    int y0 = h - BAR_H;
    DrawRectangle(0, y0, w, BAR_H, (Color){ 18, 18, 24, 230 });
    VrmItem *it = &g_items[g_actual];
    char linea[512];
    DrawText(it->nombre, 12, y0 + 10, 22, RAYWHITE);
    snprintf(linea, sizeof(linea), "%d/%d  %.1f MB", g_actual + 1, g_n,
             (double)it->sizeBytes / (1024.0 * 1024.0));
    DrawText(linea, w - 180, y0 + 10, 20, LIME);
    if (g_cargado) {
        snprintf(linea, sizeof(linea),
                 "meshes=%d  verts=%d  tris=%d  alto=%.2f m",
                 it->meshes, it->verts, it->tris, (double)AlturaBB());
        DrawText(linea, 12, y0 + 42, 20, LIME);
        snprintf(linea, sizeof(linea),
                 "bb min=(%.2f %.2f %.2f) max=(%.2f %.2f %.2f)",
                 (double)it->bb.min.x, (double)it->bb.min.y, (double)it->bb.min.z,
                 (double)it->bb.max.x, (double)it->bb.max.y, (double)it->bb.max.z);
        DrawText(linea, 12, y0 + 68, 20, SKYBLUE);
    } else {
        DrawText("MODELO ILEGIBLE (revisar gzip/GLB)", 12, y0 + 42, 20, RED);
    }
    if (g_clipActual >= 0 && g_clipN > 0) {
        snprintf(linea, sizeof(linea), "clip: %s  t=%.1f  [P]sig [ESPACIO]pausa",
                 g_clipNombres[g_clipActual], (double)g_relojAnim);
        DrawText(linea, 12, y0 + 84, 20, GOLD);
    }
    snprintf(linea, sizeof(linea),
             "[1]front [2]lat [3]rear [4]34 [5]orbita [A/D] modelo [F] snap 4 vistas [W] wire");
    DrawText(linea, 12, y0 + 100, 18, GRAY);
    snprintf(linea, sizeof(linea), "vista=%d dist=%.1f yaw=%.2f pitch=%.2f",
             g_vista, (double)g_dist, (double)g_orbitYaw, (double)g_orbitPitch);
    DrawText(linea, 12, y0 + 124, 18, GRAY);
}

static void Snap4Vistas(const char *dir)
{
    mkdir(dir, 0755);
    const char *base = GetFileName(g_items[g_actual].ruta);
    char name[192];
    snprintf(name, sizeof(name), "%s", base);
    for (int v = 1; v <= 4; v++) SnapVista(dir, name, v);
    TraceLog(LOG_INFO, "capturas de %s en %s", name, dir);
}

int main(int argc, char **argv)
{
    const char *base = "assets/characters";
    const char *single = 0;
    const char *snapDir = 0;
    const char *animFile = 0;
    bool batch = false;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--snap") == 0 && i + 1 < argc) {
            batch = true;
            snapDir = argv[++i];
        } else if (strcmp(argv[i], "--base") == 0 && i + 1 < argc) {
            base = argv[++i];
        } else if (strcmp(argv[i], "--anim") == 0 && i + 1 < argc) {
            animFile = argv[++i];
        } else if (strcmp(argv[i], "--frametime") == 0 && i + 1 < argc) {
            g_poseT = (float)atof(argv[++i]);
        } else {
            single = argv[i];
        }
    }

    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(960, 620, "vrm_viewer");

    if (single) {
        g_n = 1;
        memset(&g_items[0], 0, sizeof(VrmItem));
        snprintf(g_items[0].ruta, sizeof(g_items[0].ruta), "%s", single);
        snprintf(g_items[0].nombre, sizeof(g_items[0].nombre), "%s", GetFileName(single));
        g_items[0].sizeBytes = (long)GetFileLength(single);
    } else {
        Escanear(base);
    }
    if (g_n == 0) {
        TraceLog(LOG_ERROR, "sin modelos .vrm en %s", base);
        CloseWindow();
        return 1;
    }
    CargarActual();
    if (animFile) {
        if (VrmClipLoad(animFile, &g_clips[0])) {
            snprintf(g_clipNombres[0], sizeof(g_clipNombres[0]), "%s", GetFileName(animFile));
            g_clipN = 1;
            g_clipActual = 0;
            RebindAnim(&g_modelo);
        } else {
            TraceLog(LOG_ERROR, "clip ilegible: %s", animFile);
        }
    } else if (DirectoryExists("assets/animations")) {
        CargarClips("assets/animations");
        if (g_clipN > 0) {
            g_clipActual = 0;
            RebindAnim(&g_modelo);
        }
    }

    if (batch) {
        for (int i = 0; i < g_n; i++) {
            g_actual = i;
            CargarActual();
            if (g_poseT >= 0.0f && g_clipActual >= 0 && animFile) {
                VrmClip *c = &g_clips[g_clipActual];
                g_relojAnim = g_poseT * (float)c->frameCount;
                UpdateModelAnimation(g_modelo, g_anim, g_relojAnim);
                const char *nm = GetFileName(g_items[i].ruta);
                SnapVista(snapDir, nm, 4);
                TraceLog(LOG_WARNING, "pose capturada: %s t=%.2f", nm, (double)g_relojAnim);
            } else {
                Snap4Vistas(snapDir);
            }
        }
        CloseWindow();
        return 0;
    }

    SetTargetFPS(30);
    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
            g_actual = (g_actual + 1) % g_n;
            CargarActual();
        }
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
            g_actual = (g_actual + g_n - 1) % g_n;
            CargarActual();
        }
        for (int v = 1; v <= 5; v++)
            if (IsKeyPressed(KEY_ONE + (v - 1))) g_vista = v;
        if (IsKeyPressed(KEY_W)) g_wire = !g_wire;
        if (IsKeyPressed(KEY_F)) Snap4Vistas("docs/verificacion/vrm");
        if (IsKeyDown(KEY_J)) g_orbitYaw -= 0.03f;
        if (IsKeyDown(KEY_L)) g_orbitYaw += 0.03f;
        if (IsKeyDown(KEY_I)) g_orbitPitch -= 0.02f;
        if (IsKeyDown(KEY_K)) g_orbitPitch += 0.02f;
        if (IsKeyDown(KEY_UP)) g_dist -= 0.04f;
        if (IsKeyDown(KEY_DOWN)) g_dist += 0.04f;
        if (IsKeyPressed(KEY_P) && g_clipN > 0) {
            g_clipActual = (g_clipActual + 1) % g_clipN;
            RebindAnim(&g_modelo);
        }
        if (IsKeyPressed(KEY_SPACE) && g_clipActual >= 0) g_play = !g_play;
        if (g_dist < 1.0f) g_dist = 1.0f;
        if (g_dist > 14.0f) g_dist = 14.0f;
        if (g_orbitPitch < -0.2f) g_orbitPitch = -0.2f;
        if (g_orbitPitch > 1.4f) g_orbitPitch = 1.4f;

        if (g_animValido && g_play && g_clipActual >= 0) {
            VrmClip *c = &g_clips[g_clipActual];
            g_relojAnim += GetFrameTime() * (float)c->fps;
            if (g_relojAnim >= (float)c->frameCount) g_relojAnim = 0.0f;
            UpdateModelAnimation(g_modelo, g_anim, g_relojAnim);
        }
        Camera3D cam = CamaraVista(g_vista);
        BeginDrawing();
        ClearBackground((Color){ 72, 82, 96, 255 });
        BeginMode3D(cam);
        DrawGrid(40, 1.0f);
        if (g_cargado) {
            if (g_wire) {
                for (int k = 0; k < g_modelo.meshCount; k++)
                    DrawMesh(g_modelo.meshes[k], g_modelo.materials[g_modelo.meshMaterial[k]],
                             MatrixTranslate(0, -g_items[g_actual].bb.min.y, 0));
            } else {
                DrawModel(g_modelo, (Vector3){ 0, -g_items[g_actual].bb.min.y, 0 }, 1.0f, WHITE);
            }
        }
        EndMode3D();
        DibujarBarra();
        EndDrawing();
    }
    if (g_animValido) VrmModelAnimUnload(&g_anim);
    if (g_cargado) UnloadModel(g_modelo);
    for (int i = 0; i < g_clipN; i++) VrmClipUnload(&g_clips[i]);
    CloseWindow();
    return 0;
}
