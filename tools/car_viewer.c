#define _POSIX_C_SOURCE 200809L

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_MODELOS 256
#define PALETA_N 10

typedef struct {
    char pack[64];
    char nombre[128];
    char ruta[512];
} ItemLista;

static ItemLista g_items[MAX_MODELOS];
static int g_cantidad = 0;
static int g_actual = -1;
static Model g_modelo;
static bool g_cargado = false;
static int g_tris = 0;
static int g_verts = 0;
static char g_dims[128] = "-";

static const Color PALETA[PALETA_N] = {
    { 235, 235, 235, 255 }, { 200, 60, 60, 255 },  { 60, 110, 220, 255 },
    { 70, 170, 80, 255 },   { 235, 200, 60, 255 }, { 235, 130, 40, 255 },
    { 80, 200, 200, 255 },  { 180, 90, 220, 255 }, { 40, 40, 48, 255 },
    { 245, 245, 245, 255 },
};
static int g_colorIdx = 0;

static bool g_autorota = true;
static bool g_wire = false;
static float g_yaw = 0.0f;
static float g_orbitaYaw = 0.9f;
static float g_orbitaPitch = 0.45f;
static float g_dist = 8.0f;

static int CmpItems(const void *a, const void *b) {
    return strcmp(((const ItemLista *)a)->ruta, ((const ItemLista *)b)->ruta);
}

static void Escanear(const char *base) {
    FilePathList lista = LoadDirectoryFilesEx(base, ".glb", true);
    for (unsigned int i = 0; i < lista.count && g_cantidad < MAX_MODELOS; i++) {
        const char *ruta = lista.paths[i];
        ItemLista *it = &g_items[g_cantidad];
        memset(it, 0, sizeof(ItemLista));
        const char *rel = ruta;
        if (strlen(ruta) > strlen(base) && strncmp(ruta, base, strlen(base)) == 0)
            rel = ruta + strlen(base) + 1;
        const char *slash = strchr(rel, '/');
        size_t n = slash ? (size_t)(slash - rel) : strlen(rel);
        if (n >= sizeof(it->pack)) n = sizeof(it->pack) - 1;
        memcpy(it->pack, rel, n);
        const char *fname = GetFileName(ruta);
        snprintf(it->nombre, sizeof(it->nombre), "%.*s", (int)(strlen(fname) - 4), fname);
        snprintf(it->ruta, sizeof(it->ruta), "%s", ruta);
        g_cantidad++;
    }
    UnloadDirectoryFiles(lista);
    qsort(g_items, (size_t)g_cantidad, sizeof(ItemLista), CmpItems);
}

static void DescargarActual(void) {
    if (g_cargado) {
        UnloadModel(g_modelo);
        g_cargado = false;
    }
}

static void CargarActual(void) {
    DescargarActual();
    if (g_actual < 0 || g_actual >= g_cantidad) return;
    g_modelo = LoadModel(g_items[g_actual].ruta);
    if (g_modelo.meshCount == 0) {
        TraceLog(LOG_WARNING, "No se pudo cargar: %s", g_items[g_actual].ruta);
        return;
    }
    g_cargado = true;
    g_tris = 0;
    g_verts = 0;
    for (int i = 0; i < g_modelo.meshCount; i++) {
        g_tris += g_modelo.meshes[i].triangleCount;
        g_verts += g_modelo.meshes[i].vertexCount;
    }
    BoundingBox bb = GetModelBoundingBox(g_modelo);
    float dx = bb.max.x - bb.min.x;
    float dy = bb.max.y - bb.min.y;
    float dz = bb.max.z - bb.min.z;
    snprintf(g_dims, sizeof(g_dims), "%.2f x %.2f x %.2f", dx, dy, dz);
    float maxDim = fmaxf(dx, fmaxf(dy, dz));
    float s = maxDim > 0.0f ? 4.0f / maxDim : 1.0f;
    float cx = (bb.min.x + bb.max.x) * 0.5f;
    float cz = (bb.min.z + bb.max.z) * 0.5f;
    g_modelo.transform = MatrixMultiply(MatrixScale(s, s, s),
                                        MatrixTranslate(-cx, -bb.min.y, -cz));
    Color tinte = PALETA[g_colorIdx];
    for (int i = 0; i < g_modelo.materialCount; i++)
        g_modelo.materials[i].maps[MATERIAL_MAP_DIFFUSE].color = tinte;
}

static void AplicarTinte(Color c) {
    if (!g_cargado) return;
    for (int i = 0; i < g_modelo.materialCount; i++)
        g_modelo.materials[i].maps[MATERIAL_MAP_DIFFUSE].color = c;
}

