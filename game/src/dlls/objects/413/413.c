/* DLL 0x19D (slot 413) - moving particle-effect object. */
#include "dlls/objects/413.h"

#include "game/objects/object.h"
#include "game/objects/object_setup.h"
#include "main/audio/sfx_trigger_ids.h"
#include "main/dll/partfx_interface.h"
#include "main/dll_000A_expgfx.h"
#include "main/frame_timing.h"
#include "main/objhits.h"
#include "main/audio/sfx.h"
#include "main/render_lactions.h"
#include "sys/objects/lifecycle.h"

#define DLL19D_HIT_VOLUME_SLOT              0xE
#define DLL19D_DEFAULT_HIT_TYPE             1
#define DLL19D_VARIANT_HIT_TYPE             3
#define DLL19D_PARTFX_IMPACT                0x2A0
#define DLL19D_PARTFX_TRAIL                 0x29D
#define DLL19D_PARTFX_PULSE_A               0x29E
#define DLL19D_PARTFX_PULSE_B               0x29F
#define DLL19D_PARTFX_PULSE_C               0x2A1
#define DLL19D_IMPACT_PARTFX_MODE           1
#define DLL19D_FLIGHT_PARTFX_MODE           4
#define DLL19D_IGNORED_HIT_SEQUENCE_ID      0x248
#define DLL19D_STOP_ACTION_ID               1
#define DLL19D_DEFAULT_ACTION_ID            0x201
#define DLL19D_VARIANT_ONE_ACTION_ID        0x203
#define DLL19D_VARIANT_TWO_ACTION_ID        0x204
#define DLL19D_EFFECT_TIMER_RESET           0x32
#define DLL19D_DESPAWN_TIMER_RESET          0x32
#define DLL19D_SPIN_PHASE_STEP              0x5DC
#define DLL19D_FLAG_POSITION_INITIALIZED    0x1
#define DLL19D_FLAG_STOP_ACTION_INITIALIZED 0x2

typedef struct Dll19DPlacement {
    ObjPlacement base;
    u8 unknown18;
    s8 variant;
} Dll19DPlacement;

typedef struct Dll19DState {
    u8 unknown00[0x08];
    f32 positionX;
    f32 positionY;
    f32 positionZ;
    u8 unknown14[0x2C - 0x14];
    s16 angularVelocityZ;
    s16 angularVelocityX;
    s16 effectTimer;
    s16 despawnTimer;
    u16 spinPhase;
    u8 flags;
    u8 unknown37;
} Dll19DState;

STATIC_ASSERT(offsetof(Dll19DPlacement, base) == 0x00);
STATIC_ASSERT(offsetof(Dll19DPlacement, unknown18) == 0x18);
STATIC_ASSERT(offsetof(Dll19DPlacement, variant) == 0x19);

STATIC_ASSERT(sizeof(Dll19DState) == 0x38);
STATIC_ASSERT(offsetof(Dll19DState, unknown00) == 0x00);
STATIC_ASSERT(offsetof(Dll19DState, positionX) == 0x08);
STATIC_ASSERT(offsetof(Dll19DState, positionY) == 0x0C);
STATIC_ASSERT(offsetof(Dll19DState, positionZ) == 0x10);
STATIC_ASSERT(offsetof(Dll19DState, unknown14) == 0x14);
STATIC_ASSERT(offsetof(Dll19DState, angularVelocityZ) == 0x2C);
STATIC_ASSERT(offsetof(Dll19DState, angularVelocityX) == 0x2E);
STATIC_ASSERT(offsetof(Dll19DState, effectTimer) == 0x30);
STATIC_ASSERT(offsetof(Dll19DState, despawnTimer) == 0x32);
STATIC_ASSERT(offsetof(Dll19DState, spinPhase) == 0x34);
STATIC_ASSERT(offsetof(Dll19DState, flags) == 0x36);
STATIC_ASSERT(offsetof(Dll19DState, unknown37) == 0x37);

int dll413_getExtraSize(void) {
    return sizeof(Dll19DState);
}

int dll413_getObjectTypeId(void) {
    return 0;
}

void dll413_free(GameObject* obj) {
    Dll19DState* state = obj->extra;

    if ((state->flags & DLL19D_FLAG_STOP_ACTION_INITIALIZED) == 0) {
        getLActions(obj, obj, DLL19D_STOP_ACTION_ID, 0, 0, 0);
        state->flags |= DLL19D_FLAG_STOP_ACTION_INITIALIZED;
    }
    (*gExpgfxInterface)->freeSource2(obj);
}

