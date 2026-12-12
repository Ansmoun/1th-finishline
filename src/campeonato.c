#include "campeonato.h"
#include "liga.h"
#include "save.h"
#include "raylib.h"
#include <stdio.h>
#include <string.h>

#define CHAMP_FECHAS_MAX 3

static char s_pista[CHAMP_FECHAS_MAX][48];
static int  s_count = 0;
static char s_msg[128];
static float s_msgT = 0.0f;
static bool s_loaded = false;

static int FechaKeyIdx(const char *trackName)
{
    for (int i = 0; i < s_count; i++)
        if (strcmp(s_pista[i], trackName) == 0) return i;
    return -1;
}

void ChampLoad(void)
{
    if (s_loaded) return;
    s_loaded = true;
    s_count = 0;
    for (int i = 0; i < LigaCount() && s_count < CHAMP_FECHAS_MAX; i++) {
        const LigaEntry *e = LigaGet(i);
        snprintf(s_pista[s_count], sizeof(s_pista[0]), "%s", e->pista);
        s_count++;
    }
}

int ChampFechaCount(void) { ChampLoad(); return s_count; }

int ChampPointsForPos(int pos)
{
    if (pos <= 1) return 10;
    if (pos == 2) return 6;
    if (pos == 3) return 4;
    return 2;
}

bool ChampNotifyDuel(const char *trackName, int pos)
{
    if (trackName == NULL || trackName[0] == '\0') return false;
    ChampLoad();
    int k = FechaKeyIdx(trackName);
    if (k < 0) return false;
    if (ChampFechaDone(k)) return false;
    int pts = ChampPointsForPos(pos);
    char key[32];
    snprintf(key, sizeof(key), "champ:pts%d", k);
    SaveSetOptionInt(key, pts);
    snprintf(key, sizeof(key), "champ:done%d", k);
    SaveSetOptionInt(key, 1);
    snprintf(s_msg, sizeof(s_msg),
             "CAMPEONATO fecha %d/%d: +%d pts (total %d)%s",
             k + 1, s_count, pts, ChampTotal(),
             ChampFinished() ? " - ULTIMA FECHA" : "");
    s_msgT = 5.0f;
    return true;
}

int ChampFechaPoints(int fecha)
{
    ChampLoad();
    if (fecha < 0 || fecha >= s_count) return 0;
    char key[32];
    snprintf(key, sizeof(key), "champ:pts%d", fecha);
    return SaveGetOptionInt(key, 0);
}

bool ChampFechaDone(int fecha)
{
    ChampLoad();
    if (fecha < 0 || fecha >= s_count) return false;
    char key[32];
    snprintf(key, sizeof(key), "champ:done%d", fecha);
    return SaveGetOptionInt(key, 0) != 0;
}

int ChampTotal(void)
{
    int t = 0;
    for (int i = 0; i < ChampFechaCount(); i++)
        t += ChampFechaPoints(i);
    return t;
}

int ChampDoneCount(void)
{
    int n = 0;
    for (int i = 0; i < ChampFechaCount(); i++)
        if (ChampFechaDone(i)) n++;
    return n;
}

bool ChampFinished(void)
{
    int n = ChampFechaCount();
    return n > 0 && ChampDoneCount() == n;
}

int ChampMaybePrize(void)
{
    ChampLoad();
    if (!ChampFinished() || SaveGetOptionInt("champ:bonus", 0) != 0)
        return 0;
    int total = ChampTotal();
    int prize = 3000 + 40 * total;
    SaveSetOptionInt("champ:bonus", 1);
    SaveAddMoney(prize);
    snprintf(s_msg, sizeof(s_msg),
             "CAMPEON COMPLETO %d pts: bolsa +%d", total, prize);
    s_msgT = 6.0f;
    return prize;
}

const char *ChampMsg(void) { return s_msgT > 0.0f ? s_msg : NULL; }

void ChampMsgTick(float dt)
{
    if (s_msgT > 0.0f) s_msgT -= dt;
}

void ChampResetForTest(void)
{
    for (int i = 0; i < CHAMP_FECHAS_MAX; i++) {
        char key[32];
        snprintf(key, sizeof(key), "champ:pts%d", i);
        SaveSetOptionInt(key, 0);
        snprintf(key, sizeof(key), "champ:done%d", i);
        SaveSetOptionInt(key, 0);
    }
    SaveSetOptionInt("champ:bonus", 0);
    s_msg[0] = '\0';
    s_msgT = 0.0f;
}