static void CamaraOrbital(Camera3D *cam) {
    Vector2 delta = GetMouseDelta();
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        g_orbitaYaw -= delta.x * 0.005f;
        g_orbitaPitch += delta.y * 0.005f;
        if (g_orbitaPitch > 1.5f) g_orbitaPitch = 1.5f;
        if (g_orbitaPitch < 0.05f) g_orbitaPitch = 0.05f;
    }
    g_dist -= GetMouseWheelMove() * 0.8f;
    if (g_dist < 3.0f) g_dist = 3.0f;
    if (g_dist > 30.0f) g_dist = 30.0f;
    cam->position.x = g_dist * cosf(g_orbitaPitch) * sinf(g_orbitaYaw);
    cam->position.y = g_dist * sinf(g_orbitaPitch);
    cam->position.z = g_dist * cosf(g_orbitaPitch) * cosf(g_orbitaYaw);
    cam->target = (Vector3){ 0.0f, 0.8f, 0.0f };
    cam->up = (Vector3){ 0.0f, 1.0f, 0.0f };
}

int main(int argc, char **argv) {
    const char *base = argc > 1 ? argv[1] : "assets/cars_packs";
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "1th-finishline - visor de packs de coches");
    SetTargetFPS(60);

    Escanear(base);
    if (g_cantidad > 0) {
        g_actual = 0;
        CargarActual();
    }

    for (int i = 0; i < g_cantidad; i++)
        printf("[%3d] %-12s %s\n", i, g_items[i].pack, g_items[i].nombre);
    printf("Total: %d modelos de %s\n", g_cantidad, base);

    Camera3D cam = { 0 };
    cam.fovy = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_KP_6)) {
            if (g_cantidad > 0) {
                g_actual = (g_actual + 1) % g_cantidad;
                CargarActual();
            }
        }
        if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_KP_4)) {
            if (g_cantidad > 0) {
                g_actual = (g_actual - 1 + g_cantidad) % g_cantidad;
                CargarActual();
            }
        }
        int salto = 0;
        if (IsKeyPressed(KEY_PAGE_UP)) salto = 1;
        if (IsKeyPressed(KEY_PAGE_DOWN)) salto = -1;
        if (salto != 0 && g_cantidad > 0) {
            int idx = g_actual + salto;
            while (idx >= 0 && idx < g_cantidad &&
                   strcmp(g_items[idx].pack, g_items[g_actual].pack) == 0)
                idx += salto;
            if (idx >= 0 && idx < g_cantidad) {
                g_actual = idx;
                CargarActual();
            }
        }
        if (IsKeyPressed(KEY_SPACE)) g_autorota = !g_autorota;
        if (IsKeyPressed(KEY_C)) {
            g_colorIdx = (g_colorIdx + 1) % PALETA_N;
            AplicarTinte(PALETA[g_colorIdx]);
        }
        if (IsKeyPressed(KEY_W)) {
            g_wire = !g_wire;
            if (g_wire) rlEnableWireMode();
            else rlDisableWireMode();
        }
        if (IsKeyPressed(KEY_F12)) {
            mkdir("build", 0755);
            mkdir("build/shots", 0755);
            FilePathList shot = LoadDirectoryFilesEx("build/shots", ".png", false);
            char ruta[128];
            snprintf(ruta, sizeof(ruta), "build/shots/%s_%03d.png", g_items[g_actual].nombre,
                     (int)shot.count);
            UnloadDirectoryFiles(shot);
            TakeScreenshot(ruta);
            TraceLog(LOG_WARNING, "Captura: %s", ruta);
        }
        if (g_autorota) g_yaw += GetFrameTime() * 0.8f;

        CamaraOrbital(&cam);

        BeginDrawing();
        ClearBackground((Color){ 38, 40, 48, 255 });
        BeginMode3D(cam);
        DrawGrid(20, 1.0f);
        if (g_cargado) DrawModel(g_modelo, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
        EndMode3D();

        DrawRectangle(0, 0, 1280, 28, (Color){ 20, 20, 26, 220 });
        if (g_cantidad > 0 && g_actual >= 0) {
            DrawText(TextFormat("[%d/%d]  %s / %s", g_actual + 1, g_cantidad,
                                g_items[g_actual].pack, g_items[g_actual].nombre),
                     12, 7, 18, RAYWHITE);
            DrawText(TextFormat("tris: %d   verts: %d   bbox: %s", g_tris, g_verts, g_dims),
                     700, 7, 16, (Color){ 200, 200, 210, 255 });
        } else {
            DrawText("Sin modelos: pasa la carpeta como argumento (ej: assets/cars_packs)",
                     12, 7, 18, ORANGE);
        }
        DrawRectangle(0, 692, 1280, 28, (Color){ 20, 20, 26, 220 });
        DrawText(
            "IZQ/DER o TAB: coche   PG-UP/PG-DN: pack   arrastrar: orbitar   rueda: zoom   "
            "ESPACIO: rotar   C: color   W: wire   F12: captura   ESC: salir",
            12, 699, 16, (Color){ 170, 170, 180, 255 });
        EndDrawing();
    }

    DescargarActual();
    CloseWindow();
    return 0;
}
