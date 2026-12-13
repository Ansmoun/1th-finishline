#include "eventos.h"
#include "qrsetup.h"
#include "ui_core.h"
#include "save.h"
#include "track.h"
#include "route.h"
#include "world.h"
#include "japon.h"
#include "raylib.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static EventoDef s_evts[EVENTO_MAX];
static int s_count = 0;
static bool s_loaded = false;

static char s_toast[192];
static float s_toastClock = 0.0f;

static char s_key[EVENTO_ID_MAX + 8];
static char s_armedId[EVENTO_ID_MAX] = "";
static bool s_armed = false;
/* Carrera rapida (QrConfirmTrack): evento sintetico por datos, no vive
   en el catalogo. Id reservado "!free". */
static EventoDef s_free;
#define EVENTO_FREE_ID "!free"
static bool EventosFreeArmado(void)
{
    return s_armed && strcmp(s_armedId, EVENTO_FREE_ID) == 0;
}

static const char *SaveKey(const char *id)
{
    snprintf(s_key, sizeof(s_key), "ev:%.47s", id);
    return s_key;
}

static void TrimSpace(char *s)
{
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n'))
        s[--n] = '\0';
    size_t off = 0;
    while (s[off] == ' ' || s[off] == '\t') off++;
    if (off > 0) memmove(s, s + off, strlen(s + off) + 1);
}

void EventosLoad(void)
{
    if (s_loaded) return;
    s_loaded = true;
    FILE *f = fopen("assets/data/eventos.txt", "r");
    if (!f) return;
    char line[512];
    EventoDef *cur = NULL;
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#') continue;
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        if (line[0] == '[') {
            char *end = strchr(line, ']');
            if (!end || s_count >= EVENTO_MAX) continue;
            *end = '\0';
            cur = &s_evts[s_count++];
            memset(cur, 0, sizeof(*cur));
            snprintf(cur->id, sizeof(cur->id), "%.47s", line + 1);
            TrimSpace(cur->id);
            cur->rivalTime = -1.0f;
            cur->done = false;
        } else if (cur) {
            char *eq = strchr(line, '=');
            if (!eq) continue;
            *eq = '\0';
            char key[64], val[400];
            snprintf(key, sizeof(key), "%.63s", line);
            snprintf(val, sizeof(val), "%.399s", eq + 1);
            TrimSpace(key);
            TrimSpace(val);
            if (!strcmp(key, "tipo"))
                snprintf(cur->tipo, sizeof(cur->tipo), "%.15s", val);
            else if (!strcmp(key, "pista"))
                snprintf(cur->pista, sizeof(cur->pista), "%.63s", val);
            else if (!strcmp(key, "desc"))
                snprintf(cur->desc, sizeof(cur->desc), "%.127s", val);
            else if (!strcmp(key, "objetivo"))
                cur->objetivo = (float)atof(val);
            else if (!strcmp(key, "rival_time"))
                cur->rivalTime = (float)atof(val);
            else if (!strcmp(key, "rival"))
                snprintf(cur->rivalName, sizeof(cur->rivalName), "%.47s", val);
            else if (!strcmp(key, "recompensa"))
                cur->recompensa = atoi(val);
            else if (!strcmp(key, "meta"))
                cur->meta = (float)atof(val);
            else if (!strcmp(key, "requisito"))
                snprintf(cur->req, sizeof(cur->req), "%.47s", val);
        }
    }
    fclose(f);

    /* E2E (Hito 4): SHAKOTAN_EVENTO_OBJ_SCALE=<f> escala los objetivos del
       catalogo al cargar para que el conductor virtual pueda completar
       cada modo en sondas (camino de pago completo). Inerte sin la
       variable (f fuera de (0.001, 100) se ignora). */
    {
        const char *esc = getenv("SHAKOTAN_EVENTO_OBJ_SCALE");
        float fe = esc ? (float)atof(esc) : 1.0f;
        if (fe > 0.001f && fe < 100.0f)
            for (int i = 0; i < s_count; i++) s_evts[i].objetivo *= fe;
    }

    for (int i = 0; i < s_count; i++)
        s_evts[i].done = SaveGetOptionInt(SaveKey(s_evts[i].id), 0) != 0;
}

int EventosCount(void) { EventosLoad(); return s_count; }

const EventoDef *EventosGet(int i)
{
    EventosLoad();
    return (i >= 0 && i < s_count) ? &s_evts[i] : NULL;
}

bool EventosIsDone(const char *id)
{
    return id && SaveGetOptionInt(SaveKey(id), 0) != 0;
}

/* F1: encadenamiento de eventos por requisito. */
bool EventosReqCumplido(const EventoDef *e)
{
    if (e == NULL || e->req[0] == '\0') return true;
    return EventosIsDone(e->req);
}

