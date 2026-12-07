#include "codigos.h"
#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define CODIGO_ID_MAX 48
#define CODIGO_DESC_MAX 128
#define CODIGO_CODE_MAX 24
#define CODIGO_MAX 24

typedef struct {
    char id[CODIGO_ID_MAX];
    char code[CODIGO_CODE_MAX];
    char tipo[16];
    int valor;
    char desc[CODIGO_DESC_MAX];
    bool done;
} CodigoDef;

static CodigoDef s_codes[CODIGO_MAX];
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

void CodigosLoad(void)
{
    if (s_loaded) return;
    s_loaded = true;
    FILE *f = fopen("assets/data/codigos.txt", "r");
    if (!f) return;
    char line[512];
    CodigoDef *cur = NULL;
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#') continue;
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        if (line[0] == '[') {
            char *end = strchr(line, ']');
            if (!end || s_count >= CODIGO_MAX) continue;
            *end = '\0';
            cur = &s_codes[s_count++];
            memset(cur, 0, sizeof(*cur));
            snprintf(cur->id, sizeof(cur->id), "%.47s", line + 1);
            TrimSpace(cur->id);
        } else if (cur) {
            char *eq = strchr(line, '=');
            if (!eq) continue;
            *eq = '\0';
            char key[64], val[400];
            snprintf(key, sizeof(key), "%.63s", line);
            snprintf(val, sizeof(val), "%.399s", eq + 1);
            TrimSpace(key);
            TrimSpace(val);
            if (!strcmp(key, "codigo"))
                snprintf(cur->code, sizeof(cur->code), "%.23s", val);
            else if (!strcmp(key, "tipo"))
                snprintf(cur->tipo, sizeof(cur->tipo), "%.15s", val);
            else if (!strcmp(key, "valor"))
                cur->valor = atoi(val);
            else if (!strcmp(key, "desc"))
                snprintf(cur->desc, sizeof(cur->desc), "%.127s", val);
        }
    }
    fclose(f);
    for (int i = 0; i < s_count; i++) {
        char key[56];
        snprintf(key, sizeof(key), "cod:%.47s", s_codes[i].id);
        s_codes[i].done = SaveGetOptionInt(key, 0) != 0;
    }
}

void CodigosResetForTest(void) { s_loaded = false; s_count = 0; }

int CodigosCount(void)
{
    CodigosLoad();
    return s_count;
}

int CodigosDoneCount(void)
{
    CodigosLoad();
    int n = 0;
    for (int i = 0; i < s_count; i++)
        if (s_codes[i].done) n++;
    return n;
}

bool CodigosRedeem(const char *input, char *msgOut, int msgMax)
{
    CodigosLoad();
    char buf[CODIGO_CODE_MAX + 4];
    snprintf(buf, sizeof(buf), "%s", input ? input : "");
    TrimSpace(buf);
    if (!buf[0]) {
        snprintf(msgOut, msgMax, "Escribe un codigo");
        return false;
    }
    for (int i = 0; i < s_count; i++) {
        if (strcasecmp(buf, s_codes[i].code) != 0) continue;
        if (s_codes[i].done) {
            snprintf(msgOut, msgMax, "Ya canjeado: %s",
                     s_codes[i].desc[0] ? s_codes[i].desc : s_codes[i].id);
            return false;
        }
        if (!strcmp(s_codes[i].tipo, "dinero")) {
            SaveAddMoney(s_codes[i].valor);
            snprintf(msgOut, msgMax, "OK: %s (+$%d)",
                     s_codes[i].desc[0] ? s_codes[i].desc : s_codes[i].id,
                     s_codes[i].valor);
        } else {
            snprintf(msgOut, msgMax, "OK: %s",
                     s_codes[i].desc[0] ? s_codes[i].desc : s_codes[i].id);
        }
        char key[56];
        snprintf(key, sizeof(key), "cod:%.47s", s_codes[i].id);
        SaveSetOptionInt(key, 1);
        s_codes[i].done = true;
        return true;
    }
    snprintf(msgOut, msgMax, "Codigo invalido");
    return false;
}
