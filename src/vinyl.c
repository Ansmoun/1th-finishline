#define _POSIX_C_SOURCE 200809L
#include "vinyl.h"
#include "model.h"
#include "paint.h"
#include "save.h"
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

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

/* Renombrado ShakoTan: migra ~/.local/share/1th-finishline/vinilos a
   ~/.local/share/ShakoTan/vinilos sin perder datos del jugador. Si el
   destino ya existe o el origen no existe, no hace nada; si rename
   falla, el dir viejo sigue usable como candidato. */
static void VinylMigrarDir(const char *home)
{
    char nuevo[PATH_MAX], viejo[PATH_MAX], padre[PATH_MAX];
    struct stat st;
    snprintf(nuevo, sizeof(nuevo), "%s/.local/share/ShakoTan/vinilos", home);
    snprintf(viejo, sizeof(viejo), "%s/.local/share/1th-finishline/vinilos", home);
    if (stat(nuevo, &st) == 0) return;
    if (stat(viejo, &st) != 0) return;
    snprintf(padre, sizeof(padre), "%s/.local/share/ShakoTan", home);
    if (mkdir(padre, 0755) != 0 && errno != EEXIST) return;
    (void)rename(viejo, nuevo);
}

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
    if (home && home[0]) {
        VinylMigrarDir(home);
        snprintf(cand[ncand++], PATH_MAX,
                 "%s/.local/share/ShakoTan/vinilos", home);
    }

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
    v->bodyMeshHint = -1;
    v->uploadVerified = 0;
    v->decalScaled.data = NULL;
    v->dsIdx = -1; v->dsRot = -1; v->dsFlip = false;
    v->dsW = v->dsH = 0;
    v->dirtyValid = false;
    v->dirty = (Rectangle){ 0, 0, 0, 0 };
    for (int i = 0; i < VINYL_MAX_LAYERS; i++) {
        v->lay[i].decal = -1;
        v->lay[i].x = 0.5f;
        v->lay[i].y = 0.5f;
        v->lay[i].scale = 0.35f;
        v->lay[i].scaleY = 0.0f;
    }
}

/* ---- Multi-capa (peticion del admin) --------------------------------- */

void VinylClampActive(VinylState *v)
{
    if (v->layCount <= 0) { v->active = 0; return; }
    if (v->active < 0) v->active = 0;
    if (v->active >= v->layCount) v->active = v->layCount - 1;
}

bool VinylAddLayer(VinylState *v, int decal)
{
    if (v->layCount >= VINYL_MAX_LAYERS) return false;
    VinylLayer *l = &v->lay[v->layCount++];
    l->decal = decal;
    l->x = 0.5f;
    l->y = 0.5f;
    l->scale = 0.35f;
    l->scaleY = 0.0f;
    l->rotSteps = 0;
    l->flipH = false;
    v->active = v->layCount - 1;
    return true;
}

void VinylRemoveActive(VinylState *v)
{
    VinylClampActive(v);
    if (v->layCount <= 0) return;
    for (int i = v->active; i < v->layCount - 1; i++)
        v->lay[i] = v->lay[i + 1];
    v->layCount--;
    v->lay[v->layCount].decal = -1;
    VinylClampActive(v);
}

void VinylClearLayers(VinylState *v)
{
    v->layCount = 0;
    v->active = 0;
    for (int i = 0; i < VINYL_MAX_LAYERS; i++) v->lay[i].decal = -1;
}

int VinylPackLayers(const VinylState *v, char *out, int outMax)
{
    if (!out || outMax <= 0) return 0;
    out[0] = '\0';
    int n = 0;
    for (int i = 0; i < v->layCount && i < VINYL_MAX_LAYERS; i++) {
        const VinylLayer *l = &v->lay[i];
        if (l->decal < 0 || l->decal >= s_count) continue;
        float escY = (l->scaleY > 0.0f) ? l->scaleY : 1.0f;
        int w = snprintf(out + n, (size_t)(outMax - n), "%s%.47s|%.3f|%.3f|%.3f|%d|%d|%.3f",
                         (n > 0) ? ";" : "", s_files[l->decal],
                         l->x, l->y, l->scale, l->rotSteps, l->flipH ? 1 : 0,
                         escY);
        if (w < 0 || n + w >= outMax) break;
        n += w;
    }
    return n;
}

