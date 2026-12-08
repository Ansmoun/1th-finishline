/* data_check: integridad referencial de assets/data contra el
   codigo (pistas, rutas de assets, formatos de trigger/evento). */
#include "raylib.h"
#include <stdlib.h>
#include "track.h"
#include "eventos.h"
#include "capitulos.h"
#include "rival.h"
#include "liga.h"
#include "pois.h"
#include <stdio.h>
#include <string.h>

static int g_fails = 0;

static void Check(const char *name, bool ok, const char *detail)
{
    printf("%s: %s (%s)\n", ok ? "OK  " : "FAIL", name, detail);
    if (!ok) g_fails++;
}

static bool TrackExists(const char *name)
{
    if (name == NULL || name[0] == '\0') return false;
    for (int i = 0; i < TrackCount(); i++)
        if (strcmp(TrackName(i), name) == 0) return true;
    return false;
}

static bool TipoEn(const char *tipo, const char *lista)
{
    char buf[128];
    snprintf(buf, sizeof(buf), "%s", lista);
    char *tok = strtok(buf, " ");
    while (tok != NULL) {
        if (strcmp(tok, tipo) == 0) return true;
        tok = strtok(NULL, " ");
    }
    return false;
}

/* codigos.txt no expone getters por item: parse minimo clave=valor */
static void ChequearCodigos(void)
{
    FILE *f = fopen("assets/data/codigos.txt", "r");
    if (f == NULL) {
        Check("codigos: archivo presente", false, "assets/data/codigos.txt");
        return;
    }
    char line[256], cur[64] = "", code[64] = "", tipo[32] = "";
    int valor = 0, n = 0, seen = 0, fallosPrev = g_fails;
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#') continue;
        if (line[0] == '[') {
            if (seen) {
                char det[128];
                snprintf(det, sizeof(det), "%.120s", cur);
                bool ok = code[0] != '\0' && tipo[0] != '\0'
                       && (strcmp(tipo, "info") == 0 ? valor == 0 : valor != 0);
                Check("codigos: seccion completa", ok, det);
                if (!ok) g_fails++;
                n++;
            }
            char *end = strchr(line, ']');
            if (end) *end = '\0';
            snprintf(cur, sizeof(cur), "%.63s", line + 1);
            code[0] = tipo[0] = '\0';
            valor = 0;
            seen = 1;
            continue;
        }
        char *eq = strchr(line, '=');
        if (!eq || !seen) continue;
        *eq = '\0';
        char *k = line, *v = eq + 1;
        while (*k == ' ' || *k == '\t') k++;
        char *kend = k + strlen(k);
        while (kend > k && (kend[-1] == ' ' || kend[-1] == '\t' ||
                            kend[-1] == '\n' || kend[-1] == '\r')) kend--;
        *kend = '\0';
        while (*v == ' ' || *v == '\t') v++;
        char *nl = strchr(v, '\n');
        if (nl) *nl = '\0';
        nl = strchr(v, '\r');
        if (nl) *nl = '\0';
        if (!strcmp(k, "codigo")) snprintf(code, sizeof(code), "%.60s", v);
        else if (!strcmp(k, "tipo")) snprintf(tipo, sizeof(tipo), "%.28s", v);
        else if (!strcmp(k, "valor")) valor = atoi(v);
    }
    fclose(f);
    if (seen) {
        char det[128];
        snprintf(det, sizeof(det), "%.120s", cur);
        bool ok = code[0] != '\0' && tipo[0] != '\0'
               && (strcmp(tipo, "info") == 0 ? valor == 0 : valor != 0);
        Check("codigos: seccion completa", ok, det);
        if (!ok) g_fails++;
        n++;
    }
    Check("codigos: al menos 2", n >= 2 && g_fails == fallosPrev, "");
}

