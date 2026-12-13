#define _DEFAULT_SOURCE
#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#define SAVE_VERSION 1
#define SAVE_SLOT_N 3
#define SAVE_INI_PATH "build/save.ini"
#define SAVE_META_PATH "build/save.meta"
#define SAVE_TMP_PATH "build/save.ini.tmp"
#define SAVE_VERDICTS_PATH "build/cars_verdicts.txt"
#define SAVE_AUTOSAVE_PERIOD 10.0f
#define SAVE_CAR_ID_MAX 128
#define SAVE_TRACK_MAX 96
#define SAVE_SECTION_MAX 212

typedef struct {
    char *key;
    int value;
} SaveOption;

typedef struct {
    char track[SAVE_TRACK_MAX];
    char car[SAVE_CAR_ID_MAX];
    float best;
} SaveRecord;

#define SAVE_CAR_VINYL_MAX 64
#define SAVE_CAR_VLAYERS_MAX 640

typedef struct {
    char carId[SAVE_CAR_ID_MAX];
    int colorIdx;
    int spoiler;
    int spoilerCol;
    int wheels;
    char vinyl[SAVE_CAR_VINYL_MAX];
    float vx, vy, vsc;
    int vrot;
    int vflip;
    /* A5 (#25/#26): pintura por region (indice en la paleta de ALFA,
       0 = original) y rin montado desde otro coche del catalogo. */
    int paintBody;
    int paintInterior;
    int wheelSrc;
    /* Vinilos multi-capa (capa: nombre|x|y|escala|rot|flip; separadas
       por ';') y pintura inteligente de 2 tonos + color de rin. */
    char vlayers[SAVE_CAR_VLAYERS_MAX];
    int paintBody2;
    int paintInterior2;
    int paintWheel;
    /* Hito 8: desgaste del coche por uso e impactos (0 = nuevo,
       100 = gastado); la reparacion en taller lo vuelve a 0. */
    int wear;
} SaveCar;

typedef struct {
    char clave[SAVE_VERDICT_KEY_MAX];
    int verdict;
    char note[SAVE_VERDICT_NOTE_MAX];
} SaveVerdict;

static bool s_loaded = false;
static bool s_dirty = false;
static float s_autosaveTimer = 0.0f;

static int s_money = 0;

static SaveOption *s_options = NULL;
static int s_optionCount = 0;
static int s_optionCap = 0;

static int s_actionKeys[6] = { 0, 0, 0, 0, 0, 0 };

static SaveRecord *s_records = NULL;
static int s_recordCount = 0;
static int s_recordCap = 0;

static SaveCar *s_cars = NULL;
static int s_carCount = 0;
static int s_carCap = 0;

static SaveVerdict *s_verdicts = NULL;
static int s_verdictCount = 0;
static int s_verdictCap = 0;

static char *StrDup(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

static void EnsureBuildDir(void) {
    mkdir("build", 0755);
}

static char *Trim(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n')) {
        s[n - 1] = '\0';
        n--;
    }
    return s;
}

static SaveOption *FindOption(const char *key) {
    for (int i = 0; i < s_optionCount; i++) {
        if (strcmp(s_options[i].key, key) == 0) return &s_options[i];
    }
    return NULL;
}

void SaveSetOptionInt(const char *key, int value) {
    if (!key || !key[0]) return;
    SaveOption *o = FindOption(key);
    if (o) {
        if (o->value == value) return;
        o->value = value;
    } else {
        if (s_optionCount == s_optionCap) {
            s_optionCap = s_optionCap ? s_optionCap * 2 : 8;
            s_options = realloc(s_options, sizeof(SaveOption) * (size_t)s_optionCap);
        }
        s_options[s_optionCount].key = StrDup(key);
        s_options[s_optionCount].value = value;
        s_optionCount++;
    }
    s_dirty = true;
}

int SaveGetOptionInt(const char *key, int def) {
    SaveOption *o = key ? FindOption(key) : NULL;
    return o ? o->value : def;
}

