/*
 * BombPlantSp (DLL 0x1AA) - the bomb-spore projectile spawned by BombPlant.
 *
 * A surface hit shortens the fuse. Player contact starts the pickup-message
 * handshake; otherwise the spore detonates when its fuse expires.
 */
#include "dlls/objects/426_BombPlantSp.h"

#include "MSL_C/PPCEABI/bare/H/math_api.h"
#include "game/objects/object.h"
#include "game/objects/object_setup.h"
#include "main/audio/sfx.h"
#include "main/audio/sfx_trigger_ids.h"
#include "main/dll/partfx_interface.h"
#include "main/dll/obj_collision.h"
#include "main/dll/obj_collision_state.h"
#include "main/dll_000A_expgfx.h"
#include "main/frame_timing.h"
#include "main/gamebit_ids.h"
#include "main/gameloop_gamebit.h"
#include "main/model_light.h"
#include "main/obj_message.h"
#include "main/objfx.h"
#include "main/objhits.h"
#include "main/vecmath.h"
#include "sys/objects.h"
#include "sys/objects/lifecycle.h"

#define BOMB_PLANT_SPORE_OBJECT_ID 0x198

typedef struct BombPlantSporeFlags {
    u8 hitSurface : 1;
    u8 waitingForDetonateAck : 1;
    u8 unknown : 6;
} BombPlantSporeFlags;

typedef struct BombPlantSporePlacement {
    ObjPlacement base;
    u8 unknown18[2];
    union {
        struct {
            s16 angleSpread;
            s16 baseAngle;
        } behavior;
        struct {
            s16 spawnYaw;
            s16 rotXSeed;
        } spawn;
    };
    u8 unknown1E[6];
} BombPlantSporePlacement;

typedef struct BombPlantSporeState {
    s16 pickupMsgBitId;
    s16 pickupMsgValue;
    f32 pickupMsgDelay;
    ObjCollisionState path;
    ModelLightStruct* light;
    f32 fuseTimer;
    f32 driftAmplitude;
    f32 driftSpeed;
    f32 driftAmplitudeTarget;
    f32 driftTimer;
    f32 driftBaseX;
    f32 driftBaseZ;
    f32 driftSin;
    f32 driftCos;
    f32 spinTimer;
    f32 driftSpeedTarget;
    f32 spinChangeTimer;
    f32 detonateTimer;
    s16 currentSpinAngle;
    s16 burstDriftAngle;
    s16 spinAngle;
    s16 yawStep;
    BombPlantSporeFlags flags;
    u8 unknown2B1[3];
} BombPlantSporeState;

STATIC_ASSERT(sizeof(BombPlantSporePlacement) == 0x24);
STATIC_ASSERT(offsetof(BombPlantSporePlacement, base) == 0x00);
STATIC_ASSERT(offsetof(BombPlantSporePlacement, unknown18) == 0x18);
STATIC_ASSERT(offsetof(BombPlantSporePlacement, behavior.angleSpread) == 0x1A);
STATIC_ASSERT(offsetof(BombPlantSporePlacement, behavior.baseAngle) == 0x1C);
STATIC_ASSERT(offsetof(BombPlantSporePlacement, spawn.spawnYaw) == 0x1A);
STATIC_ASSERT(offsetof(BombPlantSporePlacement, spawn.rotXSeed) == 0x1C);
STATIC_ASSERT(offsetof(BombPlantSporePlacement, unknown1E) == 0x1E);