static bool ReqOk(const EventoDef *e)
{
    return EventosReqCumplido(e);
}

/* Queja admin 2026-12-12: en carrera rapida NO debe haber eventos de
 * ningun tipo. Los retos del catalogo (tiempo/entrega) solo progresan
 * en un run de historia, o en una carrera lanzada desde la lista de
 * eventos (ahi el evento armado es del catalogo, no el sintetico
 * "!free" del selector de modos). Los sinteticos de carrera rapida
 * (sprint/velocidad/drift) pasan por sus Notify propios, no por aqui. */
static bool EventosContextoCatalogo(void)
{
    if (QrStoryRun()) return true;
    return s_armed && !EventosFreeArmado();
}

const EventoDef *EventosNotifyLap(const char *trackName, float lapTime, bool clean)
{
    EventosLoad();
    if (!EventosContextoCatalogo()) return NULL;
    if (!trackName || lapTime <= 0.0f) return NULL;
    for (int i = 0; i < s_count; i++) {
        EventoDef *e = &s_evts[i];
        if (e->done || e->objetivo <= 0.0f || !ReqOk(e)) continue;
        if (strcmp(e->pista, trackName) != 0) continue;
        /* Solo los tipos evaluados por tiempo de vuelta viven aqui: duelo
           y sprint tienen su Notify, velocidad es un gate en vivo (km/h,
           se evalua ARMADO) y drift usa puntos, no segundos (H6). */
        if (strcmp(e->tipo, "tiempo") != 0 && strcmp(e->tipo, "entrega") != 0)
            continue;
        if (lapTime > e->objetivo) continue;
        /* H2: la entrega es trabajo del mensajero: la mercancia llega
           intacta o no se paga (vuelta sin choques). */
        if (!strcmp(e->tipo, "entrega") && !clean) continue;
        e->done = true;
        SaveSetOptionInt(SaveKey(e->id), 1);
        SaveAddMoney(e->recompensa);
        snprintf(s_toast, sizeof(s_toast), "EVENTO COMPLETADO: %.96s  (+$%d)",
                 e->desc[0] ? e->desc : e->id, e->recompensa);
        s_toastClock = 4.0f;
        return e;
    }
    return NULL;
}

/* H6: checkpoint de velocidad (tipo "velocidad"): gate a lo largo de la
   ruta (meta = progreso 0..1); se completa al cruzarlo con velocidad
   >= objetivo (km/h). Solo se evalua el evento ARMADO de la pista
   actual (el gate en vivo es su modo de carrera). */
const EventoDef *EventosNotifySpeed(const char *trackName, float progress,
                                    float kmh)
{
    EventosLoad();
    const EventoDef *armed = EventosArmada();
    if (!trackName || armed == NULL || strcmp(armed->tipo, "velocidad") != 0)
        return NULL;
    if (strcmp(armed->pista, trackName) != 0 || armed->done) return NULL;
    if (!ReqOk(armed)) return NULL;
    if (armed->meta <= 0.0f || armed->meta > 1.0f) return NULL;
    if (progress < armed->meta || kmh < armed->objetivo) return NULL;
    if (EventosFreeArmado()) {
        s_free.done = true;
        SaveAddMoney(s_free.recompensa);
        snprintf(s_toast, sizeof(s_toast),
                 "CHECKPOINT DE VELOCIDAD: %.96s  (+$%d)",
                 s_free.desc[0] ? s_free.desc : s_free.id, s_free.recompensa);
        s_toastClock = 4.0f;
        s_armed = false;
        return &s_free;
    }
    EventoDef *e = NULL;
    for (int i = 0; i < s_count; i++)
        if (strcmp(s_evts[i].id, armed->id) == 0) { e = &s_evts[i]; break; }
    if (e == NULL) return NULL;
    e->done = true;
    SaveSetOptionInt(SaveKey(e->id), 1);
    SaveAddMoney(e->recompensa);
    snprintf(s_toast, sizeof(s_toast), "CHECKPOINT DE VELOCIDAD: %.96s  (+$%d)",
             e->desc[0] ? e->desc : e->id, e->recompensa);
    s_toastClock = 4.0f;
    s_armed = false;
    return e;
}

/* H6: evento de drift (tipo "drift"): puntos de derrape acumulados en
   UNA vuelta; se evalua al completar la vuelta (como "tiempo"). */
