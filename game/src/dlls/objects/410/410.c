/* DLL 0x19A (slot 410) - timed child-object spawner. */
#include "dlls/objects/410.h"

#include "game/objects/object.h"
#include "game/objects/object_setup.h"
#include "main/audio/sfx_trigger_ids.h"
#include "dlls/objects/201_Baddie.h"
#include "main/dll/baddie_state.h"
#include "main/dll/dll_0082_modgfx.h"
#include "main/frame_timing.h"
#include "main/gamebits.h"
#include "main/object_render.h"
#include "main/resource.h"
#include "sys/objects.h"
#include "sys/objects/lifecycle.h"
#include "main/audio/sfx.h"

#define DLL19A_EFFECT_RESOURCE_ID          0x82
#define DLL19A_RESET_GAMEBIT               0x5B9
#define DLL19A_TRIGGER_GAMEBIT_BASE        0x1CD
#define DLL19A_DROPPED_ITEM_GAMEBIT        0x1CE
#define DLL19A_CHILD_GAMEBIT               0x1E7
#define DLL19A_CHILD_OBJECT_ID             0x2D0
#define DLL19A_CHILD_DROPPED_ITEM_ID       0x49
#define DLL19A_CHILD_INITIAL_WEAPON_ID     1
#define DLL19A_CHILD_AGGRO_RANGE           0xFF
#define DLL19A_CHILD_FLAGS                 2
#define DLL19A_SPAWN_TIMER                 100
#define DLL19A_FULL_ALPHA                  0xFF
#define DLL19A_RENDER_SCALE                1.0f
#define DLL19A_CHILD_DISABLE_CAMERA_TARGET 0x20

typedef struct Dll19APlacement {
    ObjPlacement base;
    u8 unknown18[0x1E - 0x18];
    s8 initialYaw;
    s8 triggerGameBitOffset;
} Dll19APlacement;

typedef struct Dll19AState {
    s16 spawnTimer;
    s16 spawnTimerRate;
} Dll19AState;

STATIC_ASSERT(offsetof(Dll19APlacement, base) == 0x00);
STATIC_ASSERT(offsetof(Dll19APlacement, unknown18) == 0x18);
STATIC_ASSERT(offsetof(Dll19APlacement, initialYaw) == 0x1E);
STATIC_ASSERT(offsetof(Dll19APlacement, triggerGameBitOffset) == 0x1F);

STATIC_ASSERT(sizeof(Dll19AState) == 0x04);
STATIC_ASSERT(offsetof(Dll19AState, spawnTimer) == 0x00);
STATIC_ASSERT(offsetof(Dll19AState, spawnTimerRate) == 0x02);

int dll410_getExtraSize(void) {
    return sizeof(Dll19AState);
}

int dll410_getObjectTypeId(void) {
    return 0;
}

void dll410_free(void) {
}

void dll410_render(GameObject* obj, int renderArg2, int renderArg3, int renderArg4, int renderArg5, s8 visible) {
    s32 isVisible;

    isVisible = visible;
    if (isVisible != 0) {
        objRenderModelAndHitVolumes(obj, renderArg2, renderArg3, renderArg4, renderArg5, DLL19A_RENDER_SCALE);
    }
}

void dll410_hitDetect(void) {
}