STATIC_ASSERT(sizeof(BombPlantSporeState) == 0x2B4);
STATIC_ASSERT(offsetof(BombPlantSporeState, pickupMsgBitId) == 0x000);
STATIC_ASSERT(offsetof(BombPlantSporeState, pickupMsgValue) == 0x002);
STATIC_ASSERT(offsetof(BombPlantSporeState, pickupMsgDelay) == 0x004);
STATIC_ASSERT(offsetof(BombPlantSporeState, path) == 0x008);
STATIC_ASSERT(offsetof(BombPlantSporeState, light) == 0x270);
STATIC_ASSERT(offsetof(BombPlantSporeState, fuseTimer) == 0x274);
STATIC_ASSERT(offsetof(BombPlantSporeState, driftAmplitude) == 0x278);
STATIC_ASSERT(offsetof(BombPlantSporeState, driftSpeed) == 0x27C);
STATIC_ASSERT(offsetof(BombPlantSporeState, driftAmplitudeTarget) == 0x280);
STATIC_ASSERT(offsetof(BombPlantSporeState, driftTimer) == 0x284);
STATIC_ASSERT(offsetof(BombPlantSporeState, driftBaseX) == 0x288);
STATIC_ASSERT(offsetof(BombPlantSporeState, driftBaseZ) == 0x28C);
STATIC_ASSERT(offsetof(BombPlantSporeState, driftSin) == 0x290);
STATIC_ASSERT(offsetof(BombPlantSporeState, driftCos) == 0x294);
STATIC_ASSERT(offsetof(BombPlantSporeState, spinTimer) == 0x298);
STATIC_ASSERT(offsetof(BombPlantSporeState, driftSpeedTarget) == 0x29C);
STATIC_ASSERT(offsetof(BombPlantSporeState, spinChangeTimer) == 0x2A0);
STATIC_ASSERT(offsetof(BombPlantSporeState, detonateTimer) == 0x2A4);
STATIC_ASSERT(offsetof(BombPlantSporeState, currentSpinAngle) == 0x2A8);
STATIC_ASSERT(offsetof(BombPlantSporeState, burstDriftAngle) == 0x2AA);
STATIC_ASSERT(offsetof(BombPlantSporeState, spinAngle) == 0x2AC);
STATIC_ASSERT(offsetof(BombPlantSporeState, yawStep) == 0x2AE);
STATIC_ASSERT(offsetof(BombPlantSporeState, flags) == 0x2B0);
STATIC_ASSERT(offsetof(BombPlantSporeState, unknown2B1) == 0x2B1);

int BombPlantSpore_getExtraSize(void);
void BombPlantSpore_free(GameObject* obj);
void BombPlantSpore_update(GameObject* obj);
void BombPlantSpore_init(GameObject* obj, BombPlantSporePlacement* placement);

#define BOMB_PLANT_SPORE_MESSAGE_IN_RANGE 0x7000A
#define BOMB_PLANT_SPORE_MESSAGE_DETONATE 0x7000B

#define BOMB_PLANT_SPORE_PATH_CONTACT_MASK 0x11
#define BOMB_PLANT_SPORE_PATH_FLAGS        0x40002
#define BOMB_PLANT_SPORE_PATH_PARAM        5

#define BOMB_PLANT_SPORE_EXPLOSION_PARTICLE_COUNT 10
#define BOMB_PLANT_SPORE_MESSAGE_QUEUE_LENGTH     2

/* Burst spawned per particle on detonation. */
#define BOMB_PLANT_SPORE_PARTFX_EXPLOSION 0x3F3
/* Effect spawned once when the spore is created. */
#define BOMB_PLANT_SPORE_PARTFX_SPAWN 0x3F1

/* Retail OBJECTS.bin remap aliases ignored as friendly/contact objects. */
#define BOMB_PLANT_SPORE_BOMB_PLANT_ALIAS_ID   0x36D
#define BOMB_PLANT_SPORE_GROUND_QUAKE_ALIAS_ID 0x63C

STATIC_ASSERT(sizeof(BombPlantSporeFlags) == 1);

typedef struct BombPlantSporeCollisionSetup {
    f32 radius;
    u8 unknown04[4];
} BombPlantSporeCollisionSetup;

STATIC_ASSERT(sizeof(BombPlantSporeCollisionSetup) == 8);