int SaveGetMoney(void) {
    return s_money;
}

void SaveSetMoney(int amount) {
    if (amount < 0) amount = 0;
    if (amount == s_money) return;
    s_money = amount;
    s_dirty = true;
}

void SaveAddMoney(int delta) {
    SaveSetMoney(s_money + delta);
}

static int ActionIndexFromName(const char *name) {
    static const char *names[6] = { "accelerate", "brake", "left", "right", "handbrake", "nitro" };
    for (int i = 0; i < 6; i++) {
        if (strcmp(name, names[i]) == 0) return i;
    }
    return -1;
}

int SaveGetActionKey(int action) {
    if (action < 0 || action >= 6) return 0;
    return s_actionKeys[action];
}

void SaveSetActionKey(int action, int key) {
    if (action < 0 || action >= 6 || key <= 0) return;
    if (s_actionKeys[action] == key) return;
    s_actionKeys[action] = key;
    s_dirty = true;
}

static SaveRecord *FindRecord(const char *track, const char *car) {
    for (int i = 0; i < s_recordCount; i++) {
        if (strcmp(s_records[i].track, track) == 0 && strcmp(s_records[i].car, car) == 0) {
            return &s_records[i];
        }
    }
    return NULL;
}

float SaveGetRecord(const char *track, const char *car) {
    if (!track || !car) return 0.0f;
    SaveRecord *r = FindRecord(track, car);
    return r ? r->best : 0.0f;
}

float SaveGetBestRecordForTrack(const char *track) {
    if (!track) return 0.0f;
    float best = 0.0f;
    for (int i = 0; i < s_recordCount; i++) {
        if (strcmp(s_records[i].track, track) != 0) continue;
        if (s_records[i].best > 0.0f && (best <= 0.0f || s_records[i].best < best))
            best = s_records[i].best;
    }
    return best;
}

void SaveSetRecord(const char *track, const char *car, float time) {
    if (!track || !car || time <= 0.0f) return;
    SaveRecord *r = FindRecord(track, car);
    if (r) {
        if (r->best > 0.0f && r->best <= time) return;
        r->best = time;
    } else {
        if (s_recordCount == s_recordCap) {
            s_recordCap = s_recordCap ? s_recordCap * 2 : 16;
            s_records = realloc(s_records, sizeof(SaveRecord) * (size_t)s_recordCap);
        }
        snprintf(s_records[s_recordCount].track, sizeof(s_records[0].track), "%s", track);
        snprintf(s_records[s_recordCount].car, sizeof(s_records[0].car), "%s", car);
        s_records[s_recordCount].best = time;
        s_recordCount++;
    }
    s_dirty = true;
}

static SaveCar *FindCar(const char *carId) {
    for (int i = 0; i < s_carCount; i++) {
        if (strcmp(s_cars[i].carId, carId) == 0) return &s_cars[i];
    }
    return NULL;
}

int SaveGetCarColor(const char *carId) {
    SaveCar *c = carId ? FindCar(carId) : NULL;
    return c ? c->colorIdx : 0;
}

static SaveCar *CarFindOrCreate(const char *carId) {
    SaveCar *c = FindCar(carId);
    if (c) return c;
    if (s_carCount == s_carCap) {
        s_carCap = s_carCap ? s_carCap * 2 : 8;
        s_cars = realloc(s_cars, sizeof(SaveCar) * (size_t)s_carCap);
    }
    c = &s_cars[s_carCount++];
    memset(c, 0, sizeof(*c));
    snprintf(c->carId, sizeof(c->carId), "%s", carId);
    return c;
}

void SaveSetCarColor(const char *carId, int colorIdx) {
    if (!carId || !carId[0]) return;
    SaveCar *c = CarFindOrCreate(carId);
    if (c->colorIdx == colorIdx) return;
    c->colorIdx = colorIdx;
    s_dirty = true;
}

