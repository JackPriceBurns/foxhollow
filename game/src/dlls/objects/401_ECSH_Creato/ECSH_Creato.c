/*
 * ECSH_Creato (DLL 0x191) - ECSH shrine SharpClaw encounter spawner.
 *
 * A game bit triggers its activation effects and starts a countdown. Once the
 * countdown expires, the creator spawns object ID 0x11, which retail
 * OBJINDEX.bin maps to "sharpclawGr" (DLL 0xC9).
 */
#include "dlls/objects/401_ECSH_Creato.h"

#include "game/objects/object.h"
#include "game/objects/object_setup.h"
#include "main/audio/sfx.h"
#include "main/audio/sfx_trigger_ids.h"
#include "dlls/objects/201_Baddie.h"
#include "main/dll/baddie_state.h"
#include "main/dll/dll_0082_modgfx.h"
#include "main/frame_timing.h"
#include "main/gamebits.h"
#include "main/mm.h"
#include "main/object_render.h"
#include "main/resource.h"
#include "sys/objects.h"
#include "sys/objects/lifecycle.h"

#define ECSH_CREATOR_EFFECT_RESOURCE_ID  0x82
#define ECSH_CREATOR_SHARPCLAW_OBJECT_ID 0x11

#define ECSH_CREATOR_SPAWN_TIMER               100
#define ECSH_CREATOR_SHARPCLAW_HIT_POINTS_BASE 2

#define ECSH_CREATOR_SHARPCLAW_INITIAL_WEAPON_ID       3
#define ECSH_CREATOR_SHARPCLAW_FLAGS                   2
#define ECSH_CREATOR_SHARPCLAW_DISABLE_CAMERA_TARGET   0x20
#define ECSH_CREATOR_SHARPCLAW_AGGRO_RANGE_BYTE        0xFF
#define ECSH_CREATOR_SHARPCLAW_INVALID_DROPPED_ITEM_ID -1
#define ECSH_CREATOR_SHARPCLAW_NO_TRIGGER_SEQUENCE     -1

#define ECSH_CREATOR_SETUP_ALLOC_TYPE  0xE
#define ECSH_CREATOR_SETUP_ALLOC_NAME  0
#define ECSH_CREATOR_CHILD_SETUP_FLAGS 5
#define ECSH_CREATOR_NO_MAP_ID         -1
#define ECSH_CREATOR_NO_OBJECT_INDEX   -1

#define ECSH_CREATOR_INITIAL_YAW_SHIFT 8
#define ECSH_CREATOR_FULL_ALPHA        0xFF

typedef struct ECSHCreatorPlacement {
    ObjPlacement base;
    s16 triggerGameBit;
    u8 unknown1A[0x1E - 0x1A];
    s8 initialYaw;
    s8 childGameBitOffset;
    u8 hitPointsOffset;
    u8 unknown21[0x24 - 0x21];
} ECSHCreatorPlacement;

STATIC_ASSERT(sizeof(ECSHCreatorPlacement) == 0x24);
STATIC_ASSERT(offsetof(ECSHCreatorPlacement, base) == 0x00);
STATIC_ASSERT(offsetof(ECSHCreatorPlacement, triggerGameBit) == 0x18);
STATIC_ASSERT(offsetof(ECSHCreatorPlacement, unknown1A) == 0x1A);
STATIC_ASSERT(offsetof(ECSHCreatorPlacement, initialYaw) == 0x1E);
STATIC_ASSERT(offsetof(ECSHCreatorPlacement, childGameBitOffset) == 0x1F);
STATIC_ASSERT(offsetof(ECSHCreatorPlacement, hitPointsOffset) == 0x20);
STATIC_ASSERT(offsetof(ECSHCreatorPlacement, unknown21) == 0x21);

typedef struct ECSHCreatorState {
    s16 spawnTimer;
    s16 spawnTimerRate;
    s16 triggerGameBit;
    s16 unknown06;
    s16 sharpClawHitPoints;
} ECSHCreatorState;