BombPlantSporeCollisionSetup gBombPlantSporeCollisionSetup = {5.0f, {0}};
f32 gBombPlantSporePathPointData[3] = {0.0f, 0.0f, 0.0f};

extern const f32 gBombPlantSporeLightAttenuationNear;
extern const f32 gBombPlantSporeLightAttenuationFar;

void BombPlantSpore_startDriftBurst(GameObject* obj, BombPlantSporeState* state);
void BombPlantSpore_updateDrift(GameObject* obj, BombPlantSporeState* state);

void BombPlantSpore_init(GameObject* obj, BombPlantSporePlacement* placement) {
    BombPlantSporeState* state;
    ModelLightStruct* light;
    s8 pathParam[8];

    (void)placement;

    state = obj->extra;
    pathParam[0] = BOMB_PLANT_SPORE_PATH_PARAM;
    state->fuseTimer = 1500.0f;
    obj->objectFlags |= (OBJECT_OBJFLAG_HIDDEN | OBJECT_OBJFLAG_HITDETECT_DISABLED);
    obj->anim.velocityY = 2.0f;
    ObjHits_DisableObject(obj);
    state->spinAngle = randomGetRange(0, 0xFFFF);

    state->driftAmplitudeTarget = randomGetRange(0, 1000) / 1000.0f;

    (*gObjCollisionInterface)->init(&state->path, 0, BOMB_PLANT_SPORE_PATH_FLAGS, 1);
    (*gObjCollisionInterface)
        ->setSegments(&state->path, 1, gBombPlantSporePathPointData, &gBombPlantSporeCollisionSetup.radius, pathParam);
    (*gObjCollisionInterface)->reset(obj, &state->path);
    (*gPartfxInterface)->spawnEffect(obj, BOMB_PLANT_SPORE_PARTFX_SPAWN, NULL, 4, -1, NULL);

    light = objCreateLight(obj, 1);
    if (light != NULL) {
        modelLightStruct_setLightKind(light, MODEL_LIGHT_KIND_POINT);
        modelLightStruct_setDiffuseColor(light, 0xFF, 0, 0xFF, 0);
        modelLightStruct_setFieldBC(light, 1);
        modelLightStruct_setDistanceAttenuation(light, gBombPlantSporeLightAttenuationNear,
                                                gBombPlantSporeLightAttenuationFar);
    }
    state->light = light;
    ObjMsg_AllocQueue(obj, BOMB_PLANT_SPORE_MESSAGE_QUEUE_LENGTH);
    state->yawStep = randomGetRange(-0x200, 0x200);
}

