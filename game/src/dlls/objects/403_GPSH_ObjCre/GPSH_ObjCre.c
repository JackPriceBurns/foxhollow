/*
 * GPSH_ObjCre (DLL 0x193) - Test of Knowledge symbol creator.
 *
 * The shrine activates six indexed child types. Each creator counts down,
 * emits a hit effect, and spawns its configured child at the creator's
 * position. The shrine reset bit re-arms the creator for another attempt.
 */
#include "dlls/objects/403_GPSH_ObjCre.h"

#include "dlls/objects/402_GPSH_Shrine.h"
#include "game/objects/object.h"
#include "game/objects/object_setup.h"
#include "main/audio/sfx.h"
#include "main/audio/sfx_trigger_ids.h"
#include "main/frame_timing.h"
#include "main/gamebit_ids.h"
#include "main/gamebits.h"
#include "main/object_render.h"
#include "main/objfx.h"
#include "sys/objects.h"
#include "sys/objects/lifecycle.h"

typedef struct GPSHObjCreatorPlacement {
    ObjPlacement base;
    s16 symbolSpawnActivationGameBit;
    s16 childTypeIndex;
    u8 unknown1C[0x1E - 0x1C];
    s8 initialYaw;
    u8 unknown1F[0x24 - 0x1F];
} GPSHObjCreatorPlacement;

STATIC_ASSERT(sizeof(GPSHObjCreatorPlacement) == 0x24);
STATIC_ASSERT(offsetof(GPSHObjCreatorPlacement, base) == 0x00);
STATIC_ASSERT(offsetof(GPSHObjCreatorPlacement, symbolSpawnActivationGameBit) == 0x18);
STATIC_ASSERT(offsetof(GPSHObjCreatorPlacement, childTypeIndex) == 0x1A);
STATIC_ASSERT(offsetof(GPSHObjCreatorPlacement, unknown1C) == 0x1C);
STATIC_ASSERT(offsetof(GPSHObjCreatorPlacement, initialYaw) == 0x1E);
STATIC_ASSERT(offsetof(GPSHObjCreatorPlacement, unknown1F) == 0x1F);

typedef struct GPSHObjCreatorFlags {
    u8 childSpawned : 1;
    u8 unknownBits : 7;
} GPSHObjCreatorFlags;

typedef struct GPSHObjCreatorState {
    f32 spawnTimer;
    u8 childTypeIndex;
    GPSHObjCreatorFlags flags;
    u8 unknown06[0x08 - 0x06];
} GPSHObjCreatorState;

STATIC_ASSERT(sizeof(GPSHObjCreatorFlags) == 0x01);
STATIC_ASSERT(sizeof(GPSHObjCreatorState) == 0x08);
STATIC_ASSERT(offsetof(GPSHObjCreatorState, spawnTimer) == 0x00);
STATIC_ASSERT(offsetof(GPSHObjCreatorState, childTypeIndex) == 0x04);
STATIC_ASSERT(offsetof(GPSHObjCreatorState, flags) == 0x05);
STATIC_ASSERT(offsetof(GPSHObjCreatorState, unknown06) == 0x06);

typedef struct GPSHObjCreatorChildSetup {
    ObjPlacement base;
    u8 yawByte;
    u8 unknown19;
    s16 unknown1A;
    u8 unknown1C[0x24 - 0x1C];
} GPSHObjCreatorChildSetup;

STATIC_ASSERT(sizeof(GPSHObjCreatorChildSetup) == 0x24);
STATIC_ASSERT(offsetof(GPSHObjCreatorChildSetup, base) == 0x00);
STATIC_ASSERT(offsetof(GPSHObjCreatorChildSetup, yawByte) == 0x18);
STATIC_ASSERT(offsetof(GPSHObjCreatorChildSetup, unknown19) == 0x19);
STATIC_ASSERT(offsetof(GPSHObjCreatorChildSetup, unknown1A) == 0x1A);
STATIC_ASSERT(offsetof(GPSHObjCreatorChildSetup, unknown1C) == 0x1C);

