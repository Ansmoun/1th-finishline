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
#define NOTA_MAX 190
#define BARRA_H 170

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

static char g_veredicto[MAX_MODELOS];
static char g_notas[MAX_MODELOS][NOTA_MAX];
static bool g_editando = false;
static char g_buffer[NOTA_MAX];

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
        snprintf(it->nombre, sizeof(it->nombre), "%s", GetFileName(ruta));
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

static const char *TextoVeredicto(int i) {
    if (g_veredicto[i] == 1) return "PASA";
    if (g_veredicto[i] == 2) return "NO PASA";
    return "-";
}

static void EscribirVeredictos(void) {
    mkdir("build", 0755);
    FILE *f = fopen("build/cars_verdicts.txt", "w");
    if (!f) {
        TraceLog(LOG_ERROR, "No se pudo escribir build/cars_verdicts.txt");
        return;
    }
    for (int i = 0; i < g_cantidad; i++) {
        if (g_veredicto[i] == 0) continue;
        fprintf(f, "%s/%s\t%s\t%s\n", g_items[i].pack, g_items[i].nombre,
                TextoVeredicto(i), g_notas[i]);
    }
    fclose(f);
}

static void CargarVeredictos(void) {
    FILE *f = fopen("build/cars_verdicts.txt", "r");
    if (!f) return;
    char linea[512];
    while (fgets(linea, sizeof(linea), f)) {
        char clave[196] = "";
        char v[8] = "";
        char nota[NOTA_MAX] = "";
        int leidos = sscanf(linea, "%195[^\t]\t%7s\t%189[^\n]", clave, v, nota);
        if (leidos < 2) continue;
        int idx = -1;
        for (int i = 0; i < g_cantidad; i++) {
            size_t lp = strlen(g_items[i].pack);
            if (strncmp(clave, g_items[i].pack, lp) != 0 || clave[lp] != '/') continue;
            if (strcmp(clave + lp + 1, g_items[i].nombre) != 0) continue;
            idx = i;
            break;
        }
        if (idx < 0) continue;
        if (strcmp(v, "PASA") == 0) g_veredicto[idx] = 1;
        else if (strcmp(v, "NO") == 0) g_veredicto[idx] = 2;
        if (leidos >= 3) {
            char *p = nota;
            while (*p == ' ' || *p == '\t') p++;
            snprintf(g_notas[idx], NOTA_MAX, "%s", p);
        }
    }
    fclose(f);
}

static void GenerarInforme(const char *base) {
    mkdir("build", 0755);
    FILE *f = fopen("build/cars_report.txt", "w");
    if (!f) {
        TraceLog(LOG_ERROR, "No se pudo abrir build/cars_report.txt");
        return;
    }
    fprintf(f, "INFORME DE PACKS DE COCHES - base: %s\n", base);
    fprintf(f, "Formato: [indice] pack/archivo + telemetria + dictamen + nota\n\n");
    for (int i = 0; i < g_cantidad; i++) {
        ItemLista *it = &g_items[i];
        fprintf(f, "[%3d] %s/%s\n", i, it->pack, it->nombre);
        if (it->tris < 0) {
            fprintf(f, "      ERROR: modelo ilegible\n\n");
            continue;
        }
        fprintf(f, "      tris: %d   verts: %d   meshes: %d   mats: %d   tex: %d   peso: %ld KB\n",
                it->tris, it->verts, it->meshes, it->mats, it->tex, it->sizeBytes / 1024);
        fprintf(f, "      bbox: %.2f x %.2f x %.2f\n",
                it->bb.max.x - it->bb.min.x, it->bb.max.y - it->bb.min.y,
                it->bb.max.z - it->bb.min.z);
        fprintf(f, "      dictamen: %s\n", TextoVeredicto(i));
        if (g_notas[i][0] != '\0') fprintf(f, "      nota: %s\n", g_notas[i]);
        fprintf(f, "\n");
    }
    fclose(f);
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
        TraceLog(LOG_ERROR, "No se pudo cargar: %s", g_items[g_actual].ruta);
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

static void FijarVeredicto(char v) {
    if (g_actual < 0) return;
    if (v == 0) {
        g_veredicto[g_actual] = 0;
        g_notas[g_actual][0] = '\0';
    } else {
        g_veredicto[g_actual] = v;
    }
    EscribirVeredictos();
}

static bool Boton(Rectangle r, const char *txt, bool activo) {
    Vector2 mouse = GetMousePosition();
    bool hover = CheckCollisionPointRec(mouse, r);
    Color fondo = hover ? (Color){ 70, 70, 90, 255 } : (Color){ 45, 45, 58, 255 };
    if (activo) fondo = (Color){ 80, 60, 30, 255 };
    DrawRectangleRec(r, fondo);
    DrawRectangleLinesEx(r, 1, (Color){ 110, 110, 130, 255 });
    int w = MeasureText(txt, 16);
    DrawText(txt, (int)(r.x + (r.width - w) / 2), (int)(r.y + (r.height - 16) / 2), 16, RAYWHITE);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void ManejarTeclado(void) {
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_TAB) || IsKeyPressed(KEY_KP_6)) {
        if (g_cantidad > 0) {
            g_actual = (g_actual + 1) % g_cantidad;
            CargarActual();
        }
        return;
    }
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_KP_4)) {
        if (g_cantidad > 0) {
            g_actual = (g_actual - 1 + g_cantidad) % g_cantidad;
            CargarActual();
        }
        return;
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
        return;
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
    if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_KP_1)) FijarVeredicto(1);
    if (IsKeyPressed(KEY_N) || IsKeyPressed(KEY_KP_2)) FijarVeredicto(2);
    if (IsKeyPressed(KEY_B) || IsKeyPressed(KEY_KP_0)) FijarVeredicto(0);
    if (IsKeyPressed(KEY_ENTER)) {
        g_editando = true;
        snprintf(g_buffer, NOTA_MAX, "%s", g_notas[g_actual]);
    }
    if (IsKeyPressed(KEY_F12)) {
        mkdir("build", 0755);
        mkdir("build/shots", 0755);
        FilePathList shot = LoadDirectoryFilesEx("build/shots", ".png", false);
        char ruta[256];
        snprintf(ruta, sizeof(ruta), "build/shots/%03d_%s.png", g_actual + 1,
                 g_items[g_actual].nombre);
        UnloadDirectoryFiles(shot);
        TakeScreenshot(ruta);
        printf("Captura: %s\n", ruta);
    }
}

