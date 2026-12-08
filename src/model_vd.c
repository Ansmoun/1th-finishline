#define _POSIX_C_SOURCE 200809L

#include "model_vd.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- manifest ------------------------------------------------------------
   version=1
   gameid=<id>
   part=<joe>|<tex>|role=<role>[|wheelscale=w,d][|mirror=yes][|uvremap=fu,fv|tu,tv]
   wheelpos=<key>=<x>,<y>,<z>            (coords sim VDrift: x lat, y fwd, z up)

   mirror=yes: la malla del rin esta authorizada para el lado IZQUIERDO (los
   .car de VDrift ponen scale=-1,1,1 solo en wheel.fr/rr); el loader la
   espeja (xsign=-1, winding invertido) SOLO para las ruedas 'r'.

   role: body | glass | interior | wheel. El loader NO convierte mallas: los
   .joe pasan byte a byte por el packer y aqui se transforman a Mesh raylib
   estandar (coords juego, UV intactas, normales acumuladas por cara), de
   modo que car.c / vinilos / tuning / ModelSplitWheels no cambian. */

#define VD_MAX_PARTS 8
#define VD_MAX_WHEELPOS 4
#define VD_PATH_CAP 1536

typedef struct VdPart {
    char joe[128];
    char tex[128];
    char role[16];
    bool hasScale;
    float scaleW, scaleD;
    bool mirror;
    bool hasRemap;
    float remapFU, remapFV, remapTU, remapTV;
} VdPart;

typedef struct VdWheelPos {
    char key[4];
    float x, y, z;
} VdWheelPos;

typedef struct VdManifest {
    VdPart parts[VD_MAX_PARTS];
    int partCount;
    VdWheelPos wheelPos[VD_MAX_WHEELPOS];
    int wheelPosCount;
} VdManifest;

static void CopyToken(char *dst, size_t cap, const char *src, size_t n)
{
    if (n >= cap) n = cap - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

static bool ParsePartLine(const char *line, VdPart *p)
{
    memset(p, 0, sizeof(*p));
    const char *cur = line;
    int field = 0;
    while (*cur != '\0') {
        const char *bar = strchr(cur, '|');
        size_t len = (bar != NULL) ? (size_t)(bar - cur) : strlen(cur);
        if (field == 0) {
            if (strncmp(cur, "part=", 5) != 0 || len < 5) return false;
            CopyToken(p->joe, sizeof(p->joe), cur + 5, len - 5);
        } else if (field == 1) {
            CopyToken(p->tex, sizeof(p->tex), cur, len);
        } else {
            char tok[256];
            CopyToken(tok, sizeof(tok), cur, len);
            if (strncmp(tok, "role=", 5) == 0) {
                CopyToken(p->role, sizeof(p->role), tok + 5, strlen(tok + 5));
            } else if (strncmp(tok, "wheelscale=", 11) == 0) {
                if (sscanf(tok + 11, "%f,%f", &p->scaleW, &p->scaleD) == 2)
                    p->hasScale = true;
            } else if (strncmp(tok, "mirror=", 7) == 0) {
                p->mirror = (strncmp(tok + 7, "yes", 3) == 0);
            } else if (strncmp(tok, "uvremap=", 8) == 0) {
                char from[64], to[64];
                /* separador interno ':' (el '|' separa campos del manifest) */
                if (sscanf(tok + 8, "%63[^:]:%63s", from, to) == 2
                    && sscanf(from, "%f,%f", &p->remapFU, &p->remapFV) == 2
                    && sscanf(to, "%f,%f", &p->remapTU, &p->remapTV) == 2)
                    p->hasRemap = true;
            }
        }
        field++;
        if (bar == NULL) break;
        cur = bar + 1;
    }
    return p->joe[0] != '\0' && p->tex[0] != '\0' && p->role[0] != '\0';
}

static bool ParseManifest(const char *path, VdManifest *mf)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) return false;
    memset(mf, 0, sizeof(*mf));
    char line[512];
    bool sawHeader = false;
    while (fgets(line, sizeof(line), f) != NULL) {
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        char *nl = strchr(s, '\n');
        if (nl) *nl = '\0';
        if (*s == '\0' || *s == '#') continue;
        if (strncmp(s, "part=", 5) == 0) {
            if (mf->partCount < VD_MAX_PARTS
                && ParsePartLine(s, &mf->parts[mf->partCount]))
                mf->partCount++;
        } else if (strncmp(s, "wheelpos=", 9) == 0) {
            char *eq = strchr(s + 9, '=');
            if (eq != NULL && mf->wheelPosCount < VD_MAX_WHEELPOS) {
                VdWheelPos *w = &mf->wheelPos[mf->wheelPosCount];
                CopyToken(w->key, sizeof(w->key), s + 9,
                          (size_t)(eq - (s + 9)));
                if (sscanf(eq + 1, "%f,%f,%f", &w->x, &w->y, &w->z) == 3)
                    mf->wheelPosCount++;
            }
        } else if (strncmp(s, "version=", 8) == 0) {
            sawHeader = true;
        }
    }
    fclose(f);
    return sawHeader && mf->partCount > 0;
}

