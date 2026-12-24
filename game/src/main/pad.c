#include <stdio.h>
#include <stdlib.h>
#include "main/pad.h"
#include "global.h"
#include "main/fileio.h"
#include "main/frame_timing.h"
#include "main/gameloop.h"
#include "dolphin/pad.h"
#include "string.h"

static FILE* gFhInputRecordFile;
static FILE* gFhInputReplayFile;
static u32 gFhInputTraceFrame;
static int gFhInputTraceInitialized;
static int gFhInputReplayEnded;

static const u8 gFhInputTraceHeader[8] = {'F', 'H', 'P', 'A', 'D', 1, sizeof(PADStatus), 4};

static void fhInputTraceInit(void) {
    const char* recordPath;
    const char* replayPath;

    if (gFhInputTraceInitialized != 0) {
        return;
    }
    gFhInputTraceInitialized = 1;
    recordPath = getenv("FOXHOLLOW_INPUT_RECORD");
    replayPath = getenv("FOXHOLLOW_INPUT_REPLAY");
    if (recordPath != NULL && recordPath[0] != '\0' && replayPath != NULL && replayPath[0] != '\0') {
        fprintf(stderr, "[FH] INPUT trace disabled: record and replay cannot be enabled together\n");
        return;
    }
    if (recordPath != NULL && recordPath[0] != '\0') {
        gFhInputRecordFile = fopen(recordPath, "wb");
        if (gFhInputRecordFile == NULL) {
            fprintf(stderr, "[FH] INPUT record could not open %s\n", recordPath);
            return;
        }
        setvbuf(gFhInputRecordFile, NULL, _IONBF, 0);
        if (fwrite(gFhInputTraceHeader, sizeof(gFhInputTraceHeader), 1, gFhInputRecordFile) != 1) {
            fprintf(stderr, "[FH] INPUT record could not write %s\n", recordPath);
            fclose(gFhInputRecordFile);
            gFhInputRecordFile = NULL;
            return;
        }
        fprintf(stderr, "[FH] INPUT recording to %s\n", recordPath);
    } else if (replayPath != NULL && replayPath[0] != '\0') {
        u8 header[sizeof(gFhInputTraceHeader)];

        gFhInputReplayFile = fopen(replayPath, "rb");
        if (gFhInputReplayFile == NULL) {
            fprintf(stderr, "[FH] INPUT replay could not open %s\n", replayPath);
            return;
        }
        if (fread(header, sizeof(header), 1, gFhInputReplayFile) != 1 ||
            memcmp(header, gFhInputTraceHeader, sizeof(header)) != 0) {
            fprintf(stderr, "[FH] INPUT replay rejected invalid trace %s\n", replayPath);
            fclose(gFhInputReplayFile);
            gFhInputReplayFile = NULL;
            return;
        }
        fprintf(stderr, "[FH] INPUT replaying %s\n", replayPath);
    }
}

static int fhInputTraceReplay(PADStatus* statuses) {
    int i;

    if (gFhInputReplayFile == NULL) {
        return 0;
    }
    if (fread(statuses, sizeof(PADStatus), 4, gFhInputReplayFile) == 4) {
        gFhInputTraceFrame++;
        return 1;
    }
    memset(statuses, 0, sizeof(PADStatus) * 4);
    statuses[0].err = PAD_ERR_NONE;
    for (i = 1; i < 4; i++) {
        statuses[i].err = PAD_ERR_NO_CONTROLLER;
    }
    if (gFhInputReplayEnded == 0) {
        fprintf(stderr, "[FH] INPUT replay ended after %u frames\n", gFhInputTraceFrame);
        gFhInputReplayEnded = 1;
    }
    return 1;
}

static void fhInputTraceRecord(const PADStatus* statuses) {
    if (gFhInputRecordFile == NULL) {
        return;
    }
    if (fwrite(statuses, sizeof(PADStatus), 4, gFhInputRecordFile) != 4) {
        fprintf(stderr, "[FH] INPUT recording stopped after %u frames\n", gFhInputTraceFrame);
        fclose(gFhInputRecordFile);
        gFhInputRecordFile = NULL;
        return;
    }
    gFhInputTraceFrame++;
}

u8 gPadMenuStickRepeatDelay = 5;

/* Synthesized C-stick-as-direction bits OR'd into the extended button word. */
#define PAD_BUTTON_CSTICK_UP    0x10000
#define PAD_BUTTON_CSTICK_DOWN  0x20000
#define PAD_BUTTON_CSTICK_LEFT  0x40000
#define PAD_BUTTON_CSTICK_RIGHT 0x80000