int main(void)
{
    /* ---- capitulos ---- */
    CapitulosLoad();
    int nc = CapitulosCount();
    Check("capitulos: campana cargada", nc >= 6, "");
    for (int i = 0; i < nc; i++) {
        const CapituloDef *c = CapitulosGet(i);
        char det[160];
        snprintf(det, sizeof(det), "%s tipo='%s' val=%d", c->id,
                 c->triggerTipo, c->triggerValor);
        bool ok = c->triggerValor > 0
               && TipoEn(c->triggerTipo, "vueltas dinero record liga");
        if (ok && !strcmp(c->triggerTipo, "record"))
            ok = TrackExists(c->triggerClave);
        Check("capitulos: trigger valido", ok, det);
        snprintf(det, sizeof(det), "%.44s intro=%.100s", c->id, c->intro);
        Check("capitulos: intro existe",
              c->intro[0] != '\0' && FileExists(c->intro), det);
    }

    /* ---- eventos ---- */
    EventosLoad();
    int ne = EventosCount();
    Check("eventos: hay eventos", ne >= 4, "");
    for (int i = 0; i < ne; i++) {
        const EventoDef *e = EventosGet(i);
        char det[192];
        snprintf(det, sizeof(det), "%.48s tipo=%s pista=%s", e->id, e->tipo, e->pista);
        bool ok = TipoEn(e->tipo, "duelo tiempo entrega sprint velocidad drift")
               && TrackExists(e->pista) && e->recompensa >= 0;
        if (!strcmp(e->tipo, "sprint"))
            ok = ok && e->meta > 0.0f && e->meta <= 1.0f && e->objetivo > 0.0f;
        else if (!strcmp(e->tipo, "velocidad"))
            ok = ok && e->meta > 0.0f && e->meta <= 1.0f && e->objetivo > 0.0f;
        else if (strcmp(e->tipo, "duelo") != 0)
            ok = ok && e->objetivo > 0.0f;
        else
            ok = ok && e->rivalName[0] != '\0';
        Check("eventos: definicion valida", ok, det);
    }

    /* ---- rivales ---- */
    int nr = RivalCount();
    Check("rivales: cargados", nr >= 4, "");
    for (int i = 0; i < nr; i++) {
        const RivalDef *r = RivalGet(i);
        char det[224];
        snprintf(det, sizeof(det), "%.44s coche=%s pista=%s", r->id, r->coche, r->pista);
        bool ok = r->nombre[0] != '\0' && r->reto[0] != '\0'
               && r->victoria[0] != '\0' && r->derrota[0] != '\0'
               && FileExists(r->coche)
               && (r->pista[0] == '\0' || TrackExists(r->pista));
        Check("rivales: definicion valida", ok, det);
    }

    /* ---- liga (derivada de rivales con pista) ---- */
    int nl = LigaCount();
    Check("liga: rivales con pista", nl >= 4, "");
    for (int i = 0; i < nl; i++) {
        const LigaEntry *e = LigaGet(i);
        char det[128];
        snprintf(det, sizeof(det), "%s -> %s", e->nombre, e->pista);
        Check("liga: pista existe", TrackExists(e->pista), det);
    }

    /* ---- pois ---- */
    PoisLoad();
    int np = PoisCount();
    Check("pois: cargados", np >= 2, "");
    for (int i = 0; i < np; i++) {
        const PoiDef *p = PoisGet(i);
        char det[160];
        snprintf(det, sizeof(det), "%.40s pista=%s tipo=%s", p->nombre, p->pista, p->tipo);
        bool ok = p->nombre[0] != '\0' && p->tipo[0] != '\0'
               && TrackExists(p->pista) && p->radio > 0.0f;
        Check("pois: definicion valida", ok, det);
    }

    /* ---- codigos ---- */
    ChequearCodigos();

    printf(g_fails == 0 ? "\nTODO OK\n" : "\n%d FALLOS\n", g_fails);
    return g_fails == 0 ? 0 : 1;
}
