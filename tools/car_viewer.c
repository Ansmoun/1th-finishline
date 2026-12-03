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
    int tris;
    int verts;
    int meshes;
    int mats;
    int tex;
    long sizeBytes;
    BoundingBox bb;
} ItemLista;

static ItemLista g_items[MAX_MODELOS];
static int g_cantidad = 0;
static int g_actual = -1;
static Model g_modelo;
static bool g_cargado = false;

static const Color PALETA[PALETA_N] = {
    { 235, 235, 235, 255 }, { 200, 60, 60, 255 },  { 60, 110, 220, 255 },
    { 70, 170, 80, 255 },   { 235, 200, 60, 255 }, { 235, 130, 40, 255 },
    { 80, 200, 200, 255 },  { 180, 90, 220, 255 }, { 40, 40, 48, 255 },
    { 245, 245, 245, 255 },
};
static int g_colorIdx = 0;

static bool g_autorota = true;
static bool g_wire = false;
static bool g_panel = true;
static float g_yaw = 0.0f;
static float g_orbitaYaw = 0.9f;
static float g_orbitaPitch = 0.45f;
static float g_dist = 8.0f;

static int CmpItems(const void *a, const void *b) {
    return strcmp(((const ItemLista *)a)->ruta, ((const ItemLista *)b)->ruta);
}

static long FileSizeKB(const char *ruta) {
    struct stat st;
    if (stat(ruta, &st) != 0) return 0;
    return (long)(st.st_size / 1024);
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
        snprintf(it->nombre, sizeof(it->nombre), "%s", fname);
        snprintf(it->ruta, sizeof(it->ruta), "%s", ruta);
        it->sizeBytes = FileSizeKB(ruta) * 1024;
        g_cantidad++;
    }
    UnloadDirectoryFiles(lista);
    qsort(g_items, (size_t)g_cantidad, sizeof(ItemLista), CmpItems);
}

static void AnalizarTodos(void) {
    for (int i = 0; i < g_cantidad; i++) {
        ItemLista *it = &g_items[i];
        Model m = LoadModel(it->ruta);
        if (m.meshCount == 0) {
            it->tris = -1;
            continue;
        }
        it->meshes = m.meshCount;
        it->mats = m.materialCount;
        it->tex = 0;
        for (int k = 0; k < m.materialCount; k++)
            if (m.materials[k].maps[MATERIAL_MAP_DIFFUSE].texture.id > 0) it->tex++;
        it->tris = 0;
        it->verts = 0;
        for (int k = 0; k < m.meshCount; k++) {
            it->tris += m.meshes[k].triangleCount;
            it->verts += m.meshes[k].vertexCount;
        }
        it->bb = GetModelBoundingBox(m);
        UnloadModel(m);
    }
}

