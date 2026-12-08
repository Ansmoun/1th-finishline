#define _POSIX_C_SOURCE 200809L
#include "vinyl.h"
#include "model.h"
#include "save.h"
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

static char s_files[VINYL_MAX_FILES][VINYL_MAX_NAME];
static char s_paths[VINYL_MAX_FILES][VINYL_MAX_PATH];
static Image s_imgs[VINYL_MAX_FILES];
static bool s_loaded[VINYL_MAX_FILES];
static bool HasImgExt(const char *name)
{
    const char *exts[] = { ".png", ".jpg", ".jpeg", ".bmp", ".qoi" };
    for (int i = 0; i < 5; i++) {
        const char *dot = strrchr(name, '.');
        if (dot && strcmp(dot, exts[i]) == 0) return true;
    }
    return false;
}

static bool s_shop[VINYL_MAX_FILES];   /* del catalogo integrado (tienda) */
static int s_count = 0;
static char s_dir[PATH_MAX] = "";

/* A4 (#31): precio por categoria del catalogo integrado. */
static int ShopPrecio(const char *name)
{
    static const struct { const char *cat; int precio; } kTabla[] = {
        { "llama", 700 }, { "kamon", 600 }, { "tribal", 500 },
        { "sol", 450 }, { "racing", 400 }, { "franjas", 350 },
        { "rayo", 300 },
    };
    for (int i = 0; i < (int)(sizeof(kTabla) / sizeof(kTabla[0])); i++) {
        size_t n = strlen(kTabla[i].cat);
        if (strncmp(name, kTabla[i].cat, n) == 0 && name[n] == '_')
            return kTabla[i].precio;
    }
    return 400;
}

static void ShopScanDir(const char *dir, bool shop)
{
    DIR *d = opendir(dir);
    if (d == NULL) return;
    struct dirent *e;
    while ((e = readdir(d)) != NULL && s_count < VINYL_MAX_FILES) {
        if (e->d_name[0] == '.' || !HasImgExt(e->d_name)) continue;
        bool dup = false;
        for (int i = 0; i < s_count; i++)
            if (strcmp(s_files[i], e->d_name) == 0) { dup = true; break; }
        if (dup) continue;
        snprintf(s_files[s_count], VINYL_MAX_NAME, "%.*s",
                 VINYL_MAX_NAME - 1, e->d_name);
        snprintf(s_paths[s_count], VINYL_MAX_PATH, "%.*s/%.*s",
                 VINYL_MAX_PATH - VINYL_MAX_NAME - 1, dir,
                 VINYL_MAX_NAME - 1, e->d_name);
        s_shop[s_count] = shop;
        s_count++;
    }
    closedir(d);
}