void dll410_update(GameObject* obj) {
    const Dll19APlacement* placement;
    Dll19AState* state;
    Dll82Interface** effectResource;
    EnemyPlacement* spawnSetup;
    GameObject* child;
    u8 canSetupObject;

    placement = (const Dll19APlacement*)obj->anim.placementData;
    state = obj->extra;
    if (mainGetBit(DLL19A_RESET_GAMEBIT) != 0) {
        obj->userData2 = 0;
        state->spawnTimer = DLL19A_SPAWN_TIMER;
        state->spawnTimerRate = 0;
        obj->anim.renderAlpha = DLL19A_FULL_ALPHA;
        obj->anim.alpha = DLL19A_FULL_ALPHA;
    } else {
        if (obj->userData2 == 0 && mainGetBit(placement->triggerGameBitOffset + DLL19A_TRIGGER_GAMEBIT_BASE) != 0) {
            effectResource = Resource_Acquire(DLL19A_EFFECT_RESOURCE_ID, 1);
            (*effectResource)->spawn(obj, 0, NULL, 1, -1, NULL);
            (*effectResource)->spawn(obj, 1, NULL, 1, -1, NULL);
            Sfx_PlayFromObject(obj, SFXTRIG_hitpos_6);
            Resource_Release(effectResource);
            state->spawnTimerRate = 1;
            obj->userData2 = 1;
        }
        if (state->spawnTimerRate != 0) {
            state->spawnTimer -= state->spawnTimerRate * framesThisStep;
        }
        if (state->spawnTimer <= 0 && (canSetupObject = Obj_CanSetupObject()) > 0) {
            spawnSetup = (EnemyPlacement*)Obj_AllocObjectSetup(sizeof(EnemyPlacement), DLL19A_CHILD_OBJECT_ID);
            spawnSetup->base.posX = placement->base.posX;
            spawnSetup->base.posY = placement->base.posY;
            spawnSetup->base.posZ = placement->base.posZ;
            spawnSetup->base.color[0] = placement->base.color[0];
            spawnSetup->base.color[1] = placement->base.color[1];
            spawnSetup->base.color[2] = placement->base.color[2];
            spawnSetup->base.color[3] = placement->base.color[3];
            spawnSetup->initialWeaponId = DLL19A_CHILD_INITIAL_WEAPON_ID;
            spawnSetup->gameBit = DLL19A_CHILD_GAMEBIT;
            spawnSetup->unk30 = -1;
            spawnSetup->initialYaw = (s8)(obj->anim.rotX >> 8);
            spawnSetup->flags = DLL19A_CHILD_FLAGS;
            if (mainGetBit(DLL19A_DROPPED_ITEM_GAMEBIT) != 0) {
                spawnSetup->droppedItemId = DLL19A_CHILD_DROPPED_ITEM_ID;
            } else {
                spawnSetup->droppedItemId = -1;
            }
            spawnSetup->aggroRangeByte = DLL19A_CHILD_AGGRO_RANGE;
            spawnSetup->triggerSequenceId = -1;
            {
                int hitPoints;

                hitPoints = placement->triggerGameBitOffset;
                spawnSetup->hitPoints = hitPoints;
            }
            child = objSetupObject(&spawnSetup->base, 5, obj->anim.mapEventSlot, -1, obj->anim.parent);
            if (child != NULL && child->extra != NULL) {
                ((GroundBaddieState*)child->extra)->configFlags = DLL19A_CHILD_DISABLE_CAMERA_TARGET;
            }
            state->spawnTimer = DLL19A_SPAWN_TIMER;
            state->spawnTimerRate = 0;
        }
    }
}

void dll410_init(GameObject* obj, const Dll19APlacement* placement) {
    Dll19AState* state;

    state = obj->extra;
    obj->anim.rotX = (s16)((s32)placement->initialYaw * 0x100);
    obj->userData2 = 0;
    state->spawnTimer = DLL19A_SPAWN_TIMER;
    state->spawnTimerRate = 0;
    obj->anim.renderAlpha = DLL19A_FULL_ALPHA;
    obj->anim.alpha = DLL19A_FULL_ALPHA;
}

void dll410_release(void) {
}

void dll410_initialise(void) {
}

OBJECT_INIT_ADAPTER(gDll19AObjDescriptorInitAdapter, dll410_init, obj, placement)
OBJECT_HIT_DETECT_ADAPTER(gDll19AObjDescriptorHitDetectAdapter, dll410_hitDetect)
OBJECT_FREE_ADAPTER(gDll19AObjDescriptorFreeAdapter, dll410_free)
OBJECT_TYPE_ID_ADAPTER(gDll19AObjDescriptorTypeIdAdapter, dll410_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gDll19AObjDescriptorExtraSizeAdapter, dll410_getExtraSize)

RESOURCE_ACQUIRE_ADAPTER(gDll19AObjDescriptorAcquire, dll410_initialise)

ObjectDescriptor gDll19AObjDescriptor = {
    .header =
        {
            .metadata = {0, 0, 0, OBJECT_DESCRIPTOR_FLAGS_10_SLOTS},
            .acquire = gDll19AObjDescriptorAcquire,
            .release = dll410_release,
        },
    .init = gDll19AObjDescriptorInitAdapter,
    .update = dll410_update,
    .hitDetect = gDll19AObjDescriptorHitDetectAdapter,
    .render = dll410_render,
    .free = gDll19AObjDescriptorFreeAdapter,
    .getObjectTypeId = gDll19AObjDescriptorTypeIdAdapter,
    .getExtraSize = gDll19AObjDescriptorExtraSizeAdapter,
};