void SaveSetCarTuning(const char *carId, int spoiler, int spoilerCol, int wheelSet) {
    if (!carId || !carId[0]) return;
    SaveCar *c = CarFindOrCreate(carId);
    if (c->spoiler == spoiler && c->spoilerCol == spoilerCol && c->wheels == wheelSet)
        return;
    c->spoiler = spoiler;
    c->spoilerCol = spoilerCol;
    c->wheels = wheelSet;
    s_dirty = true;
}

void SaveGetCarTuning(const char *carId, int *spoiler, int *spoilerCol, int *wheelSet) {
    SaveCar *c = carId ? FindCar(carId) : NULL;
    if (spoiler) *spoiler = c ? c->spoiler : 0;
    if (spoilerCol) *spoilerCol = c ? c->spoilerCol : 0;
    if (wheelSet) *wheelSet = c ? c->wheels : 0;
}

void SaveSetCarVinyl(const char *carId, const char *png, float x, float y,
                     float scale, int rotSteps, int flipH) {
    if (!carId || !carId[0]) return;
    const char *name = (png && png[0]) ? png : "";
    if (!name[0] && !FindCar(carId)) return;   /* borrar sin entrada: no-op */
    SaveCar *c = CarFindOrCreate(carId);
    if (strcmp(c->vinyl, name) == 0 && c->vx == x && c->vy == y && c->vsc == scale
        && c->vrot == rotSteps && c->vflip == flipH)
        return;
    snprintf(c->vinyl, sizeof(c->vinyl), "%s", name);
    c->vx = x;
    c->vy = y;
    c->vsc = scale;
    c->vrot = rotSteps;
    c->vflip = flipH;
    s_dirty = true;
}

bool SaveGetCarVinyl(const char *carId, char *png, int pngMax, float *x, float *y,
                     float *scale, int *rotSteps, int *flipH) {
    SaveCar *c = carId ? FindCar(carId) : NULL;
    if (!c || !c->vinyl[0]) return false;
    if (png && pngMax > 0) snprintf(png, (size_t)pngMax, "%s", c->vinyl);
    if (x) *x = c->vx;
    if (y) *y = c->vy;
    if (scale) *scale = c->vsc;
    if (rotSteps) *rotSteps = c->vrot;
    if (flipH) *flipH = c->vflip;
    return true;
}

/* A5 (#25/#26): pintura por region y rin desde otro coche. Persistencia
   en la seccion [car:...] del save; 0 = original/propio. */
void SaveSetCarPaint(const char *carId, int region, int colorIdx) {
    if (!carId || !carId[0] || region < 0 || region > 1) return;
    SaveCar *c = CarFindOrCreate(carId);
    int *campo = (region == 0) ? &c->paintBody : &c->paintInterior;
    if (*campo == colorIdx) return;
    *campo = colorIdx;
    s_dirty = true;
}

int SaveGetCarPaint(const char *carId, int region) {
    SaveCar *c = carId ? FindCar(carId) : NULL;
    if (!c) return 0;
    return (region == 0) ? c->paintBody : c->paintInterior;
}

void SaveSetCarWheelFrom(const char *carId, int srcCar) {
    if (!carId || !carId[0]) return;
    SaveCar *c = CarFindOrCreate(carId);
    if (c->wheelSrc == srcCar) return;
    c->wheelSrc = srcCar;
    s_dirty = true;
}

int SaveGetCarWheelFrom(const char *carId) {
    SaveCar *c = carId ? FindCar(carId) : NULL;
    return c ? c->wheelSrc : 0;
}

void SaveSetCarWear(const char *carId, int wear) {
    if (!carId || !carId[0]) return;
    if (wear < 0) wear = 0;
    if (wear > 100) wear = 100;
    SaveCar *c = CarFindOrCreate(carId);
    if (c->wear == wear) return;
    c->wear = wear;
    s_dirty = true;
}

int SaveGetCarWear(const char *carId) {
    SaveCar *c = carId ? FindCar(carId) : NULL;
    return c ? c->wear : 0;
}