STATIC_ASSERT(sizeof(ECSHCreatorState) == 0x0A);
STATIC_ASSERT(offsetof(ECSHCreatorState, spawnTimer) == 0x00);
STATIC_ASSERT(offsetof(ECSHCreatorState, spawnTimerRate) == 0x02);
STATIC_ASSERT(offsetof(ECSHCreatorState, triggerGameBit) == 0x04);
STATIC_ASSERT(offsetof(ECSHCreatorState, unknown06) == 0x06);
STATIC_ASSERT(offsetof(ECSHCreatorState, sharpClawHitPoints) == 0x08);

int ecshCreator_getExtraSize(void) {
    return sizeof(ECSHCreatorState);
}

int ecshCreator_getObjectTypeId(void) {
    return 0;
}

void ecshCreator_free(void) {
}

void ecshCreator_render(GameObject* obj, int renderArg2, int renderArg3, int renderArg4, int renderArg5, s8 visible) {
    s32 isVisible;

    isVisible = visible;
    if (isVisible != 0) {
        objRenderModelAndHitVolumes(obj, renderArg2, renderArg3, renderArg4, renderArg5, 1.0f);
    }
}

void ecshCreator_hitDetect(void) {
}

void ecshCreator_update(GameObject* obj) {
    const ECSHCreatorPlacement* placement;
    ECSHCreatorState* state;
    Dll82Interface** effectResource;
    EnemyPlacement* spawnSetup;
    GameObject* sharpClaw;
    u8 canSetupObject;

    placement = (const ECSHCreatorPlacement*)obj->anim.placementData;
    state = obj->extra;
    if (obj->userData2 == 0 && mainGetBit(state->triggerGameBit) != 0) {
        effectResource = Resource_Acquire(ECSH_CREATOR_EFFECT_RESOURCE_ID, 1);
        (*effectResource)->spawn(obj, 0, NULL, 1, -1, NULL);
        (*effectResource)->spawn(obj, 1, NULL, 1, -1, NULL);
        Sfx_PlayFromObject(obj, SFXTRIG_wp_hitpos_6);
        Resource_Release(effectResource);
        state->spawnTimerRate = 1;
        obj->userData2 = 1;
    }
    if (state->spawnTimerRate != 0) {
        state->spawnTimer -= state->spawnTimerRate * framesThisStep;
    }
    canSetupObject = Obj_CanSetupObject();
    if (canSetupObject > 0 && state->spawnTimer <= 0) {
        spawnSetup = mmAlloc(sizeof(EnemyPlacement), ECSH_CREATOR_SETUP_ALLOC_TYPE, ECSH_CREATOR_SETUP_ALLOC_NAME);
        spawnSetup->base.posX = placement->base.posX;
        spawnSetup->base.posY = placement->base.posY;
        spawnSetup->base.posZ = placement->base.posZ;
        spawnSetup->base.objectId = ECSH_CREATOR_SHARPCLAW_OBJECT_ID;
        spawnSetup->base.ident = ECSH_CREATOR_NO_MAP_ID;
        spawnSetup->base.color[0] = placement->base.color[0];
        spawnSetup->base.color[1] = placement->base.color[1];
        spawnSetup->base.color[2] = placement->base.color[2];
        spawnSetup->base.color[3] = placement->base.color[3];
        spawnSetup->initialWeaponId = ECSH_CREATOR_SHARPCLAW_INITIAL_WEAPON_ID;
        spawnSetup->objectFlagBits = 0;
        spawnSetup->gameBit = state->triggerGameBit + placement->childGameBitOffset;
        spawnSetup->unk30 = -1;
        spawnSetup->initialYaw = (s8)(obj->anim.rotX >> ECSH_CREATOR_INITIAL_YAW_SHIFT);
        spawnSetup->flags = ECSH_CREATOR_SHARPCLAW_FLAGS;
        spawnSetup->unk20 = 0;
        spawnSetup->unk1E = 0;
        spawnSetup->droppedItemId = ECSH_CREATOR_SHARPCLAW_INVALID_DROPPED_ITEM_ID;
        spawnSetup->aggroRangeByte = ECSH_CREATOR_SHARPCLAW_AGGRO_RANGE_BYTE;
        spawnSetup->triggerSequenceId = ECSH_CREATOR_SHARPCLAW_NO_TRIGGER_SEQUENCE;
        spawnSetup->unk24 = 0;
        spawnSetup->respawnDelay = 0;
        spawnSetup->unk34 = 0xFFFF;
        spawnSetup->gameBit2 = 0;
        spawnSetup->hitPoints = state->sharpClawHitPoints;
        sharpClaw = objSetupObject(&spawnSetup->base, ECSH_CREATOR_CHILD_SETUP_FLAGS, obj->anim.mapEventSlot,
                                    ECSH_CREATOR_NO_OBJECT_INDEX, obj->anim.parent);
        if (sharpClaw != NULL) {
            ((GroundBaddieState*)sharpClaw->extra)->configFlags = ECSH_CREATOR_SHARPCLAW_DISABLE_CAMERA_TARGET;
        }
        state->spawnTimer = ECSH_CREATOR_SPAWN_TIMER;
        state->spawnTimerRate = 0;
    }
}

