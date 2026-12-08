#ifndef SAVE_H
#define SAVE_H

#include <stdbool.h>

#define SAVE_VERDICT_KEY_MAX 196
#define SAVE_VERDICT_NOTE_MAX 190

void SaveInit(void);
bool SaveAutosave(float dt);
void SavePersist(void);
bool SaveIsDirty(void);

int  SaveGetMoney(void);
void SaveAddMoney(int delta);
void SaveSetMoney(int amount);

/* Q2: slots de partida (0..SaveSlotCount()-1). SaveSwitchSlot persiste
   el slot actual, recarga el elegido y recuerda la eleccion. */
int  SaveGetSlot(void);
int  SaveSlotCount(void);
void SaveSwitchSlot(int slot);

int  SaveGetOptionInt(const char *key, int def);
void SaveSetOptionInt(const char *key, int value);

int  SaveGetActionKey(int action);
void SaveSetActionKey(int action, int key);

void SaveSetRecord(const char *track, const char *car, float time);
float SaveGetRecord(const char *track, const char *car);
float SaveGetBestRecordForTrack(const char *track);

void SaveSetCarColor(const char *carId, int colorIdx);
int  SaveGetCarColor(const char *carId);

/* Tuning visual por coche (aleron, color del aleron, llantas). */
void SaveSetCarTuning(const char *carId, int spoiler, int spoilerCol, int wheelSet);
void SaveGetCarTuning(const char *carId, int *spoiler, int *spoilerCol, int *wheelSet);

/* Vinilo por coche (nombre del PNG en la carpeta de vinilos + transform).
   png = "" borra. El getter devuelve false si no hay vinilo guardado. */
void SaveSetCarVinyl(const char *carId, const char *png, float x, float y,
                     float scale, int rotSteps, int flipH);
bool SaveGetCarVinyl(const char *carId, char *png, int pngMax, float *x, float *y,
                     float *scale, int *rotSteps, int *flipH);

/* A5 (#25): pintura por region contra el contrato fijo con BRAVO.
   region 0 = carroceria, 1 = interior; colorIdx 0 = original (sin
   sobreescritura), >0 = indice en la paleta de la UI del garage. */
void SaveSetCarPaint(const char *carId, int region, int colorIdx);
int  SaveGetCarPaint(const char *carId, int region);

/* A5 (#26): rin montado desde otro coche del catalogo (0 = propio). */
void SaveSetCarWheelFrom(const char *carId, int srcCar);
int  SaveGetCarWheelFrom(const char *carId);

void SaveSetVerdict(const char *clave, int verdict, const char *note);
int  SaveGetVerdict(const char *clave);
const char *SaveGetVerdictNote(const char *clave);
int  SaveVerdictCount(void);

#endif