/* --- parser JOE v3 (replica de parse_joe de convert.py) -------------------
   magic=844121161, ver, nfaces, nframes (4xi32); cara 18B: vi[3]i16,
   ni[3]i16, ti[3]i16 (las normales del archivo se ignoran: build_glb
   recalcula por acumulacion); luego nverts,ntex,nnorm (3xi32); verts 12B,
   norms 12B, uvs 8B. Dedup por par (vi,ti). */

typedef struct JoeMesh {
    int vertCount;
    float *pos;             /* 3*vertCount, coords VDrift */
    float *uv;              /* 2*vertCount */
    int idxCount;           /* 3*nfaces */
    unsigned short *idx;
} JoeMesh;

static void JoeFree(JoeMesh *jm)
{
    if (jm->pos) { MemFree(jm->pos); jm->pos = NULL; }
    if (jm->uv) { MemFree(jm->uv); jm->uv = NULL; }
    if (jm->idx) { MemFree(jm->idx); jm->idx = NULL; }
    jm->vertCount = 0;
    jm->idxCount = 0;
}

static uint32_t JoeHashKey(int vi, int ti)
{
    return ((uint32_t)(uint16_t)vi << 16) | (uint32_t)(uint16_t)ti;
}

static bool JoeParse(const char *path, JoeMesh *jm)
{
    memset(jm, 0, sizeof(*jm));
    FILE *f = fopen(path, "rb");
    if (f == NULL) return false;
    int32_t hdr[4];
    if (fread(hdr, 4, 4, f) != 4 || hdr[0] != 844121161) {
        fclose(f);
        return false;
    }
    int nfaces = hdr[2];
    if (nfaces <= 0 || nfaces > (1 << 20)) { fclose(f); return false; }

    int nf3 = nfaces * 3;
    short *fvi = (short *)MemAlloc((size_t)nf3 * sizeof(short));
    short *fti = (short *)MemAlloc((size_t)nf3 * sizeof(short));
    bool bad = false;
    for (int i = 0; i < nfaces && !bad; i++) {
        unsigned char rec[18];
        if (fread(rec, 1, 18, f) != 18) { bad = true; break; }
        memcpy(&fvi[3 * i], rec, 6);
        memcpy(&fti[3 * i], rec + 12, 6);
    }
    int32_t counts[3];
    if (!bad
        && (fread(counts, 4, 3, f) != 3
            || counts[0] <= 0 || counts[1] <= 0
            || counts[0] > (1 << 20) || counts[1] > (1 << 20)))
        bad = true;
    float *verts = NULL, *uvs = NULL;
    if (!bad) {
        verts = (float *)MemAlloc((size_t)counts[0] * 3 * sizeof(float));
        uvs = (float *)MemAlloc((size_t)counts[1] * 2 * sizeof(float));
        if (fread(verts, 12, (size_t)counts[0], f) != (size_t)counts[0]
            || fseek(f, 12L * counts[2], SEEK_CUR) != 0
            || fread(uvs, 8, (size_t)counts[1], f) != (size_t)counts[1])
            bad = true;
    }
    fclose(f);
    if (bad) {
        if (verts) MemFree(verts);
        if (uvs) MemFree(uvs);
        MemFree(fvi); MemFree(fti);
        return false;
    }
    int nverts = counts[0], ntex = counts[1];

    int cap = 16;
    while (cap < nf3 * 2) cap <<= 1;
    int32_t *slotOf = (int32_t *)MemAlloc((size_t)cap * sizeof(int32_t));
    uint32_t *keyOf = (uint32_t *)MemAlloc((size_t)cap * sizeof(uint32_t));
    for (int i = 0; i < cap; i++) slotOf[i] = -1;

    jm->pos = (float *)MemAlloc((size_t)nf3 * 3 * sizeof(float));
    jm->uv = (float *)MemAlloc((size_t)nf3 * 2 * sizeof(float));
    jm->idx = (unsigned short *)MemAlloc((size_t)nf3 * sizeof(unsigned short));
    int vn = 0;
    for (int i = 0; i < nf3; i++) {
        int vi = fvi[i], ti = fti[i];
        if (vi < 0 || vi >= nverts || ti < 0 || ti >= ntex) { bad = true; break; }
        uint32_t key = JoeHashKey(vi, ti);
        uint32_t slot = key & (uint32_t)(cap - 1);
        int out = -1;
        while (slotOf[slot] >= 0) {
            if (keyOf[slot] == key) { out = slotOf[slot]; break; }
            slot = (slot + 1) & (uint32_t)(cap - 1);
        }
        if (out < 0) {
            jm->pos[3 * vn + 0] = verts[3 * (size_t)vi + 0];
            jm->pos[3 * vn + 1] = verts[3 * (size_t)vi + 1];
            jm->pos[3 * vn + 2] = verts[3 * (size_t)vi + 2];
            jm->uv[2 * vn + 0] = uvs[2 * (size_t)ti + 0];
            jm->uv[2 * vn + 1] = uvs[2 * (size_t)ti + 1];
            out = vn++;
            slotOf[slot] = out;
            keyOf[slot] = key;
        }
        jm->idx[i] = (unsigned short)out;
    }
    jm->vertCount = vn;
    jm->idxCount = nf3;

    MemFree(verts); MemFree(uvs); MemFree(fvi); MemFree(fti);
    MemFree(slotOf); MemFree(keyOf);
    if (bad || vn == 0 || vn > 65535) { JoeFree(jm); return false; }
    return true;
}