int VinylUnpackLayers(VinylState *v, const char *packed)
{
    if (!packed || !packed[0]) return 0;
    VinylClearLayers(v);
    char buf[VINYL_MAX_NAME + 96];
    const char *p = packed;
    while (*p && v->layCount < VINYL_MAX_LAYERS) {
        const char *semi = strchr(p, ';');
        size_t len = semi ? (size_t)(semi - p) : strlen(p);
        if (len >= sizeof(buf)) len = sizeof(buf) - 1;
        memcpy(buf, p, len);
        buf[len] = '\0';
        char name[VINYL_MAX_NAME];
        VinylLayer *l = &v->lay[v->layCount];
        float x = 0.5f, y = 0.5f, sc = 0.35f, escY = 0.0f;
        int rot = 0, flip = 0;
        int nf = sscanf(buf, "%63[^|]|%f|%f|%f|%d|%d|%f",
                        name, &x, &y, &sc, &rot, &flip, &escY);
        if (nf >= 1 && name[0]) {
            int idx = -1;
            for (int i = 0; i < s_count; i++)
                if (strcmp(s_files[i], name) == 0) { idx = i; break; }
            if (idx >= 0) {
                l->decal = idx;
                l->x = x;
                l->y = y;
                l->scale = (sc > 0.01f) ? sc : 0.35f;
                l->scaleY = (nf >= 7 && escY > 0.05f && escY < 8.0f) ? escY : 0.0f;
                l->rotSteps = rot & 3;
                l->flipH = (flip != 0);
                v->layCount++;
            }
        }
        if (!semi) break;
        p = semi + 1;
    }
    VinylClampActive(v);
    return v->layCount;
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
    /* Coches sin NINGUNA textura (todos los materiales de color plano,
       p.ej. s15lp): base solido 256x256 con el color albedo del material
       del mesh de mas vertices; el vinilo se hornea sobre el y la subida
       sustituye la textura 1x1. */
    if (best < 0) {
        int mi = -1, verts = -1;
        for (int i = 0; i < m->meshCount; i++) {
            int k = m->meshMaterial[i];
            if (k < 0 || k >= m->materialCount) continue;
            if (m->materials[k].maps == NULL) continue;
            if (m->meshes[i].vertexCount > verts) {
                verts = m->meshes[i].vertexCount;
                mi = k;
            }
        }
        if (mi < 0) return false;
        v->base = GenImageColor(256, 256,
                                m->materials[mi].maps[MATERIAL_MAP_ALBEDO].color);
        if (v->base.data == NULL) return false;
        v->bodyMat = mi;
        v->hasBase = true;
        v->hasCanvas = false;
        if (v->paintedValid) { UnloadImage(v->painted); v->paintedValid = false; v->painted.data = NULL; }
        if (v->decalScaled.data != NULL) { UnloadImage(v->decalScaled); v->decalScaled.data = NULL; v->dsIdx = -1; }
        v->uploadVerified = 0;
        v->dirtyValid = false;
        return true;
    }
    Texture2D tex = m->materials[best].maps[MATERIAL_MAP_ALBEDO].texture;
    v->base = LoadImageFromTexture(tex);
    if (v->base.data == NULL) return false;
    v->bodyMat = best;
    v->hasBase = true;
    v->hasCanvas = false;
    if (v->paintedValid) { UnloadImage(v->painted); v->paintedValid = false; v->painted.data = NULL; }
    if (v->decalScaled.data != NULL) { UnloadImage(v->decalScaled); v->decalScaled.data = NULL; v->dsIdx = -1; }
    v->uploadVerified = 0;
    v->dirtyValid = false;
    return true;
}