/* Vinilos multi-capa: paquete compacto "nom|x|y|esc|rot|flip;...".
   Cadena vacia = sin capas (limpia). Los nombres de PNG no traen ';' ni
   '|'; el parser de VinylRestore tambien filtra por seguridad. */
void SaveSetCarVinylLayers(const char *carId, const char *packed) {
    if (!carId || !carId[0]) return;
    const char *v = (packed && packed[0]) ? packed : "";
    if (!v[0] && !FindCar(carId)) return;
    SaveCar *c = CarFindOrCreate(carId);
    if (strcmp(c->vlayers, v) == 0) return;
    snprintf(c->vlayers, sizeof(c->vlayers), "%.*s",
             (int)sizeof(c->vlayers) - 1, v);
    s_dirty = true;
}

int SaveGetCarVinylLayers(const char *carId, char *out, int outMax) {
    SaveCar *c = carId ? FindCar(carId) : NULL;
    if (!out || outMax <= 0) return 0;
    if (out) out[0] = '\0';
    if (!c || !c->vlayers[0]) return 0;
    snprintf(out, (size_t)outMax, "%.*s", outMax - 1, c->vlayers);
    return 1;
}

/* Pintura inteligente: segundo tono de carroceria/interior y color de
   rin (indice en la paleta, 0 = original). */
void SaveSetCarPaint2(const char *carId, int region, int colorIdx) {
    if (!carId || !carId[0] || region < 0 || region > 2) return;
    SaveCar *c = CarFindOrCreate(carId);
    int *campo = (region == 0) ? &c->paintBody2
               : (region == 1) ? &c->paintInterior2 : &c->paintWheel;
    if (*campo == colorIdx) return;
    *campo = colorIdx;
    s_dirty = true;
}

int SaveGetCarPaint2(const char *carId, int region) {
    SaveCar *c = carId ? FindCar(carId) : NULL;
    if (!c) return 0;
    return (region == 0) ? c->paintBody2
         : (region == 1) ? c->paintInterior2 : c->paintWheel;
}

static SaveVerdict *FindVerdict(const char *clave) {
    for (int i = 0; i < s_verdictCount; i++) {
        if (strcmp(s_verdicts[i].clave, clave) == 0) return &s_verdicts[i];
    }
    return NULL;
}

int SaveGetVerdict(const char *clave) {
    SaveVerdict *v = clave ? FindVerdict(clave) : NULL;
    return v ? v->verdict : 0;
}

const char *SaveGetVerdictNote(const char *clave) {
    SaveVerdict *v = clave ? FindVerdict(clave) : NULL;
    return v ? v->note : "";
}

int SaveVerdictCount(void) {
    return s_verdictCount;
}

void SaveSetVerdict(const char *clave, int verdict, const char *note) {
    if (!clave || !clave[0]) return;
    SaveVerdict *v = FindVerdict(clave);
    if (v) {
        v->verdict = verdict;
        if (note) snprintf(v->note, sizeof(v->note), "%s", note);
    } else {
        if (s_verdictCount == s_verdictCap) {
            s_verdictCap = s_verdictCap ? s_verdictCap * 2 : 16;
            s_verdicts = realloc(s_verdicts, sizeof(SaveVerdict) * (size_t)s_verdictCap);
        }
        snprintf(s_verdicts[s_verdictCount].clave, SAVE_VERDICT_KEY_MAX, "%s", clave);
        s_verdicts[s_verdictCount].verdict = verdict;
        snprintf(s_verdicts[s_verdictCount].note, SAVE_VERDICT_NOTE_MAX, "%s",
                 note ? note : "");
        s_verdictCount++;
    }
    s_dirty = true;
}