#define GPSH_OBJ_CREATOR_OBJECT_TYPE_ID       0
#define GPSH_OBJ_CREATOR_CHILD_TYPE_COUNT     6
#define GPSH_OBJ_CREATOR_CHILD_OBJECT_ID_BASE 0x1F4
#define GPSH_OBJ_CREATOR_SPAWN_DELAY          100.0f
#define GPSH_OBJ_CREATOR_HIT_EFFECT_SCALE     0.6f
#define GPSH_OBJ_CREATOR_HIT_EFFECT_ID        2
#define GPSH_OBJ_CREATOR_HIT_EFFECT_VARIANT   1
#define GPSH_OBJ_CREATOR_HIT_EFFECT_COUNT     1
#define GPSH_OBJ_CREATOR_CHILD_COLOR_RED      0x20
#define GPSH_OBJ_CREATOR_CHILD_COLOR_GREEN    2
#define GPSH_OBJ_CREATOR_FULL_ALPHA           0xFF
#define GPSH_OBJ_CREATOR_YAW_SHIFT            8
#define GPSH_OBJ_CREATOR_CHILD_SETUP_FLAGS    5
#define GPSH_OBJ_CREATOR_NO_OBJECT_INDEX      -1
#define GPSH_OBJ_CREATOR_SFX_SOURCE           0
#define GPSH_OBJ_CREATOR_SFX_LIMIT            1

s16 gGPSHObjCreatorChildParam1AValues[GPSH_OBJ_CREATOR_CHILD_TYPE_COUNT] = {
    0x28, 0x28, 0x30, 0x30, 0x2D, 0x2D,
};

int gpshObjCreator_getExtraSize(void) {
    return sizeof(GPSHObjCreatorState);
}

int gpshObjCreator_getObjectTypeId(void) {
    return GPSH_OBJ_CREATOR_OBJECT_TYPE_ID;
}

void gpshObjCreator_free(void) {
}

void gpshObjCreator_render(GameObject* obj, int renderArg2, int renderArg3, int renderArg4, int renderArg5,
                           s8 visible) {
    if (visible != 0) {
        objRenderModelAndHitVolumes(obj, renderArg2, renderArg3, renderArg4, renderArg5, 1.0f);
    }
}

void gpshObjCreator_hitDetect(void) {
}

void gpshObjCreator_update(GameObject* obj) {
    GPSHObjCreatorState* state;
    GPSHObjCreatorChildSetup* childSetup;
    u8 canSetupObject;

    state = obj->extra;
    if (mainGetBit(GAMEBIT_GPSH_ResetSymbolCreators) != 0) {
        obj->userData2 = 0;
        state->flags.childSpawned = 0;
        obj->anim.renderAlpha = GPSH_OBJ_CREATOR_FULL_ALPHA;
        obj->anim.alpha = GPSH_OBJ_CREATOR_FULL_ALPHA;
    }
    if (state->flags.childSpawned != 0) {
        return;
    }
    if (obj->userData2 == 0) {
        if (mainGetBit(GAMEBIT_GPSH_SpawnKnowledgeSymbols) != 0) {
            state->spawnTimer = GPSH_OBJ_CREATOR_SPAWN_DELAY;
            obj->userData2 = 1;
        }
    }
    canSetupObject = Obj_CanSetupObject();
    if (canSetupObject == 0) {
        return;
    }
    if (!state->spawnTimer) {
        return;
    }

    state->spawnTimer -= timeDelta;
    objfx_spawnHitEffectBurst(obj, GPSH_OBJ_CREATOR_HIT_EFFECT_SCALE, GPSH_OBJ_CREATOR_HIT_EFFECT_ID,
                              GPSH_OBJ_CREATOR_HIT_EFFECT_VARIANT, GPSH_OBJ_CREATOR_HIT_EFFECT_COUNT, NULL);
    if (state->spawnTimer <= 0.0f) {
        Sfx_PlayFromObjectLimited(GPSH_OBJ_CREATOR_SFX_SOURCE, SFXTRIG_wp_hitpos_6_167, GPSH_OBJ_CREATOR_SFX_LIMIT);
        childSetup = (GPSHObjCreatorChildSetup*)Obj_AllocObjectSetup(
            sizeof(GPSHObjCreatorChildSetup), state->childTypeIndex + GPSH_OBJ_CREATOR_CHILD_OBJECT_ID_BASE);
        state->flags.childSpawned = 1;
        childSetup->base.color[3] = GPSH_OBJ_CREATOR_FULL_ALPHA;
        childSetup->base.color[0] = GPSH_OBJ_CREATOR_CHILD_COLOR_RED;
        childSetup->base.color[1] = GPSH_OBJ_CREATOR_CHILD_COLOR_GREEN;
        childSetup->base.posX = obj->anim.localPosX;
        childSetup->base.posY = obj->anim.localPosY;
        childSetup->base.posZ = obj->anim.localPosZ;
        childSetup->base.objectId = (s16)(state->childTypeIndex + GPSH_OBJ_CREATOR_CHILD_OBJECT_ID_BASE);
        childSetup->yawByte = (u8)(obj->anim.rotX >> GPSH_OBJ_CREATOR_YAW_SHIFT);
        childSetup->unknown1A = gGPSHObjCreatorChildParam1AValues[state->childTypeIndex];
        objSetupObject(&childSetup->base, GPSH_OBJ_CREATOR_CHILD_SETUP_FLAGS, obj->anim.mapEventSlot,
                       GPSH_OBJ_CREATOR_NO_OBJECT_INDEX, obj->anim.parent);
    }
}

