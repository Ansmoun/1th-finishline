#ifndef AUDIO_SYS_H
#define AUDIO_SYS_H

#include <stdbool.h>
#include "raylib.h"

typedef struct Car Car;

bool AudioSysInit(void);
void AudioSysUpdate(const Car *car, int curSlot, float dt);
void AudioSysShutdown(void);

#endif
