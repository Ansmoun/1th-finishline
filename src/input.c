#include "input.h"
#include "car.h"
#include <stddef.h>

static int actionMapping[INPUT_ACTION_COUNT];

void InitInputSystem(void) {
    actionMapping[INPUT_ACCELERATE] = KEY_W;
    actionMapping[INPUT_BRAKE]      = KEY_S;
    actionMapping[INPUT_LEFT]       = KEY_A;
    actionMapping[INPUT_RIGHT]      = KEY_D;
    actionMapping[INPUT_HANDBRAKE]  = KEY_SPACE;
    actionMapping[INPUT_NITRO]      = KEY_LEFT_SHIFT;
}

int GetActionKey(GameAction action) {
    if (action < 0 || action >= INPUT_ACTION_COUNT) return 0;
    return actionMapping[action];
}

void SetActionKey(GameAction action, int key) {
    if (action >= 0 && action < INPUT_ACTION_COUNT) {
        actionMapping[action] = key;
    }
}

bool IsActionDown(GameAction action) {
    if (action < 0 || action >= INPUT_ACTION_COUNT) return false;
    return IsKeyDown(actionMapping[action]);
}

bool IsActionPressed(GameAction action) {
    if (action < 0 || action >= INPUT_ACTION_COUNT) return false;
    return IsKeyPressed(actionMapping[action]);
}

bool IsMenuUpPressed(void)      { return (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)); }
bool IsMenuDownPressed(void)    { return (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)); }
bool IsMenuLeftPressed(void)    { return (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)); }
bool IsMenuRightPressed(void)   { return (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)); }
bool IsMenuConfirmPressed(void) { return (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)); }

void UpdateSystemInputs(bool *devMode) {
    if (IsKeyPressed(KEY_F3)) {
        *devMode = !(*devMode);
    }
}

void UpdateDeveloperShortcuts(bool *devMode, struct Car *playerCar) {
    (void)devMode;
    if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyDown(KEY_LEFT_SHIFT)) {
        if (IsKeyPressed(KEY_ZERO)) SetTargetFPS(0);
        if (IsKeyPressed(KEY_ONE))  SetTargetFPS(60);
        if (IsKeyPressed(KEY_R) && playerCar != NULL) {
            playerCar->velocity = (Vector3){ 0.0f, 0.0f, 0.0f };
            playerCar->yawRate = 0.0f;
        }
    }
}

bool IsGameplayExitPressed(void) { return IsKeyPressed(KEY_ESCAPE); }

const char *GetKeyNameStr(int key) {
    if (key >= KEY_A && key <= KEY_Z) {
        static char letter[2] = {0};
        letter[0] = (char)key;
        return letter;
    }
    switch (key) {
        case KEY_SPACE:        return "ESPACIO";
        case KEY_ENTER:        return "ENTER";
        case KEY_UP:           return "ARRIBA";
        case KEY_DOWN:         return "ABAJO";
        case KEY_LEFT:         return "IZQUIERDA";
        case KEY_RIGHT:        return "DERECHA";
        case KEY_LEFT_SHIFT:   return "L-SHIFT";
        case KEY_LEFT_CONTROL: return "L-CTRL";
        case KEY_LEFT_ALT:     return "L-ALT";
        case KEY_ZERO:         return "0";
        case KEY_ONE:          return "1";
        case KEY_TWO:          return "2";
        default:               return "OTRA TECLA";
    }
}