void BombPlantSpore_update(GameObject* obj) {
    BombPlantSporeState* state;
    s32 particleAlpha;
    s16 hitId;
    GameObject* contactObj;
    int poppedMessage;
    GameObject* poppedSender;
    GameObject* hitObject;
    GameObject* player;
    int i;
    int j;

    state = obj->extra;
    if (state->flags.waitingForDetonateAck != 0) {
        while (ObjMsg_Pop(obj, (u32*)&poppedMessage, &poppedSender, NULL) != 0) {
            switch (poppedMessage) {
            case BOMB_PLANT_SPORE_MESSAGE_DETONATE:
                gameBitIncrement(GAMEBIT_ITEM_BombSpore_Count);
                Sfx_PlayFromObject(obj, SFXTRIG_sc_gemrun0122);
                (*gExpgfxInterface)->freeSource(obj);
                for (i = 0; i < BOMB_PLANT_SPORE_EXPLOSION_PARTICLE_COUNT; i++) {
                    objfx_spawnDirectionalBurst(obj, 5, 1.0f, 7, 1, 0x3C,
                                                1.5f, NULL, 0);
                    (*gPartfxInterface)->spawnEffect(obj, BOMB_PLANT_SPORE_PARTFX_EXPLOSION, NULL, 4, -1, NULL);
                }
                modelLightStruct_setEnabled(state->light, 0, 0.5f);
                state->detonateTimer = 200.0f;
                obj->anim.flags |= OBJANIM_FLAG_HIDDEN;
                ObjHits_DisableObject(obj);
                state->flags.waitingForDetonateAck = 0;
                break;
            }
        }
        if (state->flags.waitingForDetonateAck != 0) {
            return;
        }
    }

    {
        f32 zero = 0.0f;
        if (state->detonateTimer != zero) {
            obj->anim.rotX += framesThisStep * 0x40;
            state->detonateTimer -= timeDelta;
            if (state->detonateTimer <= zero) {
                Obj_FreeObject(obj);
            }
            return;
        }
    }

    {
        f32 fuse = state->fuseTimer;
        f32 fuseCap = 120.0f;
        if (fuse < fuseCap) {
            particleAlpha = (s32)(30.0f - 0.25f * fuse);
            objfx_spawnDirectionalBurst(obj, 5, 1.0f, 7, 1, particleAlpha & 0xFF,
                                        (f32)(0.041 * (double)(fuseCap - fuse) +
                                              1.5),
                                        NULL, 0);
        }
    }
    ObjHits_GetPriorityHit(obj, &hitObject, 0, 0);
    contactObj = *(GameObject**)obj->anim.hitReactState;
    if (state->flags.hitSurface == 0) {
        state->driftTimer -= timeDelta;
        if (state->driftTimer < 0.0f) {
            state->driftTimer = 0.0f;
        }
        state->spinChangeTimer -= timeDelta;
        if (state->spinChangeTimer < 0.0f) {
            state->spinChangeTimer = 0.0f;
        }
        obj->anim.rotX += state->yawStep;
        obj->anim.velocityY = -0.009f * timeDelta + obj->anim.velocityY;
        if (obj->anim.velocityY < -0.2f) {
            obj->anim.velocityY = -0.2f;
        }
        if (obj->anim.velocityY > 0.0f) {
            obj->anim.velocityY *= 0.97f;
        }
        if (obj->anim.velocityY < 0.0f) {
            ObjHits_EnableObject(obj);
        }
        BombPlantSpore_updateDrift(obj, state);
        if (randomGetRange(0, 100) < 5 && state->driftTimer <= 0.0f) {
            BombPlantSpore_startDriftBurst(obj, state);
        }
        {
            f32 st = state->spinTimer - timeDelta;
            state->spinTimer = st;
            if (st <= 0.0f) {
                state->driftSin *= 0.97f;
                state->driftCos *= 0.97f;
                state->spinTimer = 0.0f;
            } else {
                f32 driftSpeed;
                f32 driftStep = (state->driftSpeedTarget - (driftSpeed = state->driftSpeed)) *
                                0.01f;
                state->driftSpeed = driftStep * timeDelta + driftSpeed;
            }
        }
        obj->anim.velocityX = state->driftSin * state->driftSpeed + state->driftBaseX;
        obj->anim.velocityZ = state->driftCos * state->driftSpeed + state->driftBaseZ;
        objMove(obj, obj->anim.velocityX * timeDelta, obj->anim.velocityY * timeDelta, obj->anim.velocityZ * timeDelta);
        (*gObjCollisionInterface)->updateQueryBounds(obj, &state->path, timeDelta);
        (*gObjCollisionInterface)->gatherTrackTriangles(obj, &state->path);
        (*gObjCollisionInterface)->resolve(obj, &state->path, timeDelta);
        if (contactObj != NULL && (hitId = contactObj->anim.romDefNo, hitId != BOMB_PLANT_SPORE_BOMB_PLANT_ALIAS_ID) &&
            hitId != BOMB_PLANT_SPORE_OBJECT_ID && hitId != BOMB_PLANT_SPORE_GROUND_QUAKE_ALIAS_ID) {
            Sfx_PlayFromObject(obj, SFXTRIG_sc_eatthefood16);
            state->flags.hitSurface = 1;
            if (state->fuseTimer > 120.0f) {
                state->fuseTimer = 120.0f;
            }
        }
        if (((s8)state->path.surfaceFlags & BOMB_PLANT_SPORE_PATH_CONTACT_MASK) != 0) {
            state->flags.hitSurface = 1;
            if (state->fuseTimer > 120.0f) {
                state->fuseTimer = 120.0f;
            }
        }
    }
    player = Obj_GetPlayerObject();
    if (contactObj == player) {
        state->pickupMsgBitId = GAMEBIT_SawBombSpore;
        ObjMsg_SendToObject(contactObj, BOMB_PLANT_SPORE_MESSAGE_IN_RANGE, obj, state);
        state->flags.waitingForDetonateAck = 1;
    } else {
        f32 fuse = state->fuseTimer - timeDelta;
        state->fuseTimer = fuse;
        if (fuse <= 0.0f) {
            Sfx_PlayFromObject(obj, SFXTRIG_en_majring2);
            (*gExpgfxInterface)->freeSource(obj);
            for (j = 0; j < BOMB_PLANT_SPORE_EXPLOSION_PARTICLE_COUNT; j++) {
                objfx_spawnDirectionalBurst(obj, 5, 1.0f, 7, 1, 0x3C,
                                            1.5f, NULL, 0);
                (*gPartfxInterface)->spawnEffect(obj, BOMB_PLANT_SPORE_PARTFX_EXPLOSION, NULL, 4, -1, NULL);
            }
            modelLightStruct_setEnabled(state->light, 0, 0.5f);
            state->detonateTimer = 200.0f;
            obj->anim.flags |= OBJANIM_FLAG_HIDDEN;
            ObjHits_DisableObject(obj);
        }
    }
}

