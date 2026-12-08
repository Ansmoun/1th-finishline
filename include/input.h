#ifndef INPUT_H
#define INPUT_H

#include "raylib.h"
#include <stdbool.h>

typedef enum {
    INPUT_ACCELERATE,
    INPUT_BRAKE,
    INPUT_LEFT,
    INPUT_RIGHT,
    INPUT_HANDBRAKE,
    INPUT_NITRO,
    INPUT_ACTION_COUNT
} GameAction;

struct Car;

void InitInputSystem(void);
int GetActionKey(GameAction action);
void SetActionKey(GameAction action, int key);
bool IsActionDown(GameAction action);
bool IsActionPressed(GameAction action);

bool IsMenuUpPressed(void);
bool IsMenuDownPressed(void);
bool IsMenuLeftPressed(void);
bool IsMenuRightPressed(void);
bool IsMenuConfirmPressed(void);

void UpdateSystemInputs(bool *devMode);
void UpdateDeveloperShortcuts(bool *devMode, struct Car *playerCar);

bool IsGameplayExitPressed(void);
const char *GetKeyNameStr(int key);

#endif