static void ManejarEscritura(void) {
    int c = GetCharPressed();
    while (c > 0) {
        if (c >= 32 && c <= 126 && strlen(g_buffer) < NOTA_MAX - 1) {
            int len = (int)strlen(g_buffer);
            g_buffer[len] = (char)c;
            g_buffer[len + 1] = '\0';
        }
        c = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        int len = (int)strlen(g_buffer);
        if (len > 0) g_buffer[len - 1] = '\0';
    }
    if (IsKeyPressed(KEY_ENTER)) {
        snprintf(g_notas[g_actual], NOTA_MAX, "%s", g_buffer);
        EscribirVeredictos();
        g_editando = false;
    }
    if (IsKeyPressed(KEY_ESCAPE)) g_editando = false;
}

static void DibujarBarraInferior(void) {
    int y0 = GetScreenHeight() - BARRA_H;
    int w = GetScreenWidth();
    DrawRectangle(0, y0, w, BARRA_H, (Color){ 14, 14, 20, 235 });
    DrawRectangle(0, y0, w, 2, (Color){ 90, 90, 110, 255 });

    Color etiqueta = (Color){ 150, 150, 165, 255 };
    Color dato = (Color){ 215, 215, 225, 255 };
    Color titulo = (Color){ 120, 220, 140, 255 };

    int colW = w / 4;

    if (g_actual >= 0) {
        ItemLista *it = &g_items[g_actual];
        int x = 12;
        DrawText(TextFormat("[%d/%d]", g_actual + 1, g_cantidad), x, y0 + 10, 22, titulo);
        DrawText(it->nombre, x + 100, y0 + 12, 22, titulo);
        DrawText(TextFormat("pack: %s", it->pack), x, y0 + 44, 18, dato);
        DrawText(TextFormat("ruta: %s", it->ruta), x, y0 + 66, 18, dato);
        if (it->tris < 0) DrawText("MODELO ILEGIBLE", x, y0 + 92, 20, RED);

        x = colW + 12;
        DrawText(TextFormat("tris: %d", it->tris), x, y0 + 10, 18, dato);
        DrawText(TextFormat("verts: %d", it->verts), x, y0 + 32, 18, dato);
        DrawText(TextFormat("meshes: %d", it->meshes), x, y0 + 54, 18, dato);
        DrawText(TextFormat("materiales: %d", it->mats), x, y0 + 76, 18, dato);
        DrawText(TextFormat("con textura: %d", it->tex), x, y0 + 98, 18, dato);

        x = 2 * colW + 12;
        DrawText(TextFormat("peso: %ld KB", it->sizeBytes / 1024), x, y0 + 10, 18, dato);
        DrawText(TextFormat("bbox: %.2f x %.2f x %.2f", it->bb.max.x - it->bb.min.x,
                            it->bb.max.y - it->bb.min.y, it->bb.max.z - it->bb.min.z),
                 x, y0 + 32, 18, dato);
        DrawText("(largo x alto x ancho)", x, y0 + 54, 15, etiqueta);
        DrawText("P/N/B: dictamen   ENTER: nota", x, y0 + 80, 16, etiqueta);
        DrawText("F12 guarda captura del modelo", x, y0 + 102, 16, etiqueta);

        x = 3 * colW + 12;
        Color cv = GRAY;
        if (g_veredicto[g_actual] == 1) cv = (Color){ 110, 230, 130, 255 };
        if (g_veredicto[g_actual] == 2) cv = (Color){ 240, 110, 110, 255 };
        DrawText(TextFormat("DICTAMEN: %s", TextoVeredicto(g_actual)), x, y0 + 10, 20, cv);

        if (g_editando) {
            int cursor = ((int)(GetTime() * 2.0)) % 2 == 0;
            DrawText(TextFormat("nota: %s%s", g_buffer, cursor ? "_" : ""),
                     x, y0 + 40, 18, (Color){ 240, 220, 120, 255 });
        } else if (g_notas[g_actual][0] != '\0') {
            DrawText("nota:", x, y0 + 40, 18, etiqueta);
            DrawText(g_notas[g_actual], x + 52, y0 + 40, 18, dato);
        } else {
            DrawText("nota: (vacia)", x, y0 + 40, 18, etiqueta);
        }

        Rectangle bp = { (float)(x), (float)(y0 + 70), 130, 30 };
        Rectangle bn = { (float)(x + 140), (float)(y0 + 70), 150, 30 };
        Rectangle bb = { (float)(x + 300), (float)(y0 + 70), 120, 30 };
        Rectangle be = { (float)(x), (float)(y0 + 108), 130, 30 };
        if (Boton(bp, "PASA [P]", g_veredicto[g_actual] == 1)) FijarVeredicto(1);
        if (Boton(bn, "NO PASA [N]", g_veredicto[g_actual] == 2)) FijarVeredicto(2);
        if (Boton(bb, "BORRA [B]", false)) FijarVeredicto(0);
        if (Boton(be, g_editando ? "LISTO [ENTER]" : "EDITAR NOTA", g_editando)) {
            if (g_editando) {
                snprintf(g_notas[g_actual], NOTA_MAX, "%s", g_buffer);
                EscribirVeredictos();
                g_editando = false;
            } else {
                g_editando = true;
                snprintf(g_buffer, NOTA_MAX, "%s", g_notas[g_actual]);
            }
        }
    }

    int yf = GetScreenHeight() - 24;
    DrawText(
        "IZQ/DER o TAB: coche   PG-UP/PG-DN: pack   arrastrar: orbitar   rueda: zoom   "
        "ESPACIO: rotar   C: color   W: wire   ESC: salir", 12, yf, 15,
        (Color){ 170, 170, 180, 255 });
    DrawText("build/cars_report.txt = informe   build/cars_verdicts.txt = dictamenes guardados",
             w - 560, yf, 15, (Color){ 140, 140, 155, 255 });
}