void dll413_render(void) {
}

void dll413_hitDetect(GameObject* obj) {
    Dll19DState* state;
    const Dll19DPlacement* placement;
    ObjHitsPriorityState* hitState;
    PartFxSpawnParams spawnParams;
    GameObject* lastHitObject;

    state = obj->extra;
    placement = (const Dll19DPlacement*)obj->anim.placementData;
    spawnParams.posX = 0.0f;
    spawnParams.posY = 0.0f;
    spawnParams.posZ = 0.0f;
    spawnParams.scale = (f32)(int)placement->variant;

    hitState = (ObjHitsPriorityState*)obj->anim.hitReactState;
    lastHitObject = (GameObject*)hitState->lastHitObject;
    if (lastHitObject == NULL) {
        return;
    }
    if (lastHitObject->anim.romDefNo == DLL19D_IGNORED_HIT_SEQUENCE_ID) {
        return;
    }

    (*gPartfxInterface)->spawnEffect(obj, DLL19D_PARTFX_IMPACT, &spawnParams, DLL19D_IMPACT_PARTFX_MODE, -1, NULL);
    (*gPartfxInterface)->spawnEffect(obj, DLL19D_PARTFX_IMPACT, &spawnParams, DLL19D_IMPACT_PARTFX_MODE, -1, NULL);
    (*gPartfxInterface)->spawnEffect(obj, DLL19D_PARTFX_IMPACT, &spawnParams, DLL19D_IMPACT_PARTFX_MODE, -1, NULL);
    state->despawnTimer = DLL19D_DESPAWN_TIMER_RESET;
}

void dll413_update(GameObject* obj) {
    Dll19DState* state;
    const Dll19DPlacement* placement;
    ObjHitsPriorityState* hitState;
    PartFxSpawnParams spawnParams;
    intptr_t lifetime;
    u32 frames;
    f32 zero;

    state = obj->extra;
    placement = (const Dll19DPlacement*)obj->anim.placementData;
    spawnParams.posX = 0.0f;
    spawnParams.posY = 0.0f;
    spawnParams.posZ = 0.0f;
    spawnParams.scale = (f32)(int)placement->variant;

    if ((state->flags & DLL19D_FLAG_POSITION_INITIALIZED) == 0) {
        state->positionX = obj->anim.localPosX;
        state->positionY = obj->anim.localPosY;
        state->positionZ = obj->anim.localPosZ;
        state->flags |= DLL19D_FLAG_POSITION_INITIALIZED;
    }

    hitState = (ObjHitsPriorityState*)obj->anim.hitReactState;
    if (hitState->contactFlags != 0) {
        Sfx_PlayFromObject(obj, SFXTRIG_npu_216);
        (*gPartfxInterface)->spawnEffect(obj, DLL19D_PARTFX_IMPACT, &spawnParams, DLL19D_IMPACT_PARTFX_MODE, -1, NULL);
        (*gPartfxInterface)->spawnEffect(obj, DLL19D_PARTFX_IMPACT, &spawnParams, DLL19D_IMPACT_PARTFX_MODE, -1, NULL);
        (*gPartfxInterface)->spawnEffect(obj, DLL19D_PARTFX_IMPACT, &spawnParams, DLL19D_IMPACT_PARTFX_MODE, -1, NULL);
        state->despawnTimer = DLL19D_DESPAWN_TIMER_RESET;
    }

    if (state->despawnTimer != 0) {
        if ((state->flags & DLL19D_FLAG_STOP_ACTION_INITIALIZED) == 0) {
            getLActions(obj, obj, DLL19D_STOP_ACTION_ID, 0, 0, 0);
            state->flags |= DLL19D_FLAG_STOP_ACTION_INITIALIZED;
        }
        zero = 0.0f;
        obj->anim.velocityX = zero;
        obj->anim.velocityY = zero;
        obj->anim.velocityZ = zero;
        ObjHits_ClearHitVolumes(&obj->anim);
        state->despawnTimer -= 1;
        if (state->despawnTimer <= 0) {
            Obj_FreeObject(obj);
        }
    } else {
        obj->anim.previousLocalPosX = obj->anim.localPosX;
        obj->anim.previousLocalPosY = obj->anim.localPosY;
        obj->anim.previousLocalPosZ = obj->anim.localPosZ;

        obj->anim.rotX = (s16)(obj->anim.rotX + state->angularVelocityX * framesThisStep);
        obj->anim.rotZ = (s16)(obj->anim.rotZ + state->angularVelocityZ * framesThisStep);
        (*gPartfxInterface)->spawnEffect(obj, DLL19D_PARTFX_TRAIL, &spawnParams, DLL19D_FLIGHT_PARTFX_MODE, -1, NULL);

        if ((state->effectTimer -= framesThisStep) <= 0) {
            (*gPartfxInterface)
                ->spawnEffect(obj, DLL19D_PARTFX_PULSE_A, &spawnParams, DLL19D_FLIGHT_PARTFX_MODE, -1, NULL);
            (*gPartfxInterface)
                ->spawnEffect(obj, DLL19D_PARTFX_PULSE_B, &spawnParams, DLL19D_FLIGHT_PARTFX_MODE, -1, NULL);
            (*gPartfxInterface)
                ->spawnEffect(obj, DLL19D_PARTFX_PULSE_C, &spawnParams, DLL19D_FLIGHT_PARTFX_MODE, -1, NULL);
            state->effectTimer = DLL19D_EFFECT_TIMER_RESET;
        }

        state->positionX = obj->anim.velocityX * timeDelta + state->positionX;
        state->positionY = obj->anim.velocityY * timeDelta + state->positionY;
        state->positionZ = obj->anim.velocityZ * timeDelta + state->positionZ;
        state->spinPhase = state->spinPhase + framesThisStep * DLL19D_SPIN_PHASE_STEP;
        obj->anim.localPosX = state->positionX;
        obj->anim.localPosY = state->positionY;
        obj->anim.localPosZ = state->positionZ;

        frames = framesThisStep;
        lifetime = obj->userData1;
        obj->userData1 = lifetime - frames;
        if ((intptr_t)(lifetime - frames) < 0) {
            Obj_FreeObject(obj);
        }
    }
}