static void GenerarInforme(const char *base) {
    mkdir("build", 0755);
    FILE *f = fopen("build/cars_report.txt", "w");
    if (!f) {
        TraceLog(LOG_WARNING, "No se pudo abrir build/cars_report.txt");
        return;
    }
    fprintf(f, "INFORME DE PACKS DE COCHES - base: %s\n", base);
    fprintf(f, "Formato: [indice] pack/archivo | tris | verts | meshes | mats | tex | KB | bbox (x,y,z)\n\n");
    for (int i = 0; i < g_cantidad; i++) {
        ItemLista *it = &g_items[i];
        fprintf(f, "[%3d] %s/%s\n", i, it->pack, it->nombre);
        if (it->tris < 0) {
            fprintf(f, "      ERROR: modelo ilegible\n\n");
            continue;
        }
        fprintf(f, "      tris: %d   verts: %d   meshes: %d   mats: %d   tex: %d   peso: %ld KB\n",
                it->tris, it->verts, it->meshes, it->mats, it->tex, it->sizeBytes / 1024);
        fprintf(f, "      bbox: %.2f x %.2f x %.2f\n\n",
                it->bb.max.x - it->bb.min.x, it->bb.max.y - it->bb.min.y,
                it->bb.max.z - it->bb.min.z);
    }
    fclose(f);
    printf("Informe completo en build/cars_report.txt (%d modelos)\n", g_cantidad);
    for (int i = 0; i < g_cantidad; i++) {
        ItemLista *it = &g_items[i];
        if (it->tris < 0) {
            printf("[%3d] %-12s %-40s ILEGIBLE\n", i, it->pack, it->nombre);
            continue;
        }
        printf("[%3d] %-12s %-40s tris=%-6d verts=%-7d mats=%d tex=%d %ldKB\n",
               i, it->pack, it->nombre, it->tris, it->verts, it->mats, it->tex,
               it->sizeBytes / 1024);
    }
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
    BoundingBox bb = g_items[g_actual].bb;
    float dx = bb.max.x - bb.min.x;
    float dy = bb.max.y - bb.min.y;
    float dz = bb.max.z - bb.min.z;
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

static void DibujarPanel(void) {
    if (!g_panel || g_actual < 0) return;
    ItemLista *it = &g_items[g_actual];
    DrawRectangle(0, 28, 470, 208, (Color){ 12, 12, 18, 210 });
    DrawRectangleLinesEx((Rectangle){ 0, 28, 470, 208 }, 1, (Color){ 90, 90, 110, 255 });
    Color titulo = (Color){ 120, 220, 140, 255 };
    Color dato = (Color){ 210, 210, 220, 255 };
    Color etiqueta = (Color){ 150, 150, 165, 255 };
    DrawText(TextFormat("[%d/%d]", g_actual + 1, g_cantidad), 12, 38, 22, titulo);
    DrawText(TextFormat("%s", it->nombre), 90, 38, 22, titulo);
    DrawText(TextFormat("pack:   %s", it->pack), 12, 66, 18, dato);
    DrawText(TextFormat("ruta:   %s", it->ruta), 12, 88, 18, dato);
    DrawText(TextFormat("tris: %d      verts: %d", it->tris, it->verts), 12, 114, 18, dato);
    DrawText(TextFormat("meshes: %d    materiales: %d    con textura: %d",
                        it->meshes, it->mats, it->tex), 12, 136, 18, dato);
    DrawText(TextFormat("peso: %ld KB", it->sizeBytes / 1024), 12, 158, 18, dato);
    DrawText(TextFormat("bbox: %.2f x %.2f x %.2f  (largo x alto x ancho)",
                        it->bb.max.x - it->bb.min.x, it->bb.max.y - it->bb.min.y,
                        it->bb.max.z - it->bb.min.z), 12, 180, 18, dato);
    DrawText("F2: panel", 12, 204, 16, etiqueta);
    if (it->tris < 0) DrawText("MODELO ILEGIBLE", 12, 226, 20, RED);
}

int main(int argc, char **argv) {
    const char *base = argc > 1 ? argv[1] : "assets/cars_packs";
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "1th-finishline - visor de packs de coches");
    SetTargetFPS(60);

    Escanear(base);
    AnalizarTodos();
    if (g_cantidad > 0) {
        g_actual = 0;
        CargarActual();
    }
    GenerarInforme(base);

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
        if (IsKeyPressed(KEY_F2)) g_panel = !g_panel;
        if (IsKeyPressed(KEY_F12)) {
            mkdir("build", 0755);
            mkdir("build/shots", 0755);
            FilePathList shot = LoadDirectoryFilesEx("build/shots", ".png", false);
            char ruta[256];
            snprintf(ruta, sizeof(ruta), "build/shots/%03d_%s.png", g_actual + 1,
                     g_items[g_actual].nombre);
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

        DibujarPanel();
        DrawRectangle(0, 0, 1280, 28, (Color){ 20, 20, 26, 220 });
        if (g_cantidad > 0 && g_actual >= 0) {
            DrawText(TextFormat("[%d/%d]  %s/%s", g_actual + 1, g_cantidad,
                                g_items[g_actual].pack, g_items[g_actual].nombre),
                     12, 7, 18, RAYWHITE);
            DrawText("build/cars_report.txt tiene la lista completa", 700, 7, 16,
                     (Color){ 200, 200, 210, 255 });
        } else {
            DrawText("Sin modelos: pasa la carpeta como argumento (ej: assets/cars_packs)",
                     12, 7, 18, ORANGE);
        }
        DrawRectangle(0, 692, 1280, 28, (Color){ 20, 20, 26, 220 });
        DrawText(
            "IZQ/DER o TAB: coche   PG-UP/PG-DN: pack   arrastrar: orbitar   rueda: zoom   "
            "ESPACIO: rotar   C: color   W: wire   F2: telemetria   F12: captura   ESC: salir",
            12, 699, 16, (Color){ 170, 170, 180, 255 });
        EndDrawing();
    }

    DescargarActual();
    CloseWindow();
    return 0;
}