bool VinylScan(void)
{
    s_count = 0;
    s_dir[0] = '\0';
    const char *env = getenv("VINYL_DIR");
    char cand[4][PATH_MAX];
    int ncand = 0;
    if (env && env[0]) snprintf(cand[ncand++], PATH_MAX, "%s", env);
    char exeDir[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", exeDir, sizeof(exeDir) - 1);
    if (n > 0) {
        exeDir[n] = '\0';
        char *slash = strrchr(exeDir, '/');
        if (slash) *slash = '\0';
        snprintf(cand[ncand++], PATH_MAX, "%.*s/vinilos",
                 (int)sizeof(cand[0]) - 9, exeDir);
    }
    snprintf(cand[ncand++], PATH_MAX, "vinilos");
    const char *home = getenv("HOME");
    if (home && home[0])
        snprintf(cand[ncand++], PATH_MAX,
                 "%s/.local/share/1th-finishline/vinilos", home);

    /* PNGs propios del jugador primero (gratis, como siempre). */
    for (int c = 0; c < ncand && s_count == 0; c++) {
        int before = s_count;
        ShopScanDir(cand[c], false);
        if (s_count > before)
            snprintf(s_dir, sizeof(s_dir), "%.*s", (int)sizeof(s_dir) - 1, cand[c]);
    }

    /* A4 (#31): catalogo integrado de la tienda (assets/vinilos), despues
       de los del jugador; se marca por archivo para la compra en garage. */
    char catalogo[2][PATH_MAX];
    int ncat = 0;
    snprintf(catalogo[ncat++], PATH_MAX, "assets/vinilos");
    if (n > 0)
        snprintf(catalogo[ncat++], PATH_MAX, "%.*s/../assets/vinilos",
                 (int)sizeof(catalogo[0]) - 24, exeDir);
    for (int c = 0; c < ncat; c++)
        ShopScanDir(catalogo[c], true);

    return s_count > 0;
}

/* A4 (#31): API de tienda para la galeria del garage. */
bool VinylEsTienda(int i)
{
    return i >= 0 && i < s_count && s_shop[i];
}

int VinylPrecio(int i)
{
    if (!VinylEsTienda(i)) return 0;
    return ShopPrecio(s_files[i]);
}

const char *VinylCatOf(int i)
{
    if (i < 0 || i >= s_count) return "-";
    static char cat[VINYL_MAX_NAME];
    snprintf(cat, sizeof(cat), "%s", s_files[i]);
    char *guion = strchr(cat, '_');
    if (guion) *guion = '\0';
    return cat;
}

static const char *OwnKey(int i)
{
    static char k[VINYL_MAX_NAME + 16];
    snprintf(k, sizeof(k), "vinylown:%.47s", s_files[i]);
    return k;
}

bool VinylComprado(int i)
{
    if (!VinylEsTienda(i)) return true;
    return SaveGetOptionInt(OwnKey(i), 0) != 0;
}

bool VinylComprar(int i)
{
    if (!VinylEsTienda(i) || VinylComprado(i)) return true;
    int precio = ShopPrecio(s_files[i]);
    if (SaveGetMoney() < precio) return false;
    SaveAddMoney(-precio);
    SaveSetOptionInt(OwnKey(i), 1);
    return true;
}

int VinylCount(void) { return s_count; }

const char *VinylNameOf(int i)
{
    if (i < 0 || i >= s_count) return NULL;
    return s_files[i];
}

const char *VinylDir(void) { return s_dir; }

/* Textura de previsualizacion del decal i (sin transform): copia
   reescalada a <=256 px, subida a GPU una vez y cacheada; select.c la
   dibuja como miniatura en el panel (los PNG del usuario pueden ser
   enormes: no subir sin reescalar). */
Texture2D VinylGetTexture(int i)
{
    static Texture2D s_tex[VINYL_MAX_FILES];
    static bool s_tried[VINYL_MAX_FILES];
    if (i < 0 || i >= s_count) return (Texture2D){ 0 };
    if (!s_tried[i]) {
        s_tried[i] = true;
        if (!s_loaded[i]) {
            s_imgs[i] = LoadImage(s_paths[i]);
            s_loaded[i] = true;
        }
        if (s_imgs[i].data != NULL) {
            Image pv = ImageCopy(s_imgs[i]);
            int mx = pv.width > pv.height ? pv.width : pv.height;
            if (mx > 256) {
                float k = 256.0f / (float)mx;
                ImageResize(&pv, (int)(pv.width * k), (int)(pv.height * k));
            }
            s_tex[i] = LoadTextureFromImage(pv);
            UnloadImage(pv);
        }
    }
    return s_tex[i];
}

static Image *VinylDecalImg(int i, int rotSteps, bool flipH)
{
    static Image rotCache[VINYL_MAX_FILES][4][2];
    static bool rotTried[VINYL_MAX_FILES][4][2];
    if (i < 0 || i >= s_count) return NULL;
    if (!rotTried[i][rotSteps][flipH ? 1 : 0]) {
        rotTried[i][rotSteps][flipH ? 1 : 0] = true;
        if (!s_loaded[i]) {
            s_imgs[i] = LoadImage(s_paths[i]);
            s_loaded[i] = true;
            if (s_imgs[i].data == NULL) return NULL;
            int mx = s_imgs[i].width > s_imgs[i].height
                         ? s_imgs[i].width : s_imgs[i].height;
            if (mx > 1024) {
                float k = 1024.0f / (float)mx;
                ImageResize(&s_imgs[i],
                            (int)((float)s_imgs[i].width * k),
                            (int)((float)s_imgs[i].height * k));
            }
            if (s_imgs[i].width < 1 || s_imgs[i].height < 1) return NULL;
        }
        Image v = ImageCopy(s_imgs[i]);
        if (flipH) ImageFlipHorizontal(&v);
        if (rotSteps > 0) ImageRotate(&v, rotSteps * 90);
        rotCache[i][rotSteps][flipH ? 1 : 0] = v;
    }
    Image *img = &rotCache[i][rotSteps][flipH ? 1 : 0];
    return (img->data != NULL) ? img : NULL;
}

void VinylInit(VinylState *v)
{
    memset(v, 0, sizeof(*v));
    v->decal = -1;
    v->bodyMeshHint = -1;
    v->x = 0.5f;
    v->y = 0.5f;
    v->scale = 0.35f;
}

/* Material de carroceria: el del mesh con mas vertices que tenga albedo
   con textura (body domina sobre glass/interior/rines en los GLB).
   EXCEPCION sr_hr (export de Stunt Rally): su malla de mas vertices es el
   interior con textura PLANA blanca y casi no se ve (129/63319 px en
   probe); el shell visible es la 2a (tex con detalle). Si la textura del
   candidato es de un solo color plano se salta: un vinilo alli seria
   invisible. Fallback: la de mas verts si todas fueran planas. */
static bool TexIsFlat(Texture2D tex)
{
    if (tex.width <= 8 && tex.height <= 8) return true;
    Image img = LoadImageFromTexture(tex);
    if (img.data == NULL) return true;
    int n = GetPixelDataSize(img.width, img.height, img.format);
    unsigned char *d = (unsigned char *)img.data;
    bool flat = true;
    for (int i = 4; i < n; i++) {
        if (d[i] != d[i % 4]) { flat = false; break; }
    }
    UnloadImage(img);
    return flat;
}

bool VinylEnsureBase(VinylState *v, Model *m)
{
    if (v->hasBase) return true;
    int best = -1, bestVerts = -1;
    int fallback = -1, fallbackVerts = -1;
    /* B2: hint del mesh de carroceria por nombre de material GLB
     * (ModelBodyMeshNamed, vive en v->bodyMeshHint); la heuristica
     * antigua de "mesh mayor" elegia el interior en evo9 (12.6k tris)
     * y el vinilo no se veia por fuera. */
    if (v->bodyMeshHint >= 0 && v->bodyMeshHint < m->meshCount) {
        int mi = m->meshMaterial[v->bodyMeshHint];
        /* Sin exigir !TexIsFlat: la textura del body puede ser un color
         * solido y el vinilo se hornea igual de bien sobre ella. */
        if (mi >= 0 && mi < m->materialCount && m->materials[mi].maps != NULL
            && m->materials[mi].maps[MATERIAL_MAP_ALBEDO].texture.id != 0)
            best = mi;
    }
    for (int i = 0; best < 0 && i < m->meshCount; i++) {
        int mi = m->meshMaterial[i];
        if (mi < 0 || mi >= m->materialCount) continue;
        if (m->materials[mi].maps == NULL) continue;
        if (m->materials[mi].maps[MATERIAL_MAP_ALBEDO].texture.id == 0) continue;
        if (m->meshes[i].vertexCount > fallbackVerts) {
            fallbackVerts = m->meshes[i].vertexCount;
            fallback = mi;
        }
        if (m->meshes[i].vertexCount > bestVerts
            && !TexIsFlat(m->materials[mi].maps[MATERIAL_MAP_ALBEDO].texture)) {
            bestVerts = m->meshes[i].vertexCount;
            best = mi;
        }
    }
    if (best < 0) best = fallback;
    if (best < 0) return false;
    Texture2D tex = m->materials[best].maps[MATERIAL_MAP_ALBEDO].texture;
    v->base = LoadImageFromTexture(tex);
    if (v->base.data == NULL) return false;
    v->bodyMat = best;
    v->hasBase = true;
    v->hasCanvas = false;
    return true;
}

static void VinylUpload(VinylState *v, Model *m)
{
    Texture2D *tex = &m->materials[v->bodyMat].maps[MATERIAL_MAP_ALBEDO].texture;
    if (tex->id == 0) return;
    if (tex->format == v->canvas.format && tex->width == v->canvas.width
        && tex->height == v->canvas.height) {
        UpdateTexture(*tex, v->canvas.data);
        /* B2: verificar que el update llego al sampler. El renderer por
         * software (RLSW) no lo refleja (UpdateTexture no-op, readback
         * sigue devolviendo la base): recargar la textura entera. */
        Image rb = LoadImageFromTexture(*tex);
        if (rb.data != NULL) {
            int n = GetPixelDataSize(rb.width, rb.height, rb.format);
            int nc = GetPixelDataSize(v->canvas.width, v->canvas.height,
                                      v->canvas.format);
            bool ok = (n == nc)
                   && (memcmp(rb.data, v->canvas.data, (size_t)n) == 0);
            UnloadImage(rb);
            if (ok) return;
        } else {
            return;
        }
    }
    UnloadTexture(*tex);
    *tex = LoadTextureFromImage(v->canvas);
}

void VinylBake(VinylState *v, Model *m)
{
    if (!v->hasBase && !VinylEnsureBase(v, m)) return;
    if (v->decal < 0 || v->decal >= s_count) {
        if (v->hasCanvas) {
            UnloadImage(v->canvas);
            v->hasCanvas = false;
        }
        Texture2D *tex = &m->materials[v->bodyMat].maps[MATERIAL_MAP_ALBEDO].texture;
        if (tex->format == v->base.format && tex->width == v->base.width
            && tex->height == v->base.height)
            UpdateTexture(*tex, v->base.data);
        else {
            UnloadTexture(*tex);
            *tex = LoadTextureFromImage(v->base);
        }
        snprintf(v->name, sizeof(v->name), "ninguno");
        return;
    }

    Image *d = VinylDecalImg(v->decal, v->rotSteps, v->flipH);
    if (d == NULL) return;
    if (v->hasCanvas) UnloadImage(v->canvas);
    v->canvas = ImageCopy(v->base);
    v->hasCanvas = true;

    float aspect = ((d->height > 0) && (d->width > 0))
                       ? (float)d->height / (float)d->width : 0.5f;
    float dw = v->scale * (float)v->canvas.width;
    float dh = dw * aspect;
    float dx0 = v->x * (float)v->canvas.width - 0.5f * dw;
    float dy0 = v->y * (float)v->canvas.height - 0.5f * dh;
    /* ImageDrawImagePro no recorta rects fuera del canvas: recortamos a mano.
       Guardas: un rect degenerado (<1 px entero o no finito) hace que raylib
       pida dimensiones basura (>2GB) y muere con SIGFPE en el resize. */
    if (!isfinite(dw) || !isfinite(dh) || !isfinite(dx0) || !isfinite(dy0)
        || dw < 1.0f || dh < 1.0f) {
        fprintf(stderr, "VINYL: rect degenerado (dw=%.2f dh=%.2f), bake saltado\n", dw, dh);
        return;
    }
    float cx0 = (dx0 < 0.0f) ? 0.0f : dx0;
    float cy0 = (dy0 < 0.0f) ? 0.0f : dy0;
    float cx1 = dx0 + dw; if (cx1 > (float)v->canvas.width) cx1 = (float)v->canvas.width;
    float cy1 = dy0 + dh; if (cy1 > (float)v->canvas.height) cy1 = (float)v->canvas.height;
    if ((int)cx1 > (int)cx0 && (int)cy1 > (int)cy0) {
        float u0 = (cx0 - dx0) / dw, v0 = (cy0 - dy0) / dh;
        float u1 = (cx1 - dx0) / dw, v1 = (cy1 - dy0) / dh;
        ImageDrawImagePro(&v->canvas, *d,
                          (Rectangle){ u0 * (float)d->width, v0 * (float)d->height,
                                       (u1 - u0) * (float)d->width,
                                       (v1 - v0) * (float)d->height },
                          (Rectangle){ cx0, cy0, cx1 - cx0, cy1 - cy0 },
                          (Vector2){ 0, 0 }, 0.0f, WHITE);
    }
    VinylUpload(v, m);
    snprintf(v->name, sizeof(v->name), "%s", s_files[v->decal]);
}

void VinylCycle(VinylState *v, Model *m)
{
    if (s_count <= 0 && !VinylScan()) return;
    /* El ciclo rapido (V / garage) solo recorre lo que se puede poner:
       los propios del jugador, el catalogo YA COMPRADO y el vacio. */
    for (int k = 0; k <= s_count; k++) {
        v->decal++;
        if (v->decal >= s_count) v->decal = -1;
        if (v->decal < 0 || VinylComprado(v->decal)) break;
    }
    if (v->decal >= 0 && !VinylComprado(v->decal)) v->decal = -1;
    VinylBake(v, m);
}

void VinylRestore(VinylState *v, Model *m, const char *carId)
{
    if (!carId || v->decal >= 0) return;
    char png[VINYL_MAX_NAME];
    float x, y, sc;
    int rot, flip;
    if (!SaveGetCarVinyl(carId, png, sizeof(png), &x, &y, &sc, &rot, &flip)) return;
    if (s_count <= 0 && !VinylScan()) return;
    int idx = -1;
    for (int i = 0; i < s_count; i++) {
        if (strcmp(s_files[i], png) == 0) { idx = i; break; }
    }
    if (idx < 0) return;
    v->decal = idx;
    v->x = x;
    v->y = y;
    v->scale = (sc > 0.01f) ? sc : 0.35f;
    v->rotSteps = rot & 3;
    v->flipH = (flip != 0);
    v->bodyMeshHint = ModelBodyMeshNamed(carId, m);
    if (VinylEnsureBase(v, m)) VinylBake(v, m);
}

void VinylUnload(VinylState *v)
{
    if (v->hasBase) UnloadImage(v->base);
    if (v->hasCanvas) UnloadImage(v->canvas);
    v->hasBase = false;
    v->hasCanvas = false;
    v->decal = -1;
}

void VinylHandleInput(VinylState *v, Model *m)
{
    if (!v->editMode) return;
    bool changed = false;
    if (IsKeyPressed(KEY_V)) { VinylCycle(v, m); return; }
    if (IsKeyDown(KEY_LEFT))  { v->x -= 0.15f * GetFrameTime(); changed = true; }
    if (IsKeyDown(KEY_RIGHT)) { v->x += 0.15f * GetFrameTime(); changed = true; }
    if (IsKeyDown(KEY_UP))    { v->y -= 0.15f * GetFrameTime(); changed = true; }
    if (IsKeyDown(KEY_DOWN))  { v->y += 0.15f * GetFrameTime(); changed = true; }
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_KP_ADD)) {
        v->scale *= 1.0f + 0.8f * GetFrameTime(); changed = true;
    }
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_KP_SUBTRACT)) {
        v->scale /= 1.0f + 0.8f * GetFrameTime(); changed = true;
    }
    if (v->scale < 0.02f) v->scale = 0.02f;
    if (v->scale > 3.0f) v->scale = 3.0f;
    if (v->x < -1.0f) v->x = -1.0f;
    if (v->x > 2.0f) v->x = 2.0f;
    if (v->y < -1.0f) v->y = -1.0f;
    if (v->y > 2.0f) v->y = 2.0f;
    if (IsKeyPressed(KEY_R)) { v->rotSteps = (v->rotSteps + 1) & 3; changed = true; }
    if (IsKeyPressed(KEY_F)) { v->flipH = !v->flipH; changed = true; }
    if (changed) {
        if (v->decal < 0) v->decal = 0;
        VinylBake(v, m);
    }
}