void BombPlantSpore_updateDrift(GameObject* obj, BombPlantSporeState* state) {
    s16 baseAngle;
    s16 angleSpread;
    BombPlantSporePlacement* placement;
    s32 angleDelta;

    placement = (BombPlantSporePlacement*)obj->anim.placementData;
    baseAngle = ObjAnim_ReadPlacementS16(&obj->anim, &placement->behavior.baseAngle);
    angleSpread = ObjAnim_ReadPlacementS16(&obj->anim, &placement->behavior.angleSpread);

    if (randomGetRange(0, 100) < 10 && state->spinChangeTimer <= 0.0f) {
        state->spinAngle = randomGetRange(2000, 4000);
        if (randomGetRange(0, 1) != 0) {
            state->spinAngle = -state->spinAngle;
        }
        state->spinAngle += state->currentSpinAngle;
        angleDelta = (s32)state->spinAngle - (u16)baseAngle;
        if (angleDelta > 0x8000) {
            angleDelta -= 0xFFFF;
        }
        if (angleDelta < -0x8000) {
            angleDelta += 0xFFFF;
        }
        if (angleDelta > angleSpread) {
            state->spinAngle = (s16)(baseAngle + angleSpread);
        }
        if (angleDelta < -(s32)angleSpread) {
            state->spinAngle = (s16)(baseAngle - angleSpread);
        }
        state->spinChangeTimer = 150.0f;
    }

    if (randomGetRange(0, 100) < 10 && state->spinChangeTimer <= 0.0f) {
        state->driftAmplitudeTarget =
            state->driftAmplitude + randomGetRange(-200, 200) / 1000.0f;
        if (state->driftAmplitudeTarget < 0.5f) {
            state->driftAmplitudeTarget = 0.5f;
        } else if (state->driftAmplitudeTarget > 1.0f) {
            state->driftAmplitudeTarget = 1.0f;
        }
    }

    angleDelta = (s32)state->spinAngle - (u16)state->currentSpinAngle;
    if (angleDelta > 0x8000) {
        angleDelta -= 0xFFFF;
    }
    if (angleDelta < -0x8000) {
        angleDelta += 0xFFFF;
    }
    state->currentSpinAngle += (angleDelta * framesThisStep) >> 4;
    {
        f32 amplitude;
        f32 amplitudeStep = (state->driftAmplitudeTarget - (amplitude = state->driftAmplitude)) *
                            0.006f;
        state->driftAmplitude = amplitudeStep * timeDelta + amplitude;
    }

    state->driftBaseX = state->driftAmplitude *
                        mathSinf((3.1415927f * (f32)state->currentSpinAngle) / 32768.0f);
    state->driftBaseZ = state->driftAmplitude *
                        mathCosf((3.1415927f * (f32)state->currentSpinAngle) / 32768.0f);
}

