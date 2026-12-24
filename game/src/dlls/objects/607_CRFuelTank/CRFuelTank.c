/* CRFuelTank (DLL 607): CloudRunner fuel-tank object callbacks. */

#include "dlls/objects/607_CRFuelTank.h"
#include "dlls/objects/597_SnowBike.h"

#include "main/audio/sfx_trigger_ids.h"
#include "main/gamebits.h"
#include "main/audio/sfx.h"
#include "main/maketex_timer.h"
#include "main/objhits.h"
#include "sys/objects.h"

#define CRFUELTANK_HIT_PRIORITY   0x1d
#define CRFUELTANK_RESPAWN_FRAMES 0x708

static inline int crfueltank_hitVolumeId(GameObject* obj, CrFuelTankPlacementPrefix* def) {
    return ObjAnim_ReadPlacementS16(&obj->anim, &def->hitVolumeIdTimes10) / 10;
}

int crfueltank_getExtraSize(void) {
    return sizeof(CrFuelTankState);
}

int crfueltank_getObjectTypeId(void) {
    return 0;
}

void crfueltank_free(void) {
}

void crfueltank_render(void) {
}

void crfueltank_hitDetect(GameObject* obj) {
    CrFuelTankPlacementPrefix* def;
    ObjHitsPriorityState* hitState;
    GameObject* hitObj;
    s16 hitGameBit;

    hitState = ObjAnim_GetPriorityHitState(&obj->anim);
    def = (CrFuelTankPlacementPrefix*)obj->anim.placementData;
    hitGameBit = ObjAnim_ReadPlacementS16(&obj->anim, &def->hitGameBit);
    if ((hitState != NULL) && (hitState->lastHitObject != 0)) {
        hitObj = (GameObject*)hitState->lastHitObject;
        if (hitObj->anim.romDefNo == SNOWBIKE_CR_BIKE_OBJ) {
            ObjHits_DisableObject(obj);
            Sfx_PlayFromObject(Obj_GetPlayerObject(), SFXTRIG_ar_barrel16);
            obj->anim.alpha = 0xfa;
            obj->userData2 = 1;
            if (hitGameBit != -1) {
                mainSetBits(hitGameBit, 1);
            }
            obj->anim.velocityX = hitObj->anim.velocityX;
            obj->anim.velocityY = 0.07f + hitObj->anim.velocityY;
            obj->anim.velocityZ = hitObj->anim.velocityZ;
        }
    }
}

void crfueltank_update(GameObject* obj) {
    CrFuelTankPlacementPrefix* def;
    CrFuelTankState* state;

    def = (CrFuelTankPlacementPrefix*)obj->anim.placementData;
    state = obj->extra;
    if (timerIsActive(&state->respawnTimer) != 0) {
        if (timerCountDown(&state->respawnTimer) != 0) {
            ObjHits_EnableObject(obj);
            obj->anim.flags &= (s16)~OBJANIM_FLAG_HIDDEN;
            obj->anim.alpha = 0xff;
        }
    } else {
        if (obj->anim.alpha < 0xff) {
            obj->anim.flags |= OBJANIM_FLAG_HIDDEN;
            s16toFloat(&state->respawnTimer, CRFUELTANK_RESPAWN_FRAMES);
        } else {
            ObjHits_SetHitVolumeSlot(&obj->anim, CRFUELTANK_HIT_PRIORITY, crfueltank_hitVolumeId(obj, def), 0);
        }
    }
}

void crfueltank_init(GameObject* obj, CrFuelTankPlacementPrefix* def) {
    CrFuelTankState* state;
    s16 hitGameBit;

    state = obj->extra;
    hitGameBit = ObjAnim_ReadPlacementS16(&obj->anim, &def->hitGameBit);
    ObjHits_EnableObject(obj);
    ObjHits_SetHitVolumeSlot(&obj->anim, CRFUELTANK_HIT_PRIORITY, crfueltank_hitVolumeId(obj, def), 0);
    storeZeroToFloatParam(&state->respawnTimer);
    if ((hitGameBit != -1) && (mainGetBit(hitGameBit) != 0)) {
        s16toFloat(&state->respawnTimer, CRFUELTANK_RESPAWN_FRAMES);
        ObjHits_DisableObject(obj);
        obj->anim.flags |= OBJANIM_FLAG_HIDDEN;
        obj->anim.alpha = 0;
    }
}

void crfueltank_release(void) {
}

void crfueltank_initialise(void) {
}

OBJECT_INIT_ADAPTER(gCrFuelTankObjDescriptorInitAdapter, crfueltank_init, obj, placement)
OBJECT_RENDER_ADAPTER(gCrFuelTankObjDescriptorRenderAdapter, crfueltank_render)
OBJECT_FREE_ADAPTER(gCrFuelTankObjDescriptorFreeAdapter, crfueltank_free)
OBJECT_TYPE_ID_ADAPTER(gCrFuelTankObjDescriptorTypeIdAdapter, crfueltank_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gCrFuelTankObjDescriptorExtraSizeAdapter, crfueltank_getExtraSize)

RESOURCE_ACQUIRE_ADAPTER(gCrFuelTankObjDescriptorAcquire, crfueltank_initialise)

ObjectDescriptor gCrFuelTankObjDescriptor = {
    .header =
        {
            .metadata = {0, 0, 0, OBJECT_DESCRIPTOR_FLAGS_10_SLOTS},
            .acquire = gCrFuelTankObjDescriptorAcquire,
            .release = crfueltank_release,
        },
    .init = gCrFuelTankObjDescriptorInitAdapter,
    .update = crfueltank_update,
    .hitDetect = crfueltank_hitDetect,
    .render = gCrFuelTankObjDescriptorRenderAdapter,
    .free = gCrFuelTankObjDescriptorFreeAdapter,
    .getObjectTypeId = gCrFuelTankObjDescriptorTypeIdAdapter,
    .getExtraSize = gCrFuelTankObjDescriptorExtraSizeAdapter,
};