PADStatus gPadStatuses[2 * PAD_MAX_CONTROLLERS];
STATIC_ASSERT(sizeof(gPadStatuses) == 0x60);
u32 gPadButtonsJustPressed[PAD_MAX_CONTROLLERS];
u32 gPadButtonsReleased[PAD_MAX_CONTROLLERS];
u32 gPadButtonsHeld[PAD_MAX_CONTROLLERS];
u32 gPadButtonsPrevious[PAD_MAX_CONTROLLERS];

u8 gPadStatusBufferIndex;
s8 gPadLastStickX[PAD_MAX_CONTROLLERS];
s8 gPadLastStickY[PAD_MAX_CONTROLLERS];
s8 gPadMenuStickXHoldTimer[PAD_MAX_CONTROLLERS];
s8 gPadMenuStickYHoldTimer[PAD_MAX_CONTROLLERS];
s8 gPadMenuStickXSign[PAD_MAX_CONTROLLERS];
s8 gPadMenuStickYSign[PAD_MAX_CONTROLLERS];
u16 gPadTriggersPressed[PAD_MAX_CONTROLLERS];
u16 gPadTriggersReleased[PAD_MAX_CONTROLLERS];
u16 gPadTriggers[PAD_MAX_CONTROLLERS];
u16 gPadPrevTriggers[PAD_MAX_CONTROLLERS];
u32 gPadResetMask;
f32 gRumbleTimer;
u8 rumbleEnabled;
u8 joypadDisabled;

u32 gPadButtonMask[PAD_MAX_CONTROLLERS] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF};

enum {
    HOST_KEY_A = 4,
    HOST_KEY_D = 7,
    HOST_KEY_E = 8,
    HOST_KEY_I = 12,
    HOST_KEY_J = 13,
    HOST_KEY_K = 14,
    HOST_KEY_L = 15,
    HOST_KEY_Q = 20,
    HOST_KEY_R = 21,
    HOST_KEY_S = 22,
    HOST_KEY_W = 26,
    HOST_KEY_RETURN = 40,
    HOST_KEY_SPACE = 44,
    HOST_KEY_RIGHT = 79,
    HOST_KEY_LEFT = 80,
    HOST_KEY_DOWN = 81,
    HOST_KEY_UP = 82,
    HOST_KEY_LEFT_CONTROL = 224,
    HOST_KEY_LEFT_SHIFT = 225,
    HOST_KEY_LEFT_ALT = 226,
};

static void initKeyboardControls(void) {
    u32 bindingCount;
    PADKeyButtonBinding buttonBindings[PAD_BUTTON_COUNT] = {
        {HOST_KEY_SPACE, PAD_BUTTON_A},
        {HOST_KEY_LEFT_SHIFT, PAD_BUTTON_B},
        {HOST_KEY_E, PAD_BUTTON_X},
        {HOST_KEY_R, PAD_BUTTON_Y},
        {HOST_KEY_RETURN, PAD_BUTTON_START},
        {HOST_KEY_Q, PAD_TRIGGER_Z},
        {HOST_KEY_LEFT_CONTROL, PAD_TRIGGER_L},
        {HOST_KEY_LEFT_ALT, PAD_TRIGGER_R},
        {HOST_KEY_UP, PAD_BUTTON_UP},
        {HOST_KEY_DOWN, PAD_BUTTON_DOWN},
        {HOST_KEY_LEFT, PAD_BUTTON_LEFT},
        {HOST_KEY_RIGHT, PAD_BUTTON_RIGHT},
    };
    PADKeyAxisBinding axisBindings[PAD_AXIS_COUNT] = {
        {HOST_KEY_D, PAD_AXIS_LEFT_X_POS, 0},           {HOST_KEY_A, PAD_AXIS_LEFT_X_NEG, 0},
        {HOST_KEY_W, PAD_AXIS_LEFT_Y_POS, 0},           {HOST_KEY_S, PAD_AXIS_LEFT_Y_NEG, 0},
        {HOST_KEY_L, PAD_AXIS_RIGHT_X_POS, 0},          {HOST_KEY_J, PAD_AXIS_RIGHT_X_NEG, 0},
        {HOST_KEY_I, PAD_AXIS_RIGHT_Y_POS, 0},          {HOST_KEY_K, PAD_AXIS_RIGHT_Y_NEG, 0},
        {HOST_KEY_LEFT_CONTROL, PAD_AXIS_TRIGGER_L, 0}, {HOST_KEY_LEFT_ALT, PAD_AXIS_TRIGGER_R, 0},
    };

    if (PADGetKeyButtonBindings(PAD_CHAN0, &bindingCount) == NULL) {
        PADSetKeyButtonBindings(PAD_CHAN0, buttonBindings);
        PADSetKeyAxisBindings(PAD_CHAN0, axisBindings);
        PADSetKeyboardActive(PAD_CHAN0, TRUE);
    }
}