void BombPlantSpore_startDriftBurst(GameObject* obj, BombPlantSporeState* state) {
    s16 baseAngle;
    s16 angleSpread;
    BombPlantSporePlacement* placement;
    s32 angleDelta;

    placement = (BombPlantSporePlacement*)obj->anim.placementData;
    baseAngle = ObjAnim_ReadPlacementS16(&obj->anim, &placement->behavior.baseAngle);
    angleSpread = ObjAnim_ReadPlacementS16(&obj->anim, &placement->behavior.angleSpread);

    state->spinTimer = randomGetRange(0x1E, 0x2D);

    state->driftTimer = state->spinTimer + randomGetRange(0x78, 0xB4);

    state->burstDriftAngle = (s16)(state->currentSpinAngle + randomGetRange(-2000, 2000));
    angleDelta = (s32)state->burstDriftAngle - (u16)baseAngle;
    if (angleDelta > 0x8000) {
        angleDelta -= 0xFFFF;
    }
    if (angleDelta < -0x8000) {
        angleDelta += 0xFFFF;
    }
    if (angleDelta > angleSpread) {
        state->burstDriftAngle = (s16)(baseAngle + angleSpread);
    }
    if (angleDelta < -(s32)angleSpread) {
        state->burstDriftAngle = (s16)(baseAngle - angleSpread);
    }

    state->driftSpeedTarget = randomGetRange(900, 0x514) / 1000.0f;
    state->driftSpeed = 0.0f;

    state->driftSin = mathSinf((3.1415927f * (f32)state->burstDriftAngle) / 32768.0f);
    state->driftCos = mathCosf((3.1415927f * (f32)state->burstDriftAngle) / 32768.0f);
}

void BombPlantSpore_free(GameObject* obj) {
    BombPlantSporeState* state;
    ModelLightStruct* light;

    state = obj->extra;
    (*gExpgfxInterface)->freeSource(obj);
    light = state->light;
    if (light != NULL) {
        ModelLightStruct_free(light);
        state->light = NULL;
    }
}

int BombPlantSpore_getExtraSize(void) {
    return sizeof(BombPlantSporeState);
}

OBJECT_INIT_ADAPTER(gBombPlantSporeObjDescriptorInitAdapter, BombPlantSpore_init, obj, placement)
OBJECT_FREE_ADAPTER(gBombPlantSporeObjDescriptorFreeAdapter, BombPlantSpore_free, obj)
OBJECT_EXTRA_SIZE_ADAPTER(gBombPlantSporeObjDescriptorExtraSizeAdapter, BombPlantSpore_getExtraSize)

ObjectDescriptor10WithPadding gBombPlantSporeObjDescriptor = {
    {
        {
            {0, 0, 0, OBJECT_DESCRIPTOR_FLAGS_10_SLOTS},
            NULL,
            NULL,
        },
        NULL,
        gBombPlantSporeObjDescriptorInitAdapter,
        BombPlantSpore_update,
        NULL,
        NULL,
        gBombPlantSporeObjDescriptorFreeAdapter,
        NULL,
        gBombPlantSporeObjDescriptorExtraSizeAdapter,
    },
    0,
};