const EventoDef *EventosNotifyDrift(const char *trackName, float points)
{
    EventosLoad();
    if (!trackName || points <= 0.0f) return NULL;
    if (EventosFreeArmado() && strcmp(s_free.tipo, "drift") == 0
        && strcmp(s_free.pista, trackName) == 0) {
        if (points >= s_free.objetivo) {
            s_free.done = true;
            SaveAddMoney(s_free.recompensa);
            snprintf(s_toast, sizeof(s_toast),
                     "EVENTO DRIFT COMPLETADO: %.96s  (+$%d)",
                     s_free.desc[0] ? s_free.desc : s_free.id, s_free.recompensa);
            s_toastClock = 4.0f;
            s_armed = false;
            return &s_free;
        }
        return NULL;
    }
    for (int i = 0; i < s_count; i++) {
        EventoDef *e = &s_evts[i];
        if (e->done || strcmp(e->tipo, "drift") != 0 || !ReqOk(e)) continue;
        if (strcmp(e->pista, trackName) != 0) continue;
        if (points < e->objetivo) continue;
        e->done = true;
        SaveSetOptionInt(SaveKey(e->id), 1);
        SaveAddMoney(e->recompensa);
        snprintf(s_toast, sizeof(s_toast), "EVENTO DRIFT COMPLETADO: %.96s  (+$%d)",
                 e->desc[0] ? e->desc : e->id, e->recompensa);
        s_toastClock = 4.0f;
        return e;
    }
    return NULL;
}

void EventosNotifyDuel(const char *trackName, bool won)
{
    EventosLoad();
    if (!trackName || !won) return;
    for (int i = 0; i < s_count; i++) {
        EventoDef *e = &s_evts[i];
        if (e->done || strcmp(e->tipo, "duelo") != 0 || !ReqOk(e)) continue;
        if (strcmp(e->pista, trackName) != 0) continue;
        e->done = true;
        SaveSetOptionInt(SaveKey(e->id), 1);
        SaveAddMoney(e->recompensa);
        snprintf(s_toast, sizeof(s_toast), "EVENTO COMPLETADO: %.96s  (+$%d)",
                 e->desc[0] ? e->desc : e->id, e->recompensa);
        s_toastClock = 4.0f;
    }
}

const EventoDef *EventosArmada(void)
{
    EventosLoad();
    if (!s_armed) return NULL;
    if (strcmp(s_armedId, EVENTO_FREE_ID) == 0) return &s_free;
    for (int i = 0; i < s_count; i++)
        if (strcmp(s_evts[i].id, s_armedId) == 0) return &s_evts[i];
    return NULL;
}

/* Carrera rapida: arma un evento sintetico (sprint/velocidad/drift) sin
   tocar el catalogo ni el save de eventos de la campana. */
void EventosArmFree(const EventoDef *def)
{
    if (def == NULL || def->tipo[0] == '\0') { s_armed = false; return; }
    s_free = *def;
    snprintf(s_free.id, sizeof(s_free.id), "%s", EVENTO_FREE_ID);
    snprintf(s_armedId, sizeof(s_armedId), "%s", EVENTO_FREE_ID);
    s_armed = true;
}

void EventosArm(const char *id)
{
    EventosLoad();
    if (!id) { s_armed = false; return; }
    for (int i = 0; i < s_count; i++) {
        if (strcmp(s_evts[i].id, id) != 0) continue;
        /* H6: ademas del sprint se puede armar un checkpoint de velocidad
           (gate en vivo a lo largo de la ruta). */
        if ((strcmp(s_evts[i].tipo, "sprint") != 0
             && strcmp(s_evts[i].tipo, "velocidad") != 0) || s_evts[i].done
            || !ReqOk(&s_evts[i])) {
            s_armed = false;
            return;
        }
        snprintf(s_armedId, sizeof(s_armedId), "%s", s_evts[i].id);
        s_armed = true;
        return;
    }
    s_armed = false;
}

void EventosDisarm(void)
{
    s_armed = false;
}

bool EventosSprintActivo(const char *trackName)
{
    const EventoDef *e = EventosArmada();
    return e != NULL && strcmp(e->tipo, "sprint") == 0
        && trackName != NULL && strcmp(e->pista, trackName) == 0;
}

/* A5 (FEEDBACK P0): solo el evento armado tipo drift activa el pago de
   dinero por drift; en el resto de modos son solo puntuacion. */
bool EventosDriftActivo(const char *trackName)
{
    const EventoDef *e = EventosArmada();
    return e != NULL && strcmp(e->tipo, "drift") == 0
        && trackName != NULL && strcmp(e->pista, trackName) == 0;
}

