#include "input.h"
#include "car.h"
#include "vbuttons.h"
#include <stddef.h>

/* U10: gamepad en menus y conduccion. Stick izquierdo con umbral y
   deteccion de flanco para navegacion; gatillos analogicos en carrera. */

#define GAMEPAD_STICK_THRESHOLD 0.35f
#define GAMEPAD_AXIS_TOTAL      6

static float s_axisPrev[GAMEPAD_AXIS_TOTAL] = { 0 };

static bool AxisCrossed(int axis, float dir)
{
    if (!IsGamepadAvailable(0)) return false;
    float cur = GetGamepadAxisMovement(0, axis);
    bool pressed = (cur * dir > GAMEPAD_STICK_THRESHOLD)
                && (s_axisPrev[axis] * dir <= GAMEPAD_STICK_THRESHOLD);
    return pressed;
}

static void AxisRemember(void)
{
    if (!IsGamepadAvailable(0)) return;
    for (int a = 0; a < GAMEPAD_AXIS_TOTAL; a++)
        s_axisPrev[a] = GetGamepadAxisMovement(0, a);
}

static bool PadPressed(int button)
{
    return IsGamepadAvailable(0) && IsGamepadButtonPressed(0, button);
}

static bool PadDown(int button)
{
    return IsGamepadAvailable(0) && IsGamepadButtonDown(0, button);
}

static int actionMapping[INPUT_ACTION_COUNT];

/* Driver virtual E2E: estado inyectado que pisa IsActionDown cuando
   InputVirtualSetEnabled(true). Los menus usan IsMenu* (teclado/gamepad
   directos) y no se ven afectados. */
static bool s_virtualOn = false;
static bool s_virtual[INPUT_ACTION_COUNT] = { 0 };

void InputVirtualSetEnabled(bool on) { s_virtualOn = on; }

bool InputVirtualEnabled(void) { return s_virtualOn; }

void InputVirtualSet(GameAction action, bool down)
{
    if (action < 0 || action >= INPUT_ACTION_COUNT) return;
    s_virtual[action] = down;
}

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
    if (s_virtualOn) return s_virtual[action];
    if (VbEnabled() && VbActionDown(action)) return true;
    if (IsKeyDown(actionMapping[action])) return true;
    if (!IsGamepadAvailable(0)) return false;
    switch (action) {
    case INPUT_ACCELERATE:
        return GetGamepadAxisMovement(0, GAMEPAD_AXIS_RIGHT_TRIGGER) > 0.05f
            || PadDown(GAMEPAD_BUTTON_RIGHT_FACE_DOWN);
    case INPUT_BRAKE:
        return GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_TRIGGER) > 0.05f
            || PadDown(GAMEPAD_BUTTON_RIGHT_FACE_RIGHT);
    case INPUT_LEFT:
        return GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X) < -0.35f
            || PadDown(GAMEPAD_BUTTON_LEFT_FACE_LEFT);
    case INPUT_RIGHT:
        return GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_X) > 0.35f
            || PadDown(GAMEPAD_BUTTON_LEFT_FACE_RIGHT);
    case INPUT_HANDBRAKE: return PadDown(GAMEPAD_BUTTON_RIGHT_FACE_LEFT);
    case INPUT_NITRO:     return PadDown(GAMEPAD_BUTTON_RIGHT_FACE_UP);
    default: return false;
    }
}

bool IsActionPressed(GameAction action) {
    if (action < 0 || action >= INPUT_ACTION_COUNT) return false;
    if (IsKeyPressed(actionMapping[action])) return true;
    return IsActionDown(action);
}

bool IsMenuUpPressed(void) {
    return (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)
         || VbMenuPressed(VB_MENU_UP)
         || PadPressed(GAMEPAD_BUTTON_LEFT_FACE_UP)
         || AxisCrossed(GAMEPAD_AXIS_LEFT_Y, -1.0f));
}
bool IsMenuDownPressed(void) {
    return (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)
         || VbMenuPressed(VB_MENU_DOWN)
         || PadPressed(GAMEPAD_BUTTON_LEFT_FACE_DOWN)
         || AxisCrossed(GAMEPAD_AXIS_LEFT_Y, 1.0f));
}
bool IsMenuLeftPressed(void) {
    return (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)
         || VbMenuPressed(VB_MENU_LEFT)
         || PadPressed(GAMEPAD_BUTTON_LEFT_FACE_LEFT)
         || PadPressed(GAMEPAD_BUTTON_LEFT_TRIGGER_1)
         || AxisCrossed(GAMEPAD_AXIS_LEFT_X, -1.0f));
}
bool IsMenuRightPressed(void) {
    return (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)
         || VbMenuPressed(VB_MENU_RIGHT)
         || PadPressed(GAMEPAD_BUTTON_LEFT_FACE_RIGHT)
         || PadPressed(GAMEPAD_BUTTON_LEFT_TRIGGER_2)
         || AxisCrossed(GAMEPAD_AXIS_LEFT_X, 1.0f));
}
bool IsMenuConfirmPressed(void) {
    return (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)
         || VbMenuPressed(VB_MENU_CONFIRM)
         || PadPressed(GAMEPAD_BUTTON_RIGHT_FACE_DOWN)
         || PadPressed(GAMEPAD_BUTTON_MIDDLE_RIGHT));
}

void UpdateSystemInputs(bool *devMode) {
    AxisRemember();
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

bool IsGameplayExitPressed(void) {
    return IsKeyPressed(KEY_ESCAPE) || VbPausePressed()
         || VbMenuPressed(VB_MENU_BACK)
         || PadPressed(GAMEPAD_BUTTON_MIDDLE_LEFT);
}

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