int initControllers(void) {
    s32 i;

    gPadResetMask = 0xF0000000;
    PADInit();
    initKeyboardControls();
    fhControlsInit();
    PADRecalibrate(gPadResetMask);
    if (PADReset(gPadResetMask) != 0) {
        gPadResetMask = 0;
    }

    for (i = 0; i < PAD_MAX_CONTROLLERS; i++) {
        gPadLastStickY[i] = 0;
        gPadLastStickX[i] = 0;
        gPadMenuStickYHoldTimer[i] = 0;
        gPadMenuStickXHoldTimer[i] = 0;
        gPadMenuStickYSign[i] = 0;
        gPadMenuStickXSign[i] = 0;
        gPadButtonsPrevious[i] = 0;
        gPadButtonsHeld[i] = 0;
        gPadButtonsReleased[i] = 0;
        gPadButtonsJustPressed[i] = 0;
        gPadPrevTriggers[i] = 0;
        gPadTriggers[i] = 0;
        gPadTriggersReleased[i] = 0;
        gPadTriggersPressed[i] = 0;
        memset(&gPadStatuses[i], 0, sizeof(PADStatus));
        memset(&gPadStatuses[i + PAD_MAX_CONTROLLERS], 0, sizeof(PADStatus));
    }

    gPadStatusBufferIndex = 0;
    rumbleEnabled = 1;
    PADControlMotor(0, PAD_MOTOR_STOP_HARD);
    gRumbleTimer = 0.0f;
    return 0;
}

void setRumbleEnabled(u8 enabled) {
    rumbleEnabled = enabled;
}