/* Hito 7 (perf): copia de imagen reutilizando la asignacion del destino
   (el editor hornea por frame: malloc/free de ~4 MB por frame fragmenta
   y costo mas que el memcpy). */
static void ImageCopyInPlace(Image *dst, const Image *src)
{
    if (dst->data != NULL && dst->width == src->width
        && dst->height == src->height && dst->format == src->format
        && dst->mipmaps == src->mipmaps) {
        int n = GetPixelDataSize(src->width, src->height, src->format);
        if (dst->data != src->data) memcpy(dst->data, src->data, (size_t)n);
        return;
    }
    if (dst->data != NULL) UnloadImage(*dst);
    *dst = ImageCopy(*src);
}

/* Blit de decal con alfa, muestreo vecino mas cercano. Sustituye a
   ImageDrawImagePro: en raylib master el bucle de pixel a pixel solo
   avanza pSrc/pDst cuando escribe, y el "continue" de los pixeles
   transparentes lo salta; tras el primer pixel transparente los
   punteros se quedan clavados y el resto del decal se lee desde el
   mismo punto (todo alpha=0): el decal no se dibuja. */
static void VinylBlitImage(Image *dst, const Image *src,
                           Rectangle srec, Rectangle drec)
{
    if (dst == NULL || dst->data == NULL || src == NULL || src->data == NULL)
        return;
    int dwi = (int)drec.width, dhi = (int)drec.height;
    if (dwi <= 0 || dhi <= 0 || srec.width <= 0.0f || srec.height <= 0.0f)
        return;
    int dx0 = (int)drec.x, dy0 = (int)drec.y;
    if (dx0 < 0 || dy0 < 0 || dx0 + dwi > dst->width
        || dy0 + dhi > dst->height) return;
    int dStride = GetPixelDataSize(dst->width, 1, dst->format);
    int sStride = GetPixelDataSize(src->width, 1, src->format);
    int dBpp = GetPixelDataSize(1, 1, dst->format);
    int sBpp = GetPixelDataSize(1, 1, src->format);
    float sxStep = srec.width / (float)dwi;
    float syStep = srec.height / (float)dhi;
    for (int y = 0; y < dhi; y++) {
        int sy = (int)(srec.y + ((float)y + 0.5f) * syStep);
        if (sy < 0) sy = 0;
        if (sy >= src->height) sy = src->height - 1;
        const unsigned char *ps = (const unsigned char *)src->data
                                  + (size_t)sy * (size_t)sStride;
        unsigned char *pd = (unsigned char *)dst->data
                            + (size_t)(dy0 + y) * (size_t)dStride
                            + (size_t)dx0 * (size_t)dBpp;
        float sxf = srec.x + 0.5f * sxStep;
        for (int x = 0; x < dwi; x++) {
            int sx = (int)sxf;
            if (sx < 0) sx = 0;
            if (sx >= src->width) sx = src->width - 1;
            Color sc = GetPixelColor(ps + (size_t)sx * (size_t)sBpp,
                                     src->format);
            if (sc.a > 0) {
                Color dc = GetPixelColor(pd, dst->format);
                SetPixelColor(pd, ColorAlphaBlend(dc, sc, WHITE),
                              dst->format);
            }
            pd += dBpp;
            sxf += sxStep;
        }
    }
}