static void ImportViewerVerdicts(void) {
    FILE *f = fopen(SAVE_VERDICTS_PATH, "r");
    if (!f) return;
    char linea[512];
    while (fgets(linea, sizeof(linea), f)) {
        char clave[196] = "";
        char v[8] = "";
        char nota[SAVE_VERDICT_NOTE_MAX] = "";
        int leidos = sscanf(linea, "%195[^\t]\t%7s\t%189[^\n]", clave, v, nota);
        if (leidos < 2) continue;
        int verdict = 0;
        if (strcmp(v, "PASA") == 0) verdict = 1;
        else if (strcmp(v, "NO") == 0) verdict = 2;
        char *p = nota;
        while (*p == ' ' || *p == '\t') p++;
        SaveVerdict *old = FindVerdict(clave);
        if (!old) SaveSetVerdict(clave, verdict, p);
    }
    fclose(f);
    s_dirty = true;
}

static void SetLineValue(char *section, char *key, char *value) {
    if (strcmp(section, "money") == 0) {
        if (strcmp(key, "amount") == 0) s_money = atoi(value);
    } else if (strcmp(section, "options") == 0) {
        SaveOption *o = FindOption(key);
        if (!o) SaveSetOptionInt(key, atoi(value));
        else o->value = atoi(value);
    } else if (strcmp(section, "input") == 0) {
        int idx = ActionIndexFromName(key);
        if (idx >= 0) s_actionKeys[idx] = atoi(value);
    } else if (strncmp(section, "car:", 4) == 0) {
        char cid[SAVE_CAR_ID_MAX];
        snprintf(cid, sizeof(cid), "%.*s", SAVE_CAR_ID_MAX - 1, section + 4);
        SaveCar *c = CarFindOrCreate(cid);
        if (strcmp(key, "color") == 0)          c->colorIdx = atoi(value);
        else if (strcmp(key, "spoiler") == 0)   c->spoiler = atoi(value);
        else if (strcmp(key, "tuncolor") == 0)  c->spoilerCol = atoi(value);
        else if (strcmp(key, "wheels") == 0)    c->wheels = atoi(value);
        else if (strcmp(key, "paintbody") == 0)     c->paintBody = atoi(value);
        else if (strcmp(key, "paintinterior") == 0) c->paintInterior = atoi(value);
        else if (strcmp(key, "wheelsrc") == 0)      c->wheelSrc = atoi(value);
        else if (strcmp(key, "paintbody2") == 0)     c->paintBody2 = atoi(value);
        else if (strcmp(key, "paintinterior2") == 0) c->paintInterior2 = atoi(value);
        else if (strcmp(key, "paintwheel") == 0)     c->paintWheel = atoi(value);
        else if (strcmp(key, "wear") == 0)           c->wear = atoi(value);
        else if (strcmp(key, "vlayers") == 0)
            snprintf(c->vlayers, sizeof(c->vlayers), "%.*s",
                     (int)sizeof(c->vlayers) - 1, value);
        else if (strcmp(key, "vinyl") == 0)     snprintf(c->vinyl, sizeof(c->vinyl), "%.*s", (int)sizeof(c->vinyl) - 1, value);
        else if (strcmp(key, "vx") == 0)        c->vx = (float)atof(value);
        else if (strcmp(key, "vy") == 0)        c->vy = (float)atof(value);
        else if (strcmp(key, "vsc") == 0)       c->vsc = (float)atof(value);
        else if (strcmp(key, "vrot") == 0)      c->vrot = atoi(value);
        else if (strcmp(key, "vflip") == 0)     c->vflip = atoi(value);
    } else if (strncmp(section, "record:", 7) == 0) {
        if (strcmp(key, "best") == 0) {
            char sep[128];
            snprintf(sep, sizeof(sep), "%.*s", (int)sizeof(sep) - 1, section + 7);
            char *bar = strchr(sep, '|');
            if (bar) {
                *bar = '\0';
                if (s_recordCount == s_recordCap) {
                    s_recordCap = s_recordCap ? s_recordCap * 2 : 16;
                    s_records = realloc(s_records, sizeof(SaveRecord) * (size_t)s_recordCap);
                }
                snprintf(s_records[s_recordCount].track, SAVE_TRACK_MAX, "%.*s", SAVE_TRACK_MAX - 1, sep);
                snprintf(s_records[s_recordCount].car, SAVE_CAR_ID_MAX, "%.*s", SAVE_CAR_ID_MAX - 1, bar + 1);
                s_records[s_recordCount].best = (float)atof(value);
                s_recordCount++;
            }
        }
    } else if (strncmp(section, "verdict:", 8) == 0) {
        if (s_verdictCount == s_verdictCap) {
            s_verdictCap = s_verdictCap ? s_verdictCap * 2 : 16;
            s_verdicts = realloc(s_verdicts, sizeof(SaveVerdict) * (size_t)s_verdictCap);
        }
        SaveVerdict *v = &s_verdicts[s_verdictCount];
        snprintf(v->clave, SAVE_VERDICT_KEY_MAX, "%.*s", SAVE_VERDICT_KEY_MAX - 1, section + 8);
        if (strcmp(key, "verdict") == 0) v->verdict = atoi(value);
        else if (strcmp(key, "note") == 0) snprintf(v->note, SAVE_VERDICT_NOTE_MAX, "%s", value);
        else v->verdict = 0;
        s_verdictCount++;
    }
}