/* --- Mesh raylib ---------------------------------------------------------- */

/* vdrift (x lat, y fwd, z up) -> juego (x der, y up, z -fwd); replica exacta
   de conv_vdrift_cardir: uvremap, escala de rin (cubeta unitaria, eje en X),
   espejo en X con winding invertido, traslacion del nodo de rueda. */
static bool BuildRaylibMesh(const JoeMesh *jm, const VdPart *part, int xsign,
                            const float *t, Mesh *out)
{
    int n = jm->vertCount;
    memset(out, 0, sizeof(*out));
    out->vertexCount = n;
    out->triangleCount = jm->idxCount / 3;
    out->vertices = (float *)MemAlloc((size_t)n * 3 * sizeof(float));
    out->texcoords = (float *)MemAlloc((size_t)n * 2 * sizeof(float));
    out->normals = (float *)MemAlloc((size_t)n * 3 * sizeof(float));
    out->indices = (unsigned short *)MemAlloc((size_t)jm->idxCount * sizeof(unsigned short));

    float scW = 1.0f, scD = 1.0f;
    if (part->hasScale && n > 0) {
        float minx = 1e30f, maxx = -1e30f;
        float maxy = -1e30f, maxz = -1e30f;
        for (int i = 0; i < n; i++) {
            float gx = (float)xsign * jm->pos[3 * i + 0];
            float gy = jm->pos[3 * i + 2];
            float gz = -jm->pos[3 * i + 1];
            if (gx < minx) minx = gx;
            if (gx > maxx) maxx = gx;
            if (gy > maxy) maxy = gy;
            if (gz > maxz) maxz = gz;
        }
        float mw = maxx - minx;
        float md = 2.0f * (maxy > maxz ? maxy : maxz);
        if (mw > 1e-6f) scW = part->scaleW / mw;
        if (md > 1e-6f) scD = part->scaleD / md;
    }

    for (int i = 0; i < n; i++) {
        float gx = (float)xsign * jm->pos[3 * i + 0];
        float gy = jm->pos[3 * i + 2];
        float gz = -jm->pos[3 * i + 1];
        out->vertices[3 * i + 0] = gx * scW + (t != NULL ? t[0] : 0.0f);
        out->vertices[3 * i + 1] = gy * scD + (t != NULL ? t[1] : 0.0f);
        out->vertices[3 * i + 2] = gz * scD + (t != NULL ? t[2] : 0.0f);
        float u = jm->uv[2 * i + 0];
        float v = jm->uv[2 * i + 1];
        if (part->hasRemap && u == part->remapFU && v == part->remapFV) {
            u = part->remapTU;
            v = part->remapTV;
        }
        out->texcoords[2 * i + 0] = u;
        out->texcoords[2 * i + 1] = v;
    }

    int nt = out->triangleCount;
    float *acc = (float *)MemAlloc((size_t)n * 3 * sizeof(float));
    memset(acc, 0, (size_t)n * 3 * sizeof(float));
    for (int tri = 0; tri < nt; tri++) {
        int a = jm->idx[3 * tri + 0];
        int b = jm->idx[3 * tri + 1];
        int c = jm->idx[3 * tri + 2];
        if (xsign < 0) { int tmp = b; b = c; c = tmp; }
        out->indices[3 * tri + 0] = (unsigned short)a;
        out->indices[3 * tri + 1] = (unsigned short)b;
        out->indices[3 * tri + 2] = (unsigned short)c;
        float ax = out->vertices[3 * a], ay = out->vertices[3 * a + 1],
              az = out->vertices[3 * a + 2];
        float bx = out->vertices[3 * b], by = out->vertices[3 * b + 1],
              bz = out->vertices[3 * b + 2];
        float cx = out->vertices[3 * c], cy = out->vertices[3 * c + 1],
              cz = out->vertices[3 * c + 2];
        float ux = bx - ax, uy = by - ay, uz = bz - az;
        float vx = cx - ax, vy = cy - ay, vz = cz - az;
        float nx = uy * vz - uz * vy;
        float ny = uz * vx - ux * vz;
        float nz = ux * vy - uy * vx;
        acc[3 * a + 0] += nx; acc[3 * a + 1] += ny; acc[3 * a + 2] += nz;
        acc[3 * b + 0] += nx; acc[3 * b + 1] += ny; acc[3 * b + 2] += nz;
        acc[3 * c + 0] += nx; acc[3 * c + 1] += ny; acc[3 * c + 2] += nz;
    }
    for (int i = 0; i < n; i++) {
        float x = acc[3 * i], y = acc[3 * i + 1], z = acc[3 * i + 2];
        float l = sqrtf(x * x + y * y + z * z);
        if (l > 1e-12f) {
            out->normals[3 * i + 0] = x / l;
            out->normals[3 * i + 1] = y / l;
            out->normals[3 * i + 2] = z / l;
        } else {
            out->normals[3 * i + 0] = 0.0f;
            out->normals[3 * i + 1] = 1.0f;
            out->normals[3 * i + 2] = 0.0f;
        }
    }
    MemFree(acc);
    UploadMesh(out, false);
    return true;
}