const EventoDef *EventosNotifySprint(const char *trackName, float time)
{
    EventosLoad();
    if (EventosFreeArmado() && strcmp(s_free.tipo, "sprint") == 0
        && strcmp(s_free.pista, trackName) == 0) {
        s_armed = false;
        if (time > s_free.objetivo) {
            snprintf(s_toast, sizeof(s_toast),
                     "SPRINT FALLIDO: %.96s  (%.2fs > %.2fs)",
                     s_free.desc[0] ? s_free.desc : s_free.id, time, s_free.objetivo);
            s_toastClock = 4.0f;
            return NULL;
        }
        SaveAddMoney(s_free.recompensa);
        snprintf(s_toast, sizeof(s_toast),
                 "SPRINT COMPLETADO: %.96s  (+$%d)",
                 s_free.desc[0] ? s_free.desc : s_free.id, s_free.recompensa);
        s_toastClock = 4.0f;
        return &s_free;
    }
    s_armed = false;
    if (!trackName || time <= 0.0f) return NULL;
    for (int i = 0; i < s_count; i++) {
        EventoDef *e = &s_evts[i];
        if (e->done || strcmp(e->tipo, "sprint") != 0 || !ReqOk(e)) continue;
        if (strcmp(e->pista, trackName) != 0) continue;
        if (strcmp(e->id, s_armedId) != 0 && s_armedId[0] != '\0') continue;
        if (e->objetivo > 0.0f && time > e->objetivo) {
            snprintf(s_toast, sizeof(s_toast),
                     "SPRINT FALLIDO: %.96s  (%.2fs > %.2fs)",
                     e->desc[0] ? e->desc : e->id, time, e->objetivo);
            s_toastClock = 4.0f;
            return NULL;
        }
        e->done = true;
        SaveSetOptionInt(SaveKey(e->id), 1);
        SaveAddMoney(e->recompensa);
        snprintf(s_toast, sizeof(s_toast), "SPRINT COMPLETADO: %.96s  (+$%d)",
                 e->desc[0] ? e->desc : e->id, e->recompensa);
        s_toastClock = 4.0f;
        return e;
    }
    return NULL;
}

/* J4: punto y rumbo de la meta del sprint armado. En pistas modelo y
   Mundo sale por indice de centerline; en Japon se camina la carretera
   desde la salida (una vez por evento, cacheado). */
static Vector3 s_metaPos;
static float s_metaYaw = 0.0f;
static bool s_metaValid = false;
static char s_metaId[EVENTO_ID_MAX] = "";

bool EventosSprintMeta(Vector3 *outPos, float *outYaw)
{
    const EventoDef *sev = EventosArmada();
    if (sev == NULL || strcmp(sev->tipo, "sprint") != 0 || sev->meta <= 0.0f)
        return false;
    if (strcmp(s_metaId, sev->id) != 0) {
        s_metaValid = false;
        snprintf(s_metaId, sizeof(s_metaId), "%s", sev->id);
        if (!TrackIsJaponTrack() && !TrackIsModelTrack()) {
            int n = WorldRouteCount();
            if (n > 2) {
                int idx = (int)(sev->meta * (float)n) % n;
                if (idx < 0) idx += n;
                s_metaPos = WorldRoutePoint(idx);
                Vector3 b = WorldRoutePoint((idx + 1) % n);
                s_metaYaw = atan2f(-(b.x - s_metaPos.x), -(b.z - s_metaPos.z));
                s_metaValid = true;
            }
        } else if (TrackIsModelTrack()) {
            int n = RouteCount();
            if (RouteActive() && n > 2) {
                int idx = (int)(sev->meta * (float)n) % n;
                if (idx < 0) idx += n;
                s_metaPos = RoutePointAt(idx);
                Vector3 b = RoutePointAt(idx + 1);
                s_metaYaw = atan2f(-(b.x - s_metaPos.x), -(b.z - s_metaPos.z));
                s_metaValid = true;
            }
        } else {
            /* la caminata por respawn desviaba la meta fuera de la carretera
               (llegaba al final de la ruta con d grande): usar la centerline
               como en las otras pistas; la fraccion de indice coincide con la
               u que mide JaponProgressAt */
            int n = JaponRouteCount();
            if (n > 2) {
                int idx = (int)(sev->meta * (float)n) % n;
                if (idx < 0) idx += n;
                s_metaPos = JaponRoutePoint(idx);
                Vector3 b = JaponRoutePoint((idx + 1) % n);
                s_metaYaw = atan2f(-(b.x - s_metaPos.x), -(b.z - s_metaPos.z));
                s_metaValid = true;
            }
        }
    }
    if (!s_metaValid) return false;
    if (outPos) *outPos = s_metaPos;
    if (outYaw) *outYaw = s_metaYaw;
    return true;
}

void EventosToastDraw(void)
{
    if (s_toastClock <= 0.0f) return;
    float s = UIHudS();
    int w = UIMeasureText(s_toast, (int)(15 * s));
    int x = GetScreenWidth() / 2 - w / 2;
    int y = (int)(40 * s);
    DrawRectangle(x - (int)(12 * s), y - (int)(6 * s), w + (int)(24 * s),
                  (int)(28 * s), Fade(BLACK, 0.75f));
    UIText(s_toast, x, y, (int)(15 * s), UI_ACCENT);
}