void padUpdate(void) {
    const PADStatus* previousStatuses;
    PADStatus* currentStatuses;
    s32 port;
    int stickX;
    int stickY;
    u8 usePreviousStatuses;

    previousStatuses = &gPadStatuses[gPadStatusBufferIndex * PAD_MAX_CONTROLLERS];
    gPadStatusBufferIndex ^= 1;
    currentStatuses = &gPadStatuses[gPadStatusBufferIndex * PAD_MAX_CONTROLLERS];
    fhInputTraceInit();
    fhControlsUpdate();
    if (PADRead(currentStatuses) == PAD_ERR_TRANSFER && gFhInputReplayFile == NULL) {
        return;
    }
    fhInputTraceReplay(currentStatuses);
    PADClamp(currentStatuses);
    fhInputTraceRecord(currentStatuses);
    if (rumbleEnabled != 0) {
        if (gRumbleTimer > 0.0f) {
            gRumbleTimer -= timeDelta;
            if (gRumbleTimer <= 0.0f) {
                stopRumble();
            }
        }
    }
    usePreviousStatuses = 0;
    joypadDisabled = 0;

    for (port = 0; port < PAD_MAX_CONTROLLERS; port++) {
        if (currentStatuses[port].err == PAD_ERR_NO_CONTROLLER) {
            gPadLastStickY[port] = 0;
            gPadLastStickX[port] = 0;
            gPadMenuStickYHoldTimer[port] = 0;
            gPadMenuStickXHoldTimer[port] = 0;
            gPadMenuStickYSign[port] = 0;
            gPadMenuStickXSign[port] = 0;
            gPadButtonsPrevious[port] = 0;
            gPadButtonsHeld[port] = 0;
            gPadButtonsReleased[port] = 0;
            gPadButtonsJustPressed[port] = 0;
            gPadPrevTriggers[port] = 0;
            gPadTriggers[port] = 0;
            gPadTriggersReleased[port] = 0;
            gPadTriggersPressed[port] = 0;
            memset(&gPadStatuses[port], 0, sizeof(PADStatus));
            memset(&gPadStatuses[port + PAD_MAX_CONTROLLERS], 0, sizeof(PADStatus));
            gPadResetMask |= PAD_CHAN0_BIT >> port;
            currentStatuses[port].err = PAD_ERR_NO_CONTROLLER;
        } else if ((u8)(currentStatuses[port].err + 3) <= 1 || gPadReadReady == 0) {
            memcpy(&currentStatuses[port], &previousStatuses[port], sizeof(PADStatus));
            usePreviousStatuses = 1;
        } else {
            gPadButtonsHeld[port] = currentStatuses[port].button;
            if (currentStatuses[port].substickY < -40) {
                gPadButtonsHeld[port] |= PAD_BUTTON_CSTICK_DOWN;
            }
            if (currentStatuses[port].substickY > 40) {
                gPadButtonsHeld[port] |= PAD_BUTTON_CSTICK_UP;
            }
            if (currentStatuses[port].substickX < -40) {
                gPadButtonsHeld[port] |= PAD_BUTTON_CSTICK_LEFT;
            }
            if (currentStatuses[port].substickX > 40) {
                gPadButtonsHeld[port] |= PAD_BUTTON_CSTICK_RIGHT;
            }
            gPadButtonsJustPressed[port] = gPadButtonsHeld[port] & (gPadButtonsHeld[port] ^ gPadButtonsPrevious[port]);
            gPadButtonsReleased[port] = gPadButtonsPrevious[port] & (gPadButtonsHeld[port] ^ gPadButtonsPrevious[port]);
            gPadButtonsPrevious[port] = gPadButtonsHeld[port];

            gPadTriggers[port] = 0;
            if (currentStatuses[port].triggerRight > 10) {
                gPadTriggers[port] |= PAD_TRIGGER_R;
            }
            if (currentStatuses[port].triggerLeft > 10) {
                gPadTriggers[port] |= PAD_TRIGGER_L;
            }
            gPadTriggersPressed[port] = gPadTriggers[port] & (gPadTriggers[port] ^ gPadPrevTriggers[port]);
            gPadTriggersReleased[port] = gPadPrevTriggers[port] & (gPadTriggers[port] ^ gPadPrevTriggers[port]);
            gPadPrevTriggers[port] = gPadTriggers[port];

            stickX = currentStatuses[port].stickX;
            stickY = currentStatuses[port].stickY;
            gPadMenuStickXSign[port] = 0;
            gPadMenuStickYSign[port] = 0;
            if (stickX < -35 && gPadLastStickX[port] >= -35) {
                gPadMenuStickXSign[port] = -1;
                gPadMenuStickXHoldTimer[port] = 0;
            }
            if (stickX > 35 && gPadLastStickX[port] <= 35) {
                gPadMenuStickXSign[port] = 1;
                gPadMenuStickXHoldTimer[port] = 0;
            }
            if (stickY < -35 && gPadLastStickY[port] >= -35) {
                gPadMenuStickYSign[port] = -1;
                gPadMenuStickYHoldTimer[port] = 0;
            }
            if (stickY > 35 && gPadLastStickY[port] <= 35) {
                gPadMenuStickYSign[port] = 1;
                gPadMenuStickYHoldTimer[port] = 0;
            }
            gPadLastStickY[port] = stickY;
            stickY = gPadLastStickY[port];
            if (stickY < -35) {
                gPadMenuStickYHoldTimer[port]++;
            } else if (stickY > 35) {
                gPadMenuStickYHoldTimer[port]++;
            } else {
                gPadMenuStickYHoldTimer[port] = 0;
            }
            if (gPadMenuStickYHoldTimer[port] > gPadMenuStickRepeatDelay) {
                gPadLastStickY[port] = 0;
                gPadMenuStickYHoldTimer[port] = 0;
            }
            gPadLastStickX[port] = stickX;
            stickX = gPadLastStickX[port];
            if (stickX < -35) {
                gPadMenuStickXHoldTimer[port]++;
            } else if (stickX > 35) {
                gPadMenuStickXHoldTimer[port]++;
            } else {
                gPadMenuStickXHoldTimer[port] = 0;
            }
            if (gPadMenuStickXHoldTimer[port] > gPadMenuStickRepeatDelay) {
                gPadLastStickX[port] = 0;
                gPadMenuStickXHoldTimer[port] = 0;
            }
            gPadButtonMask[port] = -1;
        }
    }

    if (gPadResetMask != 0) {
        if (PADReset(gPadResetMask) != 0) {
            gPadResetMask = 0;
        }
    }
    if (usePreviousStatuses != 0) {
        gPadStatusBufferIndex ^= 1;
    }
    gPadReadReady = 0;
}

void doNothing_endOfFrame(void) {
}

u32 getButtonsHeld(int port) {
    if (port > 0) {
        return 0;
    }
    if (joypadDisabled != 0 || gDvdErrorPauseActive != 0) {
        return 0;
    }
    return gPadButtonsHeld[port] & gPadButtonMask[port];
}

u32 getNewInputs(int port) {
    if (port > 0) {
        return 0;
    }
    return gPadButtonsHeld[port];
}

u32 getButtonsJustPressed(int port) {
    if (port > 0) {
        return 0;
    }
    if (joypadDisabled != 0 || gDvdErrorPauseActive != 0) {
        return 0;
    }
    return gPadButtonsJustPressed[port] & gPadButtonMask[port];
}