void dll413_init(GameObject* obj) {
    const Dll19DPlacement* placement;
    int hitType;

    placement = (const Dll19DPlacement*)obj->anim.placementData;

    if (placement->variant != 0) {
        hitType = DLL19D_VARIANT_HIT_TYPE;
    } else {
        hitType = DLL19D_DEFAULT_HIT_TYPE;
    }
    ObjHits_SetHitVolumeSlot(&obj->anim, DLL19D_HIT_VOLUME_SLOT, hitType, 0);

    if (placement->variant == 1) {
        getLActions(obj, obj, DLL19D_VARIANT_ONE_ACTION_ID, 0, 0, 0);
    } else if (placement->variant == 2) {
        getLActions(obj, obj, DLL19D_VARIANT_TWO_ACTION_ID, 0, 0, 0);
    } else {
        getLActions(obj, obj, DLL19D_DEFAULT_ACTION_ID, 0, 0, 0);
    }
}

void dll413_release(void) {
}

void dll413_initialise(void) {
}

OBJECT_INIT_ADAPTER(gDll19DObjDescriptorInitAdapter, dll413_init, obj)
OBJECT_RENDER_ADAPTER(gDll19DObjDescriptorRenderAdapter, dll413_render)
OBJECT_FREE_ADAPTER(gDll19DObjDescriptorFreeAdapter, dll413_free, obj)
OBJECT_TYPE_ID_ADAPTER(gDll19DObjDescriptorTypeIdAdapter, dll413_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gDll19DObjDescriptorExtraSizeAdapter, dll413_getExtraSize)

RESOURCE_ACQUIRE_ADAPTER(gDll19DObjDescriptorAcquire, dll413_initialise)

ObjectDescriptor gDll19DObjDescriptor = {
    .header =
        {
            .metadata = {0, 0, 0, OBJECT_DESCRIPTOR_FLAGS_10_SLOTS},
            .acquire = gDll19DObjDescriptorAcquire,
            .release = dll413_release,
        },
    .slot02 = NULL,
    .init = gDll19DObjDescriptorInitAdapter,
    .update = dll413_update,
    .hitDetect = dll413_hitDetect,
    .render = gDll19DObjDescriptorRenderAdapter,
    .free = gDll19DObjDescriptorFreeAdapter,
    .getObjectTypeId = gDll19DObjDescriptorTypeIdAdapter,
    .getExtraSize = gDll19DObjDescriptorExtraSizeAdapter,
};