/* Q2: slots de partida. Slot 0 = build/save.ini (compat), resto
   build/save.<n>.ini; la eleccion vive en build/save.meta. */
static int s_slot = 0;
static bool s_metaRead = false;

static const char *SlotIniPath(int slot) {
    static char p[64];
    if (slot <= 0) return SAVE_INI_PATH;
    snprintf(p, sizeof(p), "build/save.%d.ini", slot);
    return p;
}

static const char *SlotTmpPath(int slot) {
    static char p[64];
    if (slot <= 0) return SAVE_TMP_PATH;
    snprintf(p, sizeof(p), "build/save.%d.ini.tmp", slot);
    return p;
}

static void MetaRead(void) {
    if (s_metaRead) return;
    s_metaRead = true;
    FILE *f = fopen(SAVE_META_PATH, "r");
    if (!f) return;
    char line[64];
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "slot=", 5) == 0) {
            int v = atoi(line + 5);
            if (v >= 0 && v < SAVE_SLOT_N) s_slot = v;
        }
    }
    fclose(f);
}

static void MetaWrite(void) {
    FILE *f = fopen(SAVE_META_PATH, "w");
    if (!f) return;
    fprintf(f, "slot=%d\n", s_slot);
    fclose(f);
}

int SaveGetSlot(void) {
    MetaRead();
    return s_slot;
}

int SaveSlotCount(void) { return SAVE_SLOT_N; }

void SaveResetForTest(void);

void SaveSwitchSlot(int slot) {
    MetaRead();
    if (slot < 0 || slot >= SAVE_SLOT_N || slot == s_slot) return;
    SavePersist();
    SaveResetForTest();
    s_slot = slot;
    MetaWrite();
    s_metaRead = true;
    SaveInit();
    fprintf(stderr, "SAVE: cambiado a slot %d\n", slot);
}

/* Q2: FNV-1a 32 bits para el checksum de integridad. */
static unsigned int FnvHash(const unsigned char *data, size_t n) {
    unsigned int h = 2166136261u;
    for (size_t i = 0; i < n; i++) {
        h ^= data[i];
        h *= 16777619u;
    }
    return h;
}

static char *ReadFileAll(const char *path, long *outLen) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 0) { fclose(f); return NULL; }
    char *buf = (char *)malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t rd = fread(buf, 1, (size_t)n, f);
    fclose(f);
    buf[rd] = '\0';
    if (outLen) *outLen = (long)rd;
    return buf;
}

static bool NextLine(char **pp, char *end, char *out, int outMax) {
    if (*pp >= end) return false;
    char *nl = memchr(*pp, '\n', (size_t)(end - *pp));
    size_t L = nl ? (size_t)(nl - *pp) : (size_t)(end - *pp);
    if (L >= (size_t)outMax) L = (size_t)outMax - 1;
    memcpy(out, *pp, L);
    out[L] = '\0';
    *pp += L + (nl ? 1 : 0);
    return true;
}

