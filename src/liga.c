#include "liga.h"
#include "rival.h"
#include "save.h"
#include <stdio.h>
#include <string.h>

#define LIGA_MAX 16

static LigaEntry s_liga[LIGA_MAX];
static int s_count = 0;
static bool s_loaded = false;

static void TrimSpace(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n'))
        s[--n] = '\0';
    size_t off = 0;
    while (s[off] == ' ' || s[off] == '\t') off++;
    if (off > 0) memmove(s, s + off, strlen(s + off) + 1);
}

void LigaLoad(void)
{
    if (s_loaded) return;
    s_loaded = true;
    RivalLoad("assets/data/rivales.txt");
    for (int i = 0; i < RivalCount() && s_count < LIGA_MAX; i++) {
        const RivalDef *rv = RivalGet(i);
        if (rv->pista[0] == '\0') continue;
        LigaEntry *e = &s_liga[s_count++];
        memset(e, 0, sizeof(*e));
        snprintf(e->nombre, sizeof(e->nombre), "%.47s", rv->nombre);
        snprintf(e->pista, sizeof(e->pista), "%.47s", rv->pista);
        TrimSpace(e->pista);
        char key[64];
        snprintf(key, sizeof(key), "liga:%.47s", e->pista);
        e->done = SaveGetOptionInt(key, 0) != 0;
    }
}

int LigaCount(void)
{
    LigaLoad();
    return s_count;
}

void LigaResetForTest(void) { s_loaded = false; s_count = 0; }

int LigaDoneCount(void)
{
    LigaLoad();
    int n = 0;
    for (int i = 0; i < s_count; i++)
        if (s_liga[i].done) n++;
    return n;
}

const LigaEntry *LigaGet(int i)
{
    LigaLoad();
    return (i >= 0 && i < s_count) ? &s_liga[i] : NULL;
}

void LigaNotifyWin(const char *trackName, bool won)
{
    if (!won || trackName == NULL || trackName[0] == '\0') return;
    LigaLoad();
    for (int i = 0; i < s_count; i++) {
        if (s_liga[i].done || strcmp(s_liga[i].pista, trackName) != 0) continue;
        char key[64];
        snprintf(key, sizeof(key), "liga:%.47s", s_liga[i].pista);
        SaveSetOptionInt(key, 1);
        s_liga[i].done = true;
    }
}
