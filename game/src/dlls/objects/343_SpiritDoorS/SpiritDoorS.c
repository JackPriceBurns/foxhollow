/* Spirit-door orbit marker gated by its placement game bit. */

#include "dlls/objects/343_SpiritDoorS.h"

#include "main/gamebits.h"
#include "main/objfx.h"
#include "main/object_render.h"
#include "main/objtype.h"

#define SPIRIT_DOOR_SPIRIT_PULSE_TYPE 5
#define SPIRIT_DOOR_SPIRIT_MAX_ALPHA  0xFF

f32 gSpiritDoorSpiritPulseScale = 0.7f;

int spiritDoorSpirit_getExtraSize(void) {
    return sizeof(SpiritDoorSpiritState);
}

int spiritDoorSpirit_getObjectTypeId(void) {
    return 0;
}

void spiritDoorSpirit_free(GameObject* obj) {
    objFreeObjectType(obj, SPIRIT_DOOR_SPIRIT_OBJECT_GROUP);
}

void spiritDoorSpirit_render(GameObject* obj, int renderArg2, int renderArg3, int renderArg4, int renderArg5,
                             s8 visible) {
    SpiritDoorSpiritState* state = obj->extra;
    if (visible == 0 || state->active == 0) {
        return;
    }

    objRenderModelAndHitVolumes(obj, renderArg2, renderArg3, renderArg4, renderArg5, 1.0f);
}

void spiritDoorSpirit_hitDetect(void) {
}

void spiritDoorSpirit_update(GameObject* obj) {
    SpiritDoorSpiritState* state = obj->extra;
    SpiritDoorSpiritPlacement* placement = (SpiritDoorSpiritPlacement*)obj->anim.placement;
    s16 gateGameBit = ObjAnim_ReadPlacementS16(&obj->anim, &placement->gateGameBit);

    if (state->active == 0) {
        state->active = mainGetBit(gateGameBit) == 0;
        if (state->active != 0) {
            objAddObjectType(obj, SPIRIT_DOOR_SPIRIT_OBJECT_GROUP);
        }

        if (obj->anim.alpha != 0) {
            obj->anim.alpha--;
        }
    } else {
        objfx_spawnPulseBurst(obj, gSpiritDoorSpiritPulseScale, SPIRIT_DOOR_SPIRIT_PULSE_TYPE, 0, 0, NULL);
        state->active = mainGetBit(gateGameBit) == 0;
        if (state->active == 0) {
            objFreeObjectType(obj, SPIRIT_DOOR_SPIRIT_OBJECT_GROUP);
        }

        if (obj->anim.alpha < SPIRIT_DOOR_SPIRIT_MAX_ALPHA) {
            obj->anim.alpha++;
        }
    }
}

void spiritDoorSpirit_init(GameObject* obj) {
    SpiritDoorSpiritState* state = obj->extra;
    state->active = 0;
    obj->anim.alpha = 0;
}

void spiritDoorSpirit_release(void) {
}

void spiritDoorSpirit_initialise(void) {
}

OBJECT_INIT_ADAPTER(gSpiritDoorSpiritObjDescriptorInitAdapter, spiritDoorSpirit_init, obj)
OBJECT_HIT_DETECT_ADAPTER(gSpiritDoorSpiritObjDescriptorHitDetectAdapter, spiritDoorSpirit_hitDetect)
OBJECT_FREE_ADAPTER(gSpiritDoorSpiritObjDescriptorFreeAdapter, spiritDoorSpirit_free, obj)
OBJECT_TYPE_ID_ADAPTER(gSpiritDoorSpiritObjDescriptorTypeIdAdapter, spiritDoorSpirit_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gSpiritDoorSpiritObjDescriptorExtraSizeAdapter, spiritDoorSpirit_getExtraSize)

RESOURCE_ACQUIRE_ADAPTER(gSpiritDoorSpiritObjDescriptorAcquire, spiritDoorSpirit_initialise)

ObjectDescriptor gSpiritDoorSpiritObjDescriptor = {
    {
        {
            0,
            0,
            0,
            OBJECT_DESCRIPTOR_FLAGS_10_SLOTS,
        },
        gSpiritDoorSpiritObjDescriptorAcquire,
        spiritDoorSpirit_release,
    },
    0,
    gSpiritDoorSpiritObjDescriptorInitAdapter,
    spiritDoorSpirit_update,
    gSpiritDoorSpiritObjDescriptorHitDetectAdapter,
    spiritDoorSpirit_render,
    gSpiritDoorSpiritObjDescriptorFreeAdapter,
    gSpiritDoorSpiritObjDescriptorTypeIdAdapter,
    gSpiritDoorSpiritObjDescriptorExtraSizeAdapter,
};