int main(int argc, char **argv) {
    const char *base = argc > 1 ? argv[1] : "assets/cars_packs";
    SetTraceLogLevel(LOG_ERROR);
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "1th-finishline - visor de packs de coches");
    SetTargetFPS(60);

    Escanear(base);
    AnalizarTodos();
    CargarVeredictos();
    if (g_cantidad > 0) {
        g_actual = 0;
        CargarActual();
    }
    GenerarInforme(base);

    printf("Informe completo en build/cars_report.txt (%d modelos)\n", g_cantidad);
    for (int i = 0; i < g_cantidad; i++) {
        ItemLista *it = &g_items[i];
        if (it->tris < 0) {
            printf("[%3d] %-12s %-40s ILEGIBLE\n", i, it->pack, it->nombre);
            continue;
        }
        printf("[%3d] %-12s %-40s tris=%-6d verts=%-7d mats=%d tex=%d %ldKB  %s %s\n",
               i, it->pack, it->nombre, it->tris, it->verts, it->mats, it->tex,
               it->sizeBytes / 1024, TextoVeredicto(i), g_notas[i]);
    }

    Camera3D cam = { 0 };
    cam.fovy = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose()) {
        if (g_actual >= 0) {
            if (g_editando) ManejarEscritura();
            else ManejarTeclado();
        }
        if (g_autorota) g_yaw += GetFrameTime() * 0.8f;

        CamaraOrbital(&cam);

        BeginDrawing();
        ClearBackground((Color){ 38, 40, 48, 255 });
        BeginMode3D(cam);
        DrawGrid(20, 1.0f);
        if (g_cargado) DrawModel(g_modelo, (Vector3){ 0, 0, 0 }, 1.0f, WHITE);
        EndMode3D();

        DrawRectangle(0, 0, GetScreenWidth(), 28, (Color){ 20, 20, 26, 220 });
        if (g_cantidad > 0 && g_actual >= 0) {
            DrawText(TextFormat("%s/%s", g_items[g_actual].pack, g_items[g_actual].nombre),
                     12, 7, 18, RAYWHITE);
        } else {
            DrawText("Sin modelos: pasa la carpeta como argumento (ej: assets/cars_packs)",
                     12, 7, 18, ORANGE);
        }
        DibujarBarraInferior();
        EndDrawing();
    }

    EscribirVeredictos();
    DescargarActual();
    CloseWindow();
    return 0;
}