/* --- carga del modelo ------------------------------------------------------ */

static void JoinPath(char *dst, size_t cap, const char *a, const char *b)
{
    int n = snprintf(dst, cap, "%s/%s", a, b);
    if (n < 0 || (size_t)n >= cap) dst[0] = '\0';
}

static Texture2D LoadVdTexture(const char *dir, const char *name)
{
    char full[VD_PATH_CAP];
    JoinPath(full, sizeof(full), dir, name);
    Texture2D tex = LoadTexture(full);
    if (tex.id != 0) {
        SetTextureWrap(tex, TEXTURE_WRAP_REPEAT);
        GenTextureMipmaps(&tex);
        SetTextureFilter(tex, TEXTURE_FILTER_TRILINEAR);
    }
    return tex;
}

bool ModelVdTryLoad(const char *glbPath, Model *out)
{
    if (glbPath == NULL || out == NULL) return false;
    const char *slash = strrchr(glbPath, '/');
    char dir[1024];
    char id[128];
    if (slash != NULL) {
        size_t dl = (size_t)(slash - glbPath);
        if (dl >= sizeof(dir)) return false;
        memcpy(dir, glbPath, dl);
        dir[dl] = '\0';
        snprintf(id, sizeof(id), "%s", slash + 1);
    } else {
        snprintf(dir, sizeof(dir), ".");
        snprintf(id, sizeof(id), "%s", glbPath);
    }
    char *dot = strrchr(id, '.');
    if (dot != NULL) *dot = '\0';
    if (id[0] == '\0' || dir[0] == '\0') return false;

    char mfPath[VD_PATH_CAP];
    JoinPath(mfPath, sizeof(mfPath), dir, "vd");
    char mfDir[VD_PATH_CAP];
    JoinPath(mfDir, sizeof(mfDir), mfPath, id);
    char mfFile[VD_PATH_CAP];
    JoinPath(mfFile, sizeof(mfFile), mfDir, "manifest.txt");
    if (!FileExists(mfFile)) return false;

    VdManifest mf;
    if (!ParseManifest(mfFile, &mf)) {
        TraceLog(LOG_WARNING, "manifest VDrift ilegible: %s", mfFile);
        return false;
    }

    Mesh *meshes = (Mesh *)MemAlloc(sizeof(Mesh) * (size_t)(mf.partCount * 4));
    int *meshMat = (int *)MemAlloc(sizeof(int) * (size_t)(mf.partCount * 4));
    int meshCount = 0;

    char texNames[VD_MAX_PARTS + 1][128];
    int matCount = 0;
    Texture2D texOf[VD_MAX_PARTS + 1];

    bool ok = true;
    for (int pi = 0; pi < mf.partCount && ok; pi++) {
        VdPart *p = &mf.parts[pi];
        JoeMesh jm;
        char joePath[VD_PATH_CAP];
        JoinPath(joePath, sizeof(joePath), mfDir, p->joe);
        if (!JoeParse(joePath, &jm)) {
            TraceLog(LOG_WARNING, "JOE ilegible: %s", joePath);
            ok = false;
            break;
        }

        int matIdx = -1;
        for (int i = 0; i < matCount; i++) {
            if (strncmp(texNames[i], p->tex, sizeof(texNames[i])) == 0) {
                matIdx = i;
                break;
            }
        }
        if (matIdx < 0 && matCount <= VD_MAX_PARTS) {
            texOf[matCount] = LoadVdTexture(mfDir, p->tex);
            if (texOf[matCount].id == 0) {
                TraceLog(LOG_WARNING, "textura VDrift no cargada: %s/%s",
                         mfDir, p->tex);
                JoeFree(&jm);
                ok = false;
                break;
            }
            CopyToken(texNames[matCount], sizeof(texNames[0]), p->tex,
                      strlen(p->tex));
            matIdx = matCount++;
        }

        if (strncmp(p->role, "wheel", 5) == 0 && mf.wheelPosCount > 0) {
            for (int w = 0; w < mf.wheelPosCount; w++) {
                VdWheelPos *wp = &mf.wheelPos[w];
                float t[3] = { wp->x, wp->z, -wp->y };
                int xsign = 1;
                if (p->mirror && (wp->key[1] == 'r'))
                    xsign = -1;
                Mesh m;
                if (!BuildRaylibMesh(&jm, p, xsign, t, &m)) { ok = false; break; }
                meshes[meshCount] = m;
                meshMat[meshCount] = matIdx;
                meshCount++;
            }
        } else {
            Mesh m;
            if (BuildRaylibMesh(&jm, p, 1, NULL, &m)) {
                meshes[meshCount] = m;
                meshMat[meshCount] = matIdx;
                meshCount++;
            } else {
                ok = false;
            }
        }
        JoeFree(&jm);
    }

    if (!ok || meshCount == 0) {
        for (int i = 0; i < meshCount; i++) {
            MemFree(meshes[i].vertices);
            MemFree(meshes[i].texcoords);
            MemFree(meshes[i].normals);
            if (meshes[i].indices) MemFree(meshes[i].indices);
        }
        MemFree(meshes);
        MemFree(meshMat);
        for (int i = 0; i < matCount; i++) UnloadTexture(texOf[i]);
        return false;
    }

    memset(out, 0, sizeof(*out));
    out->transform = MatrixIdentity();
    out->meshCount = meshCount;
    out->meshes = (Mesh *)MemAlloc(sizeof(Mesh) * (size_t)meshCount);
    memcpy(out->meshes, meshes, sizeof(Mesh) * (size_t)meshCount);
    out->materialCount = matCount;
    out->materials = (Material *)MemAlloc(sizeof(Material) * (size_t)matCount);
    for (int i = 0; i < matCount; i++) {
        out->materials[i] = LoadMaterialDefault();
        out->materials[i].maps[MATERIAL_MAP_ALBEDO].texture = texOf[i];
    }
    out->meshMaterial = (int *)MemAlloc(sizeof(int) * (size_t)meshCount);
    memcpy(out->meshMaterial, meshMat, sizeof(int) * (size_t)meshCount);
    MemFree(meshes);
    MemFree(meshMat);
    TraceLog(LOG_INFO, "Modelo VDrift nativo: %s (%d mallas, %d mats)", id,
             meshCount, matCount);
    return true;
}
