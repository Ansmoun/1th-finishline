#include "capitulos.h"
#include "save.h"
#include "liga.h"
#include "track.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

static CapituloDef s_caps[CAPITULO_MAX];
static int s_count = 0;
static bool s_loaded = false;

static void CapitulosRepair(void);
static bool TriggerMet(const CapituloDef *c);
static const char *SaveKey(const char *id);

static void TrimSpace(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n'))
        s[--n] = '\0';
    size_t off = 0;
    while (s[off] == ' ' || s[off] == '\t') off++;
    if (off > 0) memmove(s, s + off, strlen(s + off) + 1);
}

static bool ParseTrigger(const char *val, CapituloDef *c)
{
    /* formatos:
       record <pista...> <valor>                       (3 tokens, la pista
        puede tener espacios: record Mundo (prototipo) 75)
       vueltas <valor> | dinero <valor> | liga <valor> (2 tokens) */
    char buf[160];
    snprintf(buf, sizeof(buf), "%.159s", val);
    char *sp1 = strchr(buf, ' ');
    if (!sp1) return false;
    *sp1 = '\0';
    snprintf(c->triggerTipo, sizeof(c->triggerTipo), "%.15s", buf);
    char *rest = sp1 + 1;
    while (*rest == ' ') rest++;
    if (!strcmp(c->triggerTipo, "record")) {
        char *sp2 = strrchr(rest, ' ');
        if (!sp2) return false;
        *sp2 = '\0';
        snprintf(c->triggerClave, sizeof(c->triggerClave), "%.63s", rest);
        TrimSpace(c->triggerClave);
        c->triggerValor = atoi(sp2 + 1);
    } else {
        c->triggerClave[0] = '\0';
        c->triggerValor = atoi(rest);
    }
    return c->triggerValor > 0;
}

void CapitulosLoad(void)
{
    if (s_loaded) return;
    s_loaded = true;
    FILE *f = fopen("assets/data/capitulos.txt", "r");
    if (!f) return;
    char line[512];
    CapituloDef *cur = NULL;
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#') continue;
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        if (line[0] == '[') {
            char *end = strchr(line, ']');
            if (!end || s_count >= CAPITULO_MAX) continue;
            *end = '\0';
            cur = &s_caps[s_count++];
            memset(cur, 0, sizeof(*cur));
            snprintf(cur->id, sizeof(cur->id), "%.47s", line + 1);
            TrimSpace(cur->id);
            cur->orden = s_count;
        } else if (cur) {
            char *eq = strchr(line, '=');
            if (!eq) continue;
            *eq = '\0';
            char key[64], val[400];
            snprintf(key, sizeof(key), "%.63s", line);
            snprintf(val, sizeof(val), "%.399s", eq + 1);
            TrimSpace(key);
            TrimSpace(val);
            if (!strcmp(key, "titulo"))
                snprintf(cur->titulo, sizeof(cur->titulo), "%.95s", val);
            else if (!strcmp(key, "intro"))
                snprintf(cur->intro, sizeof(cur->intro), "%.127s", val);
            else if (!strcmp(key, "trigger"))
                ParseTrigger(val, cur);
        }
    }
    fclose(f);
    CapitulosRepair();
}

int CapitulosCount(void) { CapitulosLoad(); return s_count; }

void CapitulosResetForTest(void) { s_loaded = false; s_count = 0; }

/* Reparacion de guardados contaminados por el antiguo bug de triggers
   (los triggers de 2 tokens parseaban a valor 0 y auto-completaban
   capitulos al arrancar): un capitulo marcado hecho cuyo disparador
   monotono no lo justifica (o con trigger sin valor) se invalida en
   cadena. "dinero" no se verifica: el dinero se gasta y seria falso
   positivo. */
static void CapitulosRepair(void)
{
    bool roto = false;
    for (int i = 0; i < CapitulosCount(); i++) {
        CapituloDef *c = &s_caps[i];
        if (!CapitulosIsDone(c->id)) continue;
        bool monotono = strcmp(c->triggerTipo, "dinero") != 0;
        bool invalido = c->triggerValor <= 0 || (monotono && !TriggerMet(c));
        if (invalido || roto) {
            SaveSetOptionInt(SaveKey(c->id), 0);
            SaveSetVerdict(c->id, 0, "");
            roto = true;
        }
    }
}

const CapituloDef *CapitulosGet(int i)
{
    CapitulosLoad();
    return (i >= 0 && i < s_count) ? &s_caps[i] : NULL;
}

static char s_key[CAPITULO_ID_MAX + 16];

static const char *SaveKey(const char *id)
{
    snprintf(s_key, sizeof(s_key), "cap:%.47s", id);
    return s_key;
}

bool CapitulosIsDone(const char *id)
{
    return id && SaveGetOptionInt(SaveKey(id), 0) != 0;
}

int CapitulosDoneCount(void)
{
    int n = 0;
    for (int i = 0; i < CapitulosCount(); i++)
        if (CapitulosIsDone(s_caps[i].id)) n++;
    return n;
}

const CapituloDef *CapitulosCurrent(void)
{
    for (int i = 0; i < CapitulosCount(); i++)
        if (!CapitulosIsDone(s_caps[i].id)) return &s_caps[i];
    return NULL;
}

int CapitulosTotalLaps(void)
{
    return SaveGetOptionInt("stat:vueltas", 0);
}

void CapitulosNotifyLap(void)
{
    SaveSetOptionInt("stat:vueltas", CapitulosTotalLaps() + 1);
}

static bool TriggerMet(const CapituloDef *c)
{
    /* un trigger sin valor parseado (0) nunca se considera cumplido */
    if (c->triggerValor <= 0) return false;
    if (!strcmp(c->triggerTipo, "vueltas"))
        return CapitulosTotalLaps() >= c->triggerValor;
    if (!strcmp(c->triggerTipo, "dinero"))
        return SaveGetMoney() >= c->triggerValor;
    if (!strcmp(c->triggerTipo, "record")) {
        float best = SaveGetBestRecordForTrack(c->triggerClave);
        return best > 0.0f && best <= (float)c->triggerValor;
    }
    /* J6: liga nocturna - N rivales vencidos o mas */
    if (!strcmp(c->triggerTipo, "liga"))
        return LigaDoneCount() >= c->triggerValor;
    return false;
}

const CapituloDef *CapitulosCheckTriggers(void)
{
    for (int i = 0; i < CapitulosCount(); i++) {
        CapituloDef *c = &s_caps[i];
        if (CapitulosIsDone(c->id)) continue;
        if (!TriggerMet(c)) continue;
        SaveSetOptionInt(SaveKey(c->id), 1);
        char nota[SAVE_VERDICT_NOTE_MAX];
        snprintf(nota, sizeof(nota), "%s", c->titulo);
        SaveSetVerdict(c->id, 1, nota);
        return c;
    }
    return NULL;
}
