/*
 * CNTcounter (DLL 692) is a game-bit-driven counter. A nonzero input starts
 * an idle counter without clearing that input. A later active update consumes
 * the input's value as a decrement and clears it. Reaching zero sets the done
 * game bit; initialization and restarting do not reset that completion bit.
 * The optional shared HUD number is written before consuming the decrement.
 */
#include "dlls/objects/692_CNTcounter.h"
#include "game/objects/object.h"
#include "main/gamebits.h"
#include "main/model_engine.h"

int CntCounter_getExtraSize(void) {
    return sizeof(CntCounterState);
}

int CntCounter_getObjectTypeId(void) {
    return 0;
}

void CntCounter_free(GameObject* obj) {
    CntCounterState* state = obj->extra;
    if (state->displayHud != 0) {
        hudNumberSet(-1);
    }
}

void CntCounter_render(void) {
}

void CntCounter_hitDetect(void) {
}

void CntCounter_update(GameObject* obj) {
    CntCounterState* state = obj->extra;
    CntCounterPlacementPrefix* setup = (CntCounterPlacementPrefix*)obj->anim.placementData;

    if (state->remainingCount != 0) {
        int decrementAmount;
        if (state->displayHud != 0) {
            hudNumberSet(state->remainingCount);
        }
        decrementAmount = mainGetBit(ObjAnim_ReadPlacementS16(&obj->anim, &(setup->countInputGameBit)));
        if (decrementAmount != 0) {
            mainSetBits(ObjAnim_ReadPlacementS16(&obj->anim, &(setup->countInputGameBit)), 0);
            state->remainingCount -= decrementAmount;
            if (state->remainingCount <= 0) {
                state->remainingCount = 0;
                mainSetBits(ObjAnim_ReadPlacementS16(&obj->anim, &(setup->doneGameBit)), 1);
                if (state->displayHud != 0) {
                    hudNumberSet(-1);
                }
                state->displayHud = 0;
            }
        }
    } else {
        if (mainGetBit(ObjAnim_ReadPlacementS16(&obj->anim, &(setup->countInputGameBit))) != 0) {
            state->displayHud = setup->displayHud;
            state->remainingCount = ObjAnim_ReadPlacementS16(&obj->anim, &(setup->initialCount));
        }
    }
}

void CntCounter_init(GameObject* obj) {
    CntCounterState* state = obj->extra;
    state->displayHud = 0;
    state->remainingCount = 0;
}

void CntCounter_release(void) {
}

void CntCounter_initialise(void) {
}

OBJECT_INIT_ADAPTER(gCNTcounterObjDescriptorInitAdapter, CntCounter_init, obj)
OBJECT_HIT_DETECT_ADAPTER(gCNTcounterObjDescriptorHitDetectAdapter, CntCounter_hitDetect)
OBJECT_RENDER_ADAPTER(gCNTcounterObjDescriptorRenderAdapter, CntCounter_render)
OBJECT_FREE_ADAPTER(gCNTcounterObjDescriptorFreeAdapter, CntCounter_free, obj)
OBJECT_TYPE_ID_ADAPTER(gCNTcounterObjDescriptorTypeIdAdapter, CntCounter_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gCNTcounterObjDescriptorExtraSizeAdapter, CntCounter_getExtraSize)

RESOURCE_ACQUIRE_ADAPTER(gCNTcounterObjDescriptorAcquire, CntCounter_initialise)

ObjectDescriptor gCNTcounterObjDescriptor = {
    {
        {
            0,
            0,
            0,
            OBJECT_DESCRIPTOR_FLAGS_10_SLOTS,
        },
        gCNTcounterObjDescriptorAcquire,
        CntCounter_release,
    },
    0,
    gCNTcounterObjDescriptorInitAdapter,
    CntCounter_update,
    gCNTcounterObjDescriptorHitDetectAdapter,
    gCNTcounterObjDescriptorRenderAdapter,
    gCNTcounterObjDescriptorFreeAdapter,
    gCNTcounterObjDescriptorTypeIdAdapter,
    gCNTcounterObjDescriptorExtraSizeAdapter,
};