static void VinylUpload(VinylState *v, Model *m, const Rectangle *rect)
{
    Texture2D *tex = &m->materials[v->bodyMat].maps[MATERIAL_MAP_ALBEDO].texture;
    if (tex->id == 0) {
        /* materiales sin textura (color plano, p.ej. s15lp): crearla
           desde el canvas para que el vinilo sea visible */
        *tex = LoadTextureFromImage(v->canvas);
        return;
    }
    if (rect != NULL && tex->format == v->canvas.format
        && tex->width == v->canvas.width && tex->height == v->canvas.height) {
        /* subida parcial (solo el rect sucio): el caso del arrastre */
        UpdateTextureRec(*tex, *rect, v->canvas.data);
        return;
    }
    if (tex->format == v->canvas.format && tex->width == v->canvas.width
        && tex->height == v->canvas.height) {
        /* Hito 7 (perf): la verificacion de B2 (readback de ~2 MB +
           memcmp) se hace UNA vez por textura, no en cada horneado del
           arrastre. Resultado memoizado en uploadVerified. */
        UpdateTexture(*tex, v->canvas.data);
        if (v->uploadVerified > 0) return;
        if (v->uploadVerified < 0) {  /* recarga entera (RLSW) */
            UnloadTexture(*tex);
            *tex = LoadTextureFromImage(v->canvas);
            return;
        }
        Image rb = LoadImageFromTexture(*tex);
        if (rb.data != NULL) {
            int n = GetPixelDataSize(rb.width, rb.height, rb.format);
            int nc = GetPixelDataSize(v->canvas.width, v->canvas.height,
                                      v->canvas.format);
            bool ok = (n == nc)
                   && (memcmp(rb.data, v->canvas.data, (size_t)n) == 0);
            UnloadImage(rb);
            v->uploadVerified = ok ? 1 : -1;
            if (ok) return;
        } else {
            v->uploadVerified = -1;
        }
        /* Readback NULL o no verificado: recargar la textura entera
           (funciona en GL real y en el renderer por software). Antes un
           readback NULL abortaba SIN recargar y el cambio de pintura no
           se veia hasta reiniciar el juego. */
    } else {
        v->uploadVerified = 0;
    }
    UnloadTexture(*tex);
    *tex = LoadTextureFromImage(v->canvas);
}