static void LoadIni(const char *path) {
    long len = 0;
    char *content = ReadFileAll(path, &len);
    if (!content) return;
    long bodyLen = len;
    for (long i = 0; i < len; i++) {
        bool lineStart = (i == 0 || content[i - 1] == '\n');
        if (lineStart && strncmp(content + i, "checksum=", 9) == 0) {
            bodyLen = i;
            unsigned int expected = (unsigned int)strtoul(content + i + 9, NULL, 16);
            unsigned int got = FnvHash((const unsigned char *)content, (size_t)i);
            if (got != expected) {
                char corrupt[192];
                snprintf(corrupt, sizeof(corrupt), "%.150s.corrupt", path);
                fprintf(stderr, "SAVE: checksum invalido en %s (guardado en %s, partida nueva)\n",
                    path, corrupt);
                rename(path, corrupt);
                free(content);
                return;
            }
            break;
        }
    }
    char linea[1024];
    char section[SAVE_SECTION_MAX] = "";
    char pendingClave[SAVE_VERDICT_KEY_MAX] = "";
    int pendingVerdict = 0;
    char pendingNote[SAVE_VERDICT_NOTE_MAX] = "";
    char *pcur = content;
    while (NextLine(&pcur, content + bodyLen, linea, (int)sizeof(linea))) {
        char *s = Trim(linea);
        if (!s[0] || s[0] == ';' || s[0] == '#') continue;
        if (s[0] == '[') {
            if (pendingClave[0]) {
                SaveSetVerdict(pendingClave, pendingVerdict, pendingNote);
                pendingClave[0] = '\0';
            }
            char *end = strchr(s, ']');
            if (end) {
                *end = '\0';
                snprintf(section, sizeof(section), "%s", Trim(s + 1));
                pendingClave[0] = '\0';
                if (strncmp(section, "verdict:", 8) == 0) {
                    snprintf(pendingClave, sizeof(pendingClave), "%.*s", (int)sizeof(pendingClave) - 1, section + 8);
                    pendingVerdict = 0;
                    pendingNote[0] = '\0';
                }
            }
            continue;
        }
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = '\0';
        char *key = Trim(s);
        char *value = Trim(eq + 1);
        if (pendingClave[0]) {
            if (strcmp(key, "verdict") == 0) pendingVerdict = atoi(value);
            else if (strcmp(key, "note") == 0) snprintf(pendingNote, sizeof(pendingNote), "%s", value);
            continue;
        }
        SetLineValue(section, key, value);
    }
    if (pendingClave[0]) SaveSetVerdict(pendingClave, pendingVerdict, pendingNote);
    free(content);
}

