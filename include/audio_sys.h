#ifndef AUDIO_SYS_H
#define AUDIO_SYS_H

#include <stdbool.h>
#include "raylib.h"

typedef struct Car Car;

bool AudioSysInit(void);
void AudioSysUpdate(const Car *car, int curSlot, float dt);
void AudioSysShutdown(void);
/* U11: volumenes separados por bus (0..1): master (raylib), motor, sfx. */
void AudioSysSetVolumes(float master, float engine, float sfx);

#endif
