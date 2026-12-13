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
/* Driver virtual E2E (SHAKOTAN_AUTOPLAY_DRIVE): cuando esta activo,
   IsActionDown devuelve el estado inyectado y ignora teclado/gamepad.
   Solo para harnesses; no afecta el juego normal. */
void InputVirtualSetEnabled(bool on);
bool InputVirtualEnabled(void);
void InputVirtualSet(GameAction action, bool down);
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