static void WriteIni(const char *path) {
    FILE *f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "ver=%d\n", SAVE_VERSION);
    fprintf(f, "\n[money]\namount=%d\n", s_money);

    fprintf(f, "\n[options]\n");
    for (int i = 0; i < s_optionCount; i++) {
        fprintf(f, "%s=%d\n", s_options[i].key, s_options[i].value);
    }

    fprintf(f, "\n[input]\n");
    static const char *actionNames[6] = { "accelerate", "brake", "left", "right", "handbrake", "nitro" };
    for (int i = 0; i < 6; i++) {
        if (s_actionKeys[i] > 0) fprintf(f, "%s=%d\n", actionNames[i], s_actionKeys[i]);
    }

    for (int i = 0; i < s_carCount; i++) {
        fprintf(f, "\n[car:%s]\ncolor=%d\nspoiler=%d\ntuncolor=%d\nwheels=%d\n"
                   "paintbody=%d\npaintinterior=%d\nwheelsrc=%d\n"
                   "paintbody2=%d\npaintinterior2=%d\npaintwheel=%d\nwear=%d\n",
                s_cars[i].carId, s_cars[i].colorIdx, s_cars[i].spoiler,
                s_cars[i].spoilerCol, s_cars[i].wheels,
                s_cars[i].paintBody, s_cars[i].paintInterior, s_cars[i].wheelSrc,
                s_cars[i].paintBody2, s_cars[i].paintInterior2, s_cars[i].paintWheel,
                s_cars[i].wear);
        if (s_cars[i].vlayers[0])
            fprintf(f, "vlayers=%s\n", s_cars[i].vlayers);
        if (s_cars[i].vinyl[0])
            fprintf(f, "vinyl=%s\nvx=%.4f\nvy=%.4f\nvsc=%.4f\nvrot=%d\nvflip=%d\n",
                    s_cars[i].vinyl, s_cars[i].vx, s_cars[i].vy, s_cars[i].vsc,
                    s_cars[i].vrot, s_cars[i].vflip);
    }

    for (int i = 0; i < s_recordCount; i++) {
        fprintf(f, "\n[record:%s|%s]\nbest=%.3f\n", s_records[i].track, s_records[i].car,
                s_records[i].best);
    }

    for (int i = 0; i < s_verdictCount; i++) {
        fprintf(f, "\n[verdict:%s]\nverdict=%d\nnote=%s\n", s_verdicts[i].clave,
                s_verdicts[i].verdict, s_verdicts[i].note);
    }
    fclose(f);
}

bool SaveIsDirty(void) {
    return s_dirty;
}

static void AppendChecksum(const char *path) {
    long len = 0;
    char *content = ReadFileAll(path, &len);
    if (!content) return;
    unsigned int h = FnvHash((const unsigned char *)content, (size_t)len);
    free(content);
    FILE *f = fopen(path, "a");
    if (!f) return;
    fprintf(f, "checksum=%08X\n", h);
    fclose(f);
}

void SavePersist(void) {
    if (!s_loaded) return;
    EnsureBuildDir();
    const char *dst = SlotIniPath(s_slot);
    const char *tmp = SlotTmpPath(s_slot);
    WriteIni(tmp);
    AppendChecksum(tmp);
    /* rename() reemplaza dst atomicamente en POSIX: con el remove()
     * previo, un crash entre ambas llamadas borraba el save entero
     * (progreso y tutorial_done perdidos, tutorial reaparecia). */
    if (rename(tmp, dst) != 0) {
        WriteIni(dst);
        AppendChecksum(dst);
    }
    s_dirty = false;
    s_autosaveTimer = 0.0f;
}

bool SaveAutosave(float dt) {
    if (!s_loaded || !s_dirty) return false;
    s_autosaveTimer += dt;
    if (s_autosaveTimer < SAVE_AUTOSAVE_PERIOD) return false;
    SavePersist();
    return true;
}

void SaveResetForTest(void) {
    for (int i = 0; i < s_optionCount; i++) free(s_options[i].key);
    free(s_options);
    s_options = NULL;
    s_optionCount = 0;
    s_optionCap = 0;
    free(s_records);
    s_records = NULL;
    s_recordCount = 0;
    s_recordCap = 0;
    free(s_cars);
    s_cars = NULL;
    s_carCount = 0;
    s_carCap = 0;
    free(s_verdicts);
    s_verdicts = NULL;
    s_verdictCount = 0;
    s_verdictCap = 0;
    memset(s_actionKeys, 0, sizeof(s_actionKeys));
    s_money = 0;
    s_loaded = false;
    s_dirty = false;
    s_autosaveTimer = 0.0f;
}

void SaveInit(void) {
    if (s_loaded) return;
    MetaRead();
    const char *forceFirstRun = getenv("SHAKOTAN_SAVE_NO_MIGRATE");
    LoadIni(SlotIniPath(s_slot));
    if (forceFirstRun == NULL) {
        bool haveVerdicts = s_verdictCount > 0;
        if (!haveVerdicts) {
            ImportViewerVerdicts();
        }
    }
    s_loaded = true;
}