void gpshObjCreator_init(GameObject* obj, const GPSHObjCreatorPlacement* placement) {
    GPSHObjCreatorState* state;

    state = obj->extra;
    obj->anim.rotX = (s16)((s32)placement->initialYaw * 0x100);
    obj->userData2 = 0;
    state->childTypeIndex = (u8)ObjAnim_ReadPlacementS16(&obj->anim, &placement->childTypeIndex);
    state->flags.childSpawned = 0;
    obj->anim.renderAlpha = GPSH_OBJ_CREATOR_FULL_ALPHA;
    obj->anim.alpha = GPSH_OBJ_CREATOR_FULL_ALPHA;
}

void gpshObjCreator_release(void) {
}

void gpshObjCreator_initialise(void) {
}

OBJECT_INIT_ADAPTER(gGPSHObjCreatorObjDescriptorInitAdapter, gpshObjCreator_init, obj, placement)
OBJECT_HIT_DETECT_ADAPTER(gGPSHObjCreatorObjDescriptorHitDetectAdapter, gpshObjCreator_hitDetect)
OBJECT_FREE_ADAPTER(gGPSHObjCreatorObjDescriptorFreeAdapter, gpshObjCreator_free)
OBJECT_TYPE_ID_ADAPTER(gGPSHObjCreatorObjDescriptorTypeIdAdapter, gpshObjCreator_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gGPSHObjCreatorObjDescriptorExtraSizeAdapter, gpshObjCreator_getExtraSize)

RESOURCE_ACQUIRE_ADAPTER(gGPSHObjCreatorObjDescriptorAcquire, gpshObjCreator_initialise)

ObjectDescriptor10WithPadding gGPSHObjCreatorObjDescriptor = {
    .descriptor =
        {
            .header.metadata[3] = OBJECT_DESCRIPTOR_FLAGS_10_SLOTS,
            .header.acquire = gGPSHObjCreatorObjDescriptorAcquire,
            .header.release = gpshObjCreator_release,
            .init = gGPSHObjCreatorObjDescriptorInitAdapter,
            .update = gpshObjCreator_update,
            .hitDetect = gGPSHObjCreatorObjDescriptorHitDetectAdapter,
            .render = gpshObjCreator_render,
            .free = gGPSHObjCreatorObjDescriptorFreeAdapter,
            .getObjectTypeId = gGPSHObjCreatorObjDescriptorTypeIdAdapter,
            .getExtraSize = gGPSHObjCreatorObjDescriptorExtraSizeAdapter,
        },
};