void VinylBake(VinylState *v, Model *m)
{
    if (!v->hasBase && !VinylEnsureBase(v, m)) return;
    if (v->layCount <= 0 && v->paintIdx[0] <= 0 && v->paintIdx[1] <= 0) {
        if (v->hasCanvas) {
            UnloadImage(v->canvas);
            v->canvas.data = NULL;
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

    /* Hito 7 (perf): la pintura sobre el base solo cambia si cambia la
       pintura o el base; mover/escalar una capa NO la recalcula. */
    bool paintOn = (v->paintIdx[0] > 0 || v->paintIdx[1] > 0);
    if (!paintOn && v->paintedValid) {
        UnloadImage(v->painted);
        v->paintedValid = false;
    }
    if (v->hasCanvas) { UnloadImage(v->canvas); v->canvas.data = NULL; }
    if (paintOn) {
        if (!v->paintedValid) {
            if (v->painted.data != NULL) UnloadImage(v->painted);
            v->painted = ImageCopy(v->base);
            if ((v->paintIdx[0] > 0 || v->paintIdx[1] > 0) && !v->domDone) {
                PaintDominant(&v->base, &v->dom1, &v->dom2);
                v->domDone = true;
            }
            if (v->paintIdx[0] > 0)
                PaintRecolorImage(&v->painted, &v->base, v->dom1,
                                  PaintColor(v->paintIdx[0]), 90.0f);
            if (v->paintIdx[1] > 0)
                PaintRecolorImage(&v->painted, &v->base, v->dom2,
                                  PaintColor(v->paintIdx[1]), 70.0f);
            v->paintedValid = true;
        }
        ImageCopyInPlace(&v->canvas, &v->painted);
    } else {
        ImageCopyInPlace(&v->canvas, &v->base);
    }
    v->hasCanvas = true;

    /* Capas compuestas en orden; la activa es la ultima anadida/editada.
       Hito 7 (perf): el decal se muestrea UNA vez por (decal, tamano,
       rot, espejo); arrastrar la capa no re-muestrea el PNG. */
    Rectangle dirtyNow = { 0, 0, 0, 0 };
    for (int i = 0; i < v->layCount && i < VINYL_MAX_LAYERS; i++) {
        const VinylLayer *l = &v->lay[i];
        if (l->decal < 0 || l->decal >= s_count) continue;
        Image *d = VinylDecalImg(l->decal, l->rotSteps, l->flipH);
        if (d == NULL) continue;
        float aspect = ((d->height > 0) && (d->width > 0))
                           ? (float)d->height / (float)d->width : 0.5f;
        float sy = (l->scaleY > 0.0f) ? l->scaleY : 1.0f;
        float dw = l->scale * (float)v->canvas.width;
        float dh = dw * aspect * sy;
        float dx0 = l->x * (float)v->canvas.width - 0.5f * dw;
        float dy0 = l->y * (float)v->canvas.height - 0.5f * dh;
        /* ImageDrawImagePro no recorta rects fuera del canvas: recortamos a mano.
           Guardas: un rect degenerado (<1 px entero o no finito) hace que raylib
           pida dimensiones basura (>2GB) y muere con SIGFPE en el resize. */
        if (!isfinite(dw) || !isfinite(dh) || !isfinite(dx0) || !isfinite(dy0)
            || dw < 1.0f || dh < 1.0f) {
            fprintf(stderr, "VINYL: rect degenerado (dw=%.2f dh=%.2f), bake saltado\n", dw, dh);
            continue;
        }
        float cx0 = (dx0 < 0.0f) ? 0.0f : dx0;
        float cy0 = (dy0 < 0.0f) ? 0.0f : dy0;
        float cx1 = dx0 + dw; if (cx1 > (float)v->canvas.width) cx1 = (float)v->canvas.width;
        float cy1 = dy0 + dh; if (cy1 > (float)v->canvas.height) cy1 = (float)v->canvas.height;
        if ((int)cx1 > (int)cx0 && (int)cy1 > (int)cy0) {
            /* cache del decal ya escalado al tamano destino */
            int dwi = (int)dw, dhi = (int)dh;
            if (v->decalScaled.data == NULL || v->dsIdx != l->decal
                || v->dsRot != l->rotSteps || v->dsFlip != l->flipH
                || v->dsW != dwi || v->dsH != dhi) {
                if (v->decalScaled.data != NULL) UnloadImage(v->decalScaled);
                v->decalScaled = ImageFromImage(*d, (Rectangle){ 0, 0, (float)d->width, (float)d->height });
                ImageResize(&v->decalScaled, dwi, dhi);
                v->dsIdx = l->decal; v->dsRot = l->rotSteps;
                v->dsFlip = l->flipH; v->dsW = dwi; v->dsH = dhi;
            }
            float u0 = (cx0 - dx0) / dw, v0 = (cy0 - dy0) / dh;
            float u1 = (cx1 - dx0) / dw, v1 = (cy1 - dy0) / dh;
            VinylBlitImage(&v->canvas, &v->decalScaled,
                           (Rectangle){ u0 * (float)v->decalScaled.width,
                                        v0 * (float)v->decalScaled.height,
                                        (u1 - u0) * (float)v->decalScaled.width,
                                        (v1 - v0) * (float)v->decalScaled.height },
                           (Rectangle){ cx0, cy0, cx1 - cx0, cy1 - cy0 });
            /* rect sucio: union de los rects de capa de este horneado */
            Rectangle lr = { cx0, cy0, cx1 - cx0, cy1 - cy0 };
            if (dirtyNow.width <= 0.0f) dirtyNow = lr;
            else {
                float mx0 = (dirtyNow.x < lr.x) ? dirtyNow.x : lr.x;
                float my0 = (dirtyNow.y < lr.y) ? dirtyNow.y : lr.y;
                float mx1 = (dirtyNow.x + dirtyNow.width > lr.x + lr.width)
                                ? dirtyNow.x + dirtyNow.width : lr.x + lr.width;
                float my1 = (dirtyNow.y + dirtyNow.height > lr.y + lr.height)
                                ? dirtyNow.y + dirtyNow.height : lr.y + lr.height;
                dirtyNow = (Rectangle){ mx0, my0, mx1 - mx0, my1 - my0 };
            }
        }
    }
    /* Hito 7 (perf): subir solo el rect sucio (arrastrar) si la textura
       ya esta verificada; union con el rect del horneado anterior para
       borrar la posicion previa de la capa. */
    Rectangle upRect = dirtyNow;
    bool fullUpload = !v->dirtyValid || v->uploadVerified != 1
                      || upRect.width <= 0.0f;
    if (!fullUpload && v->dirty.width > 0.0f) {
        float mx0 = (v->dirty.x < upRect.x) ? v->dirty.x : upRect.x;
        float my0 = (v->dirty.y < upRect.y) ? v->dirty.y : upRect.y;
        float mx1 = (v->dirty.x + v->dirty.width > upRect.x + upRect.width)
                        ? v->dirty.x + v->dirty.width : upRect.x + upRect.width;
        float my1 = (v->dirty.y + v->dirty.height > upRect.y + upRect.height)
                        ? v->dirty.y + v->dirty.height : upRect.y + upRect.height;
        upRect = (Rectangle){ mx0, my0, mx1 - mx0, my1 - my0 };
    }
    VinylUpload(v, m, fullUpload ? NULL : &upRect);
    if (dirtyNow.width > 0.0f) { v->dirty = dirtyNow; v->dirtyValid = true; }
    if (v->layCount > 0 && v->active >= 0 && v->active < v->layCount
        && v->lay[v->active].decal >= 0)
        snprintf(v->name, sizeof(v->name), "%s", s_files[v->lay[v->active].decal]);
    else
        snprintf(v->name, sizeof(v->name), "ninguno");
}

void VinylCycle(VinylState *v, Model *m)
{
    if (s_count <= 0 && !VinylScan()) return;
    /* El ciclo rapido (V / garage) reemplaza la capa ACTIVA; solo recorre
       lo que se puede poner: los propios del jugador, el catalogo YA
       COMPRADO y el vacio. */
    VinylClampActive(v);
    if (v->layCount <= 0) VinylAddLayer(v, -1);
    VinylLayer *l = &v->lay[v->active];
    for (int k = 0; k <= s_count; k++) {
        l->decal++;
        if (l->decal >= s_count) l->decal = -1;
        if (l->decal < 0 || VinylComprado(l->decal)) break;
    }
    if (l->decal >= 0 && !VinylComprado(l->decal)) l->decal = -1;
    if (v->layCount == 1 && l->decal < 0) VinylClearLayers(v);
    VinylBake(v, m);
}

void VinylRestore(VinylState *v, Model *m, const char *carId)
{
    if (!carId || v->layCount > 0) return;
    if (s_count <= 0 && !VinylScan()) return;
    v->bodyMeshHint = ModelBodyMeshNamed(carId, m);
    /* Multi-capa primero; fallback: vinilo simple del save antiguo. */
    char packed[640];
    if (SaveGetCarVinylLayers(carId, packed, sizeof(packed))) {
        if (VinylUnpackLayers(v, packed) > 0) {
            if (VinylEnsureBase(v, m)) VinylBake(v, m);
            return;
        }
    }
    char png[VINYL_MAX_NAME];
    float x, y, sc;
    int rot, flip;
    if (!SaveGetCarVinyl(carId, png, sizeof(png), &x, &y, &sc, &rot, &flip)) return;
    int idx = -1;
    for (int i = 0; i < s_count; i++) {
        if (strcmp(s_files[i], png) == 0) { idx = i; break; }
    }
    if (idx < 0) return;
    VinylClearLayers(v);
    VinylLayer *l = &v->lay[0];
    v->layCount = 1;
    l->decal = idx;
    l->x = x;
    l->y = y;
    l->scale = (sc > 0.01f) ? sc : 0.35f;
    l->rotSteps = rot & 3;
    l->flipH = (flip != 0);
    v->active = 0;
    if (VinylEnsureBase(v, m)) VinylBake(v, m);
}

void VinylUnload(VinylState *v)
{
    if (v->hasBase) UnloadImage(v->base);
    if (v->hasCanvas) UnloadImage(v->canvas);
    if (v->paintedValid) UnloadImage(v->painted);
    v->paintedValid = false;
    v->painted.data = NULL;
    if (v->decalScaled.data != NULL) UnloadImage(v->decalScaled);
    v->decalScaled.data = NULL;
    v->dsIdx = -1;
    v->uploadVerified = 0;
    v->dirtyValid = false;
    v->hasBase = false;
    v->hasCanvas = false;
    v->domDone = false;
    v->dom1 = (Color){ 0, 0, 0, 0 };
    v->dom2 = (Color){ 0, 0, 0, 0 };
    v->paintIdx[0] = 0;
    v->paintIdx[1] = 0;
    VinylClearLayers(v);
}

void VinylHandleInput(VinylState *v, Model *m)
{
    if (!v->editMode) return;
    VinylClampActive(v);
    if (v->layCount <= 0) {
        if (!VinylAddLayer(v, 0)) return;
        VinylBake(v, m);
    }
    VinylLayer *l = &v->lay[v->active];
    bool changed = false;
    if (IsKeyPressed(KEY_V)) { VinylCycle(v, m); return; }
    /* TAB rota entre capas; DEL borra la activa (multi-capa). */
    if (IsKeyPressed(KEY_TAB) && v->layCount > 1) {
        v->active = (v->active + 1) % v->layCount;
        l = &v->lay[v->active];
        changed = true;
    }
    if (IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_X)) {
        VinylRemoveActive(v);
        VinylBake(v, m);
        return;
    }
    if (IsKeyDown(KEY_LEFT))  { l->x -= 0.15f * GetFrameTime(); changed = true; }
    if (IsKeyDown(KEY_RIGHT)) { l->x += 0.15f * GetFrameTime(); changed = true; }
    if (IsKeyDown(KEY_UP))    { l->y -= 0.15f * GetFrameTime(); changed = true; }
    if (IsKeyDown(KEY_DOWN))  { l->y += 0.15f * GetFrameTime(); changed = true; }
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_KP_ADD)) {
        l->scale *= 1.0f + 0.8f * GetFrameTime(); changed = true;
    }
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_KP_SUBTRACT)) {
        l->scale /= 1.0f + 0.8f * GetFrameTime(); changed = true;
    }
    if (l->scale < 0.02f) l->scale = 0.02f;
    if (l->scale > 3.0f) l->scale = 3.0f;
    if (l->x < -1.0f) l->x = -1.0f;
    if (l->x > 2.0f) l->x = 2.0f;
    if (l->y < -1.0f) l->y = -1.0f;
    if (l->y > 2.0f) l->y = 2.0f;
    if (IsKeyDown(KEY_G)) {
        l->scaleY = (l->scaleY > 0.0f ? l->scaleY : 1.0f)
                    * (1.0f + 0.8f * GetFrameTime());
        changed = true;
    }
    if (IsKeyDown(KEY_H)) {
        l->scaleY = (l->scaleY > 0.0f ? l->scaleY : 1.0f)
                    / (1.0f + 0.8f * GetFrameTime());
        changed = true;
    }
    if (l->scaleY < 0.25f) l->scaleY = 0.25f;
    if (l->scaleY > 4.0f) l->scaleY = 4.0f;
    if (IsKeyPressed(KEY_R)) { l->rotSteps = (l->rotSteps + 1) & 3; changed = true; }
    if (IsKeyPressed(KEY_F)) { l->flipH = !l->flipH; changed = true; }
    if (changed) {
        if (l->decal < 0) l->decal = 0;
        VinylBake(v, m);
    }
}