void ecshCreator_init(GameObject* obj, const ECSHCreatorPlacement* placement) {
    ECSHCreatorState* state = obj->extra;

    obj->anim.rotX = (s16)((s32)placement->initialYaw * 0x100);
    obj->userData2 = 0;
    state->spawnTimer = ECSH_CREATOR_SPAWN_TIMER;
    state->spawnTimerRate = 0;
    obj->anim.renderAlpha = ECSH_CREATOR_FULL_ALPHA;
    obj->anim.alpha = ECSH_CREATOR_FULL_ALPHA;
    state->triggerGameBit = ObjAnim_ReadPlacementS16(&obj->anim, &placement->triggerGameBit);
    state->sharpClawHitPoints = ECSH_CREATOR_SHARPCLAW_HIT_POINTS_BASE;
    state->sharpClawHitPoints += placement->hitPointsOffset;
}

void ecshCreator_release(void) {
}

void ecshCreator_initialise(void) {
}

OBJECT_INIT_ADAPTER(gECSHCreatorObjDescriptorInitAdapter, ecshCreator_init, obj, placement)
OBJECT_HIT_DETECT_ADAPTER(gECSHCreatorObjDescriptorHitDetectAdapter, ecshCreator_hitDetect)
OBJECT_FREE_ADAPTER(gECSHCreatorObjDescriptorFreeAdapter, ecshCreator_free)
OBJECT_TYPE_ID_ADAPTER(gECSHCreatorObjDescriptorTypeIdAdapter, ecshCreator_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gECSHCreatorObjDescriptorExtraSizeAdapter, ecshCreator_getExtraSize)

RESOURCE_ACQUIRE_ADAPTER(gECSHCreatorObjDescriptorAcquire, ecshCreator_initialise)

ObjectDescriptor gECSHCreatorObjDescriptor = {
    .header =
        {
            .metadata = {0, 0, 0, OBJECT_DESCRIPTOR_FLAGS_10_SLOTS},
            .acquire = gECSHCreatorObjDescriptorAcquire,
            .release = ecshCreator_release,
        },
    .init = gECSHCreatorObjDescriptorInitAdapter,
    .update = ecshCreator_update,
    .hitDetect = gECSHCreatorObjDescriptorHitDetectAdapter,
    .render = ecshCreator_render,
    .free = gECSHCreatorObjDescriptorFreeAdapter,
    .getObjectTypeId = gECSHCreatorObjDescriptorTypeIdAdapter,
    .getExtraSize = gECSHCreatorObjDescriptorExtraSizeAdapter,
};
