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

void SaveSetVerdict(const char *clave, int verdict, const char *note);
int  SaveGetVerdict(const char *clave);
const char *SaveGetVerdictNote(const char *clave);
int  SaveVerdictCount(void);

#endif
