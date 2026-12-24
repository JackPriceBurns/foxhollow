#ifndef DLLS_OBJECTS_245_SIDEKICKBAL_H_
#define DLLS_OBJECTS_245_SIDEKICKBAL_H_

#include "dolphin/mtx/vec.h"
#include "dlls/object_descriptor.h"
#include "game/objects/object_fwd.h"
#include "main/dll/obj_collision_state.h"

typedef enum SidekickBallMode {
    SIDEKICK_BALL_IDLE = 0,
    SIDEKICK_BALL_MOVING = 1,
    SIDEKICK_BALL_HELD = 2,
    SIDEKICK_BALL_THROWN = 3,
    SIDEKICK_BALL_FADING = 5
} SidekickBallMode;

typedef struct SidekickBallState {
    ObjCollisionState pathControl; /* 0x000: gObjCollisionInterface state block */
    f32 primaryRadius;             /* 0x268 */
    f32 fadeTimer;                 /* 0x26C */
    u8 pad270[4];                  /* 0x270 */
    u8 ballMode;                   /* 0x274: SidekickBallMode */
    u8 onPathPoint;                /* 0x275 */
    u8 pad276[0x22];               /* 0x276 */
    f32 unk298;                    /* 0x298 */
    u8 pad29C[0x14];               /* 0x29C */
    f32 previousPosX;              /* 0x2B0 */
    f32 previousPosY;              /* 0x2B4 */
    f32 previousPosZ;              /* 0x2B8 */
    u8 pad2BC[4];                  /* 0x2BC */
    f32 floorY;                    /* 0x2C0 */
    f32 floorDepth;                /* 0x2C4 */
    u8 triggerArmed;               /* 0x2C8 */
    u8 triggerHit;                 /* 0x2C9 */
    u8 sendHoldMessage;            /* 0x2CA */
    u8 pad2CB;                     /* 0x2CB */
} SidekickBallState;

STATIC_ASSERT(offsetof(SidekickBallState, pathControl) == 0x0);
STATIC_ASSERT(offsetof(SidekickBallState, primaryRadius) == 0x268);
STATIC_ASSERT(offsetof(SidekickBallState, fadeTimer) == 0x26C);
STATIC_ASSERT(offsetof(SidekickBallState, pad270) == 0x270);
STATIC_ASSERT(offsetof(SidekickBallState, ballMode) == 0x274);
STATIC_ASSERT(offsetof(SidekickBallState, onPathPoint) == 0x275);
STATIC_ASSERT(offsetof(SidekickBallState, pad276) == 0x276);
STATIC_ASSERT(offsetof(SidekickBallState, unk298) == 0x298);
STATIC_ASSERT(offsetof(SidekickBallState, pad29C) == 0x29C);
STATIC_ASSERT(offsetof(SidekickBallState, previousPosX) == 0x2B0);
STATIC_ASSERT(offsetof(SidekickBallState, previousPosY) == 0x2B4);
STATIC_ASSERT(offsetof(SidekickBallState, previousPosZ) == 0x2B8);
STATIC_ASSERT(offsetof(SidekickBallState, pad2BC) == 0x2BC);
STATIC_ASSERT(offsetof(SidekickBallState, floorY) == 0x2C0);
STATIC_ASSERT(offsetof(SidekickBallState, floorDepth) == 0x2C4);
STATIC_ASSERT(offsetof(SidekickBallState, triggerArmed) == 0x2C8);
STATIC_ASSERT(offsetof(SidekickBallState, triggerHit) == 0x2C9);
STATIC_ASSERT(offsetof(SidekickBallState, sendHoldMessage) == 0x2CA);
STATIC_ASSERT(offsetof(SidekickBallState, pad2CB) == 0x2CB);
STATIC_ASSERT(sizeof(SidekickBallState) == 0x2CC);

int sidekickBall_isIdle(GameObject* obj);
void sidekickBall_handlePlayerInteraction(GameObject* obj, SidekickBallState* state);
void sidekickBall_keepAlive(GameObject* obj);
int sidekickBall_isHeldOrMoving(GameObject* obj);
void sidekickBall_setIdle(GameObject* obj, GameObject* source);
void sidekickBall_launch(GameObject* obj, GameObject* source, f32 velocityX, f32 velocityY, f32 velocityZ);
int SidekickBall_getExtraSize(void);
void SidekickBall_free(GameObject* obj);
void SidekickBall_render(GameObject* obj, int fwdArg2, int fwdArg3, int fwdArg4, int fwdArg5, s8 visible);
void SidekickBall_update(GameObject* obj);
u8 trickyBallMove(GameObject* obj);
void SidekickBall_init(GameObject* obj);

extern ObjectDescriptor gSidekickBallObjDescriptor;

#endif /* DLLS_OBJECTS_245_SIDEKICKBAL_H_ */
