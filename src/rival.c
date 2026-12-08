/* rival.c - carga de rivales con identidad (P6) desde assets/data/rivales.txt.
   Formato por seccion [id] con claves nombre/coche/retrato/pista/reto/
   victoria/derrota. Sin dependencias de raylib mas que LoadFileText. */
#include "rival.h"
#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static RivalDef s_rivales[RIVAL_MAX];
static int s_count = 0;
static bool s_tried = false;

static void CopyStr(char *dst, size_t cap, const char *src)
{
    snprintf(dst, cap, "%s", src);
}

static void ApplyKey(RivalDef *r, const char *k, const char *v)
{
    if (strcmp(k, "nombre") == 0) CopyStr(r->nombre, sizeof(r->nombre), v);
    else if (strcmp(k, "coche") == 0) CopyStr(r->coche, sizeof(r->coche), v);
    else if (strcmp(k, "retrato") == 0) CopyStr(r->retrato, sizeof(r->retrato), v);
    else if (strcmp(k, "pista") == 0) CopyStr(r->pista, sizeof(r->pista), v);
    else if (strcmp(k, "reto") == 0) CopyStr(r->reto, sizeof(r->reto), v);
    else if (strcmp(k, "victoria") == 0) CopyStr(r->victoria, sizeof(r->victoria), v);
    else if (strcmp(k, "derrota") == 0) CopyStr(r->derrota, sizeof(r->derrota), v);
    else if (strcmp(k, "ritmo") == 0) r->ritmo = (float)atof(v);
}

bool RivalLoad(const char *path)
{
    s_count = 0;
    if (path == NULL || !FileExists(path)) return false;
    char *txt = LoadFileText(path);
    if (txt == NULL) return false;

    RivalDef cur;
    memset(&cur, 0, sizeof(cur));
    cur.ritmo = 1.0f;
    bool inSection = false;
    char *p = txt;
    while (*p != '\0') {
        char *eol = strchr(p, '\n');
        size_t len = eol ? (size_t)(eol - p) : strlen(p);
        char line[256];
        if (len >= sizeof(line)) len = sizeof(line) - 1;
        memcpy(line, p, len);
        line[len] = '\0';
        p = eol ? eol + 1 : p + strlen(p);

        char *hash = strchr(line, '#');
        if (hash) *hash = '\0';
        char *s = line;
        while (*s == ' ' || *s == '\t' || *s == '\r') s++;
        if (*s == '\0') continue;
        size_t sl = strlen(s);
        while (sl > 0 && (s[sl - 1] == ' ' || s[sl - 1] == '\t' || s[sl - 1] == '\r'))
            s[--sl] = '\0';

        if (*s == '[') {
            if (inSection && cur.id[0] != '\0' && s_count < RIVAL_MAX)
                s_rivales[s_count++] = cur;
            memset(&cur, 0, sizeof(cur));
            char *close = strchr(s, ']');
            if (close) {
                *close = '\0';
                CopyStr(cur.id, sizeof(cur.id), s + 1);
            }
            inSection = true;
            continue;
        }
        char *eq = strchr(s, '=');
        if (eq == NULL || !inSection) continue;
        *eq = '\0';
        char *k = s;
        char *v = eq + 1;
        char *ke = eq - 1;
        while (ke > k && (*ke == ' ' || *ke == '\t')) *ke-- = '\0';
        while (*v == ' ' || *v == '\t') v++;
        ApplyKey(&cur, k, v);
    }
    if (inSection && cur.id[0] != '\0' && s_count < RIVAL_MAX)
        s_rivales[s_count++] = cur;
    UnloadFileText(txt);
    return s_count > 0;
}

static void EnsureLoaded(void)
{
    if (!s_tried) {
        s_tried = true;
        RivalLoad("assets/data/rivales.txt");
    }
}

int RivalCount(void)
{
    EnsureLoaded();
    return s_count;
}

const RivalDef *RivalGet(int idx)
{
    EnsureLoaded();
    if (idx < 0 || idx >= s_count) return NULL;
    return &s_rivales[idx];
}

const RivalDef *RivalById(const char *id)
{
    if (id == NULL) return NULL;
    EnsureLoaded();
    for (int i = 0; i < s_count; i++)
        if (strcmp(s_rivales[i].id, id) == 0) return &s_rivales[i];
    return NULL;
}

const RivalDef *RivalForTrack(const char *trackName)
{
    EnsureLoaded();
    const RivalDef *fallback = NULL;
    for (int i = 0; i < s_count; i++) {
        if (s_rivales[i].pista[0] == '\0') {
            if (fallback == NULL) fallback = &s_rivales[i];
            continue;
        }
        if (trackName != NULL && strcmp(s_rivales[i].pista, trackName) == 0)
            return &s_rivales[i];
    }
    return fallback;
}