u32 getButtonsJustPressedIfNotBusy(int port) {
    if (port > 0) {
        return 0;
    }
    if (gDvdErrorPauseActive != 0) {
        return 0;
    }
    if (joypadDisabled != 0) {
        return -1;
    }
    return gPadButtonsReleased[port] & gPadButtonMask[port];
}

u16 padGetTriggers(int port) {
    if (port > 0) {
        port = 0;
    }
    if (joypadDisabled != 0 || gDvdErrorPauseActive != 0) {
        return 0;
    }
    return gPadTriggers[port];
}

u16 padGetTriggersPressed(int port) {
    if (port > 0) {
        port = 0;
    }
    if (joypadDisabled != 0 || gDvdErrorPauseActive != 0) {
        return 0;
    }
    return gPadTriggersPressed[port];
}

u8 padGetRTrigger(int port) {
    PADStatus* statuses;

    if (joypadDisabled != 0 || gDvdErrorPauseActive != 0) {
        return 0;
    }
    statuses = gPadStatuses;
    return statuses[gPadStatusBufferIndex * PAD_MAX_CONTROLLERS + port].triggerRight;
}

u8 padGetLTrigger(int port) {
    PADStatus* statuses;

    if (joypadDisabled != 0 || gDvdErrorPauseActive != 0) {
        return 0;
    }
    statuses = gPadStatuses;
    return statuses[gPadStatusBufferIndex * PAD_MAX_CONTROLLERS + port].triggerLeft;
}

s8 padGetStickX(int port) {
    PADStatus* statuses;

    if (port > 0) {
        return 0;
    }
    if (joypadDisabled != 0 || gDvdErrorPauseActive != 0) {
        return 0;
    }
    statuses = gPadStatuses;
    return statuses[gPadStatusBufferIndex * PAD_MAX_CONTROLLERS + port].stickX;
}

s8 padGetStickY(int port) {
    PADStatus* statuses;

    if (port > 0) {
        return 0;
    }
    if (joypadDisabled != 0 || gDvdErrorPauseActive != 0) {
        return 0;
    }
    statuses = gPadStatuses;
    return statuses[gPadStatusBufferIndex * PAD_MAX_CONTROLLERS + port].stickY;
}

s8 padGetCX(int port) {
    PADStatus* statuses;

    if (port > 0) {
        return 0;
    }
    if (joypadDisabled != 0 || gDvdErrorPauseActive != 0) {
        return 0;
    }
    statuses = gPadStatuses;
    return statuses[gPadStatusBufferIndex * PAD_MAX_CONTROLLERS + port].substickX;
}

s8 padGetCY(int port) {
    PADStatus* statuses;

    if (port > 0) {
        return 0;
    }
    if (joypadDisabled != 0 || gDvdErrorPauseActive != 0) {
        return 0;
    }
    statuses = gPadStatuses;
    return statuses[gPadStatusBufferIndex * PAD_MAX_CONTROLLERS + port].substickY;
}

void padGetAnalogInput(int port, s8* x, s8* y) {
    if (joypadDisabled != 0 || port > 0 || gDvdErrorPauseActive != 0) {
        *x = 0;
        *y = 0;
        return;
    }
    *x = gPadMenuStickXSign[port];
    *y = gPadMenuStickYSign[port];
}

void padClearAnalogInputX(int port) {
    gPadMenuStickXSign[port] = 0;
}

void padClearAnalogInputY(int port) {
    gPadMenuStickYSign[port] = 0;
}

void buttonDisable(int port, u32 mask) {
    gPadButtonMask[port] &= ~mask;
}

u32 buttonGetDisabled(int port) {
    return ~gPadButtonMask[port];
}

void padSetStickRepeatDelay(int delay) {
    gPadMenuStickRepeatDelay = delay;
}

void setJoypadDisabled(void) {
    joypadDisabled = 1;
}

void doRumble(f32 duration) {
    if (rumbleEnabled != 0 && getGameState() == 1) {
        f32 rumbleTimer;

        PADControlMotor(0, PAD_MOTOR_RUMBLE);
        rumbleTimer = gRumbleTimer;
        gRumbleTimer = rumbleTimer > duration ? rumbleTimer : duration;
    }
}

void stopRumble(void) {
    if (rumbleEnabled != 0) {
        PADControlMotor(0, PAD_MOTOR_STOP);
        gRumbleTimer = 0.0f;
    }
}

void stopRumble2(void) {
    if (rumbleEnabled != 0) {
        PADControlMotor(0, PAD_MOTOR_STOP_HARD);
        gRumbleTimer = 0.0f;
    }
}