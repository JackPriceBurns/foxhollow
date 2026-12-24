/*
 * MMSH_Scales (DLL 0x18D) advances object-trigger sequences and spawns the
 * scalessword child used by the Moon Mountain Pass sequence.
 */
#include "dlls/objects/397_MMSH_Scales.h"

#include "dlls/objects/298_CFCrate.h"
#include "game/objects/object.h"
#include "game/objects/object_setup.h"
#include "main/dll/dll_0004_dummy04.h"
#include "main/obj_list.h"
#include "main/object_render.h"
#include "sys/objects.h"
#include "sys/objects/lifecycle.h"

#include "main/frame_timing.h"
#include "main/objseq.h"
#define MMSH_SCALES_OBJECT_TYPE_ID          0xB
#define MMSH_SCALES_CLASS_ID                0x10
#define MMSH_SCALES_CHILD_SETUP_FLAGS       5
#define MMSH_SCALES_CHILD_COLOR_RED         0x20
#define MMSH_SCALES_CHILD_COLOR_GREEN       0x04
#define MMSH_SCALES_CHILD_COLOR_ALPHA       0xFF
#define MMSH_SCALES_CHILD_SCALE             2.0f
#define MMSH_SCALES_RENDER_SCALE            1.0f
#define MMSH_SCALES_SEQUENCE_PENDING        -2
#define MMSH_SCALES_SEQUENCE_NONE           -1
#define MMSH_SCALES_SEQUENCE_FLAGS          -1
#define MMSH_SCALES_CURVE_NONE              -1
#define MMSH_SCALES_ANIM_DATA_NONE          -1
#define MMSH_SCALES_DEFAULT_ANIM_DATA_INDEX 1
#define MMSH_SCALES_NO_MAP_LAYER            -1
#define MMSH_SCALES_NO_OBJECT_INDEX         -1

typedef struct MMSHScalesPlacement {
    ObjPlacement base;
    s16 animDataIndex;
    s16 sequenceGameBit;
    u8 unknown1C[0x24 - 0x1C];
    u8 positionDamping;
} MMSHScalesPlacement;

typedef struct MMSHScalesState {
    ObjSeqState sequence;
    u8 unknown138[0x140 - 0x138];
} MMSHScalesState;

typedef struct MMSHScalesChildSetup {
    ObjPlacement base;
    u8 unknown18[0x24 - 0x18];
} MMSHScalesChildSetup;

STATIC_ASSERT(offsetof(MMSHScalesPlacement, base) == 0x00);
STATIC_ASSERT(offsetof(MMSHScalesPlacement, animDataIndex) == 0x18);
STATIC_ASSERT(offsetof(MMSHScalesPlacement, sequenceGameBit) == 0x1A);
STATIC_ASSERT(offsetof(MMSHScalesPlacement, unknown1C) == 0x1C);
STATIC_ASSERT(offsetof(MMSHScalesPlacement, positionDamping) == 0x24);

STATIC_ASSERT(sizeof(MMSHScalesState) == 0x140);
STATIC_ASSERT(offsetof(MMSHScalesState, sequence) == 0x000);
STATIC_ASSERT(offsetof(MMSHScalesState, unknown138) == 0x138);

STATIC_ASSERT(sizeof(MMSHScalesChildSetup) == 0x24);
STATIC_ASSERT(offsetof(MMSHScalesChildSetup, base) == 0x00);
STATIC_ASSERT(offsetof(MMSHScalesChildSetup, unknown18) == 0x18);

int mmshScales_getExtraSize(void) {
    return sizeof(MMSHScalesState);
}

int mmshScales_getObjectTypeId(void) {
    return MMSH_SCALES_OBJECT_TYPE_ID;
}

void mmshScales_free(GameObject* obj, int keepChild) {
    GameObject* child;

    (*gObjectTriggerInterface)->freeState(obj->extra);
    gTitleMenuControlInterfaceCopy->vtable->func05(obj, 0xffff, 0, 0, 0);
    child = obj->childObjs[0];
    if (child != NULL && keepChild == 0) {
        Obj_FreeObject(child);
    }
}

void mmshScales_render(GameObject* obj, int renderArg2, int renderArg3, int renderArg4, int renderArg5, s8 visible) {
    s32 isVisible = visible;

    if (isVisible != 0) {
        objRenderModelAndHitVolumes(obj, renderArg2, renderArg3, renderArg4, renderArg5, MMSH_SCALES_RENDER_SCALE);
    }
}

void mmshScales_hitDetect(void) {
}

void mmshScales_update(GameObject* obj) {
    int slot;
    GameObject** objects;
    GameObject* otherObj;
    GameObject* sequenceOwner;
    int groupSlot;
    int siblingCount;
    int objectIndex;
    int objectCount;

    if ((obj->anim.placementData != NULL) &&
        (ObjAnim_ReadPlacementS16(&obj->anim, &((MMSHScalesPlacement*)obj->anim.placementData)->animDataIndex) !=
         MMSH_SCALES_ANIM_DATA_NONE)) {
        objectIndex = (*gObjectTriggerInterface)->update((u8*)obj, (f32)(u32)framesThisStepUnclamped);
        if (objectIndex != 0 && obj->seqIndex == MMSH_SCALES_SEQUENCE_PENDING) {
            slot = ((MMSHScalesState*)obj->extra)->sequence.slot;
            sequenceOwner = NULL;
            objects = ObjList_GetObjects(&objectIndex, &objectCount);
            siblingCount = 0;
            for (objectIndex = 0, groupSlot = (int)(s8)slot; objectIndex < objectCount; objectIndex++) {
                otherObj = *objects;
                if (otherObj->seqIndex == slot) {
                    sequenceOwner = otherObj;
                }
                if ((otherObj->seqIndex == MMSH_SCALES_SEQUENCE_PENDING &&
                     otherObj->anim.classId == MMSH_SCALES_CLASS_ID) &&
                    groupSlot == ((MMSHScalesState*)otherObj->extra)->sequence.slot) {
                    siblingCount++;
                }
                objects++;
            }
            if ((siblingCount <= 1 && sequenceOwner != NULL) && sequenceOwner->seqIndex != MMSH_SCALES_SEQUENCE_NONE) {
                sequenceOwner->seqIndex = MMSH_SCALES_SEQUENCE_NONE;
                (*gObjectTriggerInterface)->endSequence(groupSlot);
            }
            obj->seqIndex = MMSH_SCALES_SEQUENCE_NONE;
            Obj_FreeObject(obj);
        }
    }
}

void mmshScales_init(GameObject* obj, const MMSHScalesPlacement* placement) {
    MMSHScalesState* state = obj->extra;
    MMSHScalesChildSetup* childSetup;
    intptr_t cachedAnimDataIndexPlusOne;
    u8 canSetupObject;
    s16 animDataIndex;

    state->sequence.gameBit = ObjAnim_ReadPlacementS16(&obj->anim, &placement->sequenceGameBit);
    state->sequence.flags = MMSH_SCALES_SEQUENCE_FLAGS;
    state->sequence.posOffsetDecay = 1.0f / (1.0f + (f32)(u32)placement->positionDamping);
    state->sequence.curveId = MMSH_SCALES_CURVE_NONE;
    animDataIndex = ObjAnim_ReadPlacementS16(&obj->anim, &placement->animDataIndex);
    cachedAnimDataIndexPlusOne = obj->userData1;
    if (cachedAnimDataIndexPlusOne == 0 && animDataIndex != MMSH_SCALES_DEFAULT_ANIM_DATA_INDEX) {
        (*gObjectTriggerInterface)->loadAnimData((u8*)state, (u8*)placement, &obj->anim);
        obj->userData1 = animDataIndex + 1;
    } else if (cachedAnimDataIndexPlusOne != 0 && animDataIndex != cachedAnimDataIndexPlusOne - 1) {
        (*gObjectTriggerInterface)->freeState((u8*)state);
        if (animDataIndex != MMSH_SCALES_ANIM_DATA_NONE) {
            (*gObjectTriggerInterface)->loadAnimData((u8*)state, (u8*)placement, &obj->anim);
        }
        obj->userData1 = animDataIndex + 1;
    }
    canSetupObject = Obj_CanSetupObject();
    if (canSetupObject == 0) {
        return;
    }
    childSetup =
        (MMSHScalesChildSetup*)Obj_AllocObjectSetup(sizeof(MMSHScalesChildSetup), CFCRATE_OBJ_SCALESSWORD);
    childSetup->base.posX = obj->anim.localPosX;
    childSetup->base.posY = obj->anim.localPosY;
    childSetup->base.posZ = obj->anim.localPosZ;
    childSetup->base.color[0] = MMSH_SCALES_CHILD_COLOR_RED;
    childSetup->base.color[1] = MMSH_SCALES_CHILD_COLOR_GREEN;
    childSetup->base.color[3] = MMSH_SCALES_CHILD_COLOR_ALPHA;
    obj->childObjs[0] = objSetupObject(&childSetup->base, MMSH_SCALES_CHILD_SETUP_FLAGS, MMSH_SCALES_NO_MAP_LAYER,
                                        MMSH_SCALES_NO_OBJECT_INDEX, NULL);
    ((GameObject*)obj->childObjs[0])->anim.rootMotionScale *= MMSH_SCALES_CHILD_SCALE;
}

void mmshScales_release(void) {
}

void mmshScales_initialise(void) {
}

OBJECT_INIT_ADAPTER(gMMSHScalesObjDescriptorInitAdapter, mmshScales_init, obj, placement)
OBJECT_HIT_DETECT_ADAPTER(gMMSHScalesObjDescriptorHitDetectAdapter, mmshScales_hitDetect)
OBJECT_TYPE_ID_ADAPTER(gMMSHScalesObjDescriptorTypeIdAdapter, mmshScales_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gMMSHScalesObjDescriptorExtraSizeAdapter, mmshScales_getExtraSize)

RESOURCE_ACQUIRE_ADAPTER(gMMSHScalesObjDescriptorAcquire, mmshScales_initialise)

ObjectDescriptor gMMSHScalesObjDescriptor = {
    .header =
        {
            .metadata = {0, 0, 0, OBJECT_DESCRIPTOR_FLAGS_10_SLOTS},
            .acquire = gMMSHScalesObjDescriptorAcquire,
            .release = mmshScales_release,
        },
    .init = gMMSHScalesObjDescriptorInitAdapter,
    .update = mmshScales_update,
    .hitDetect = gMMSHScalesObjDescriptorHitDetectAdapter,
    .render = mmshScales_render,
    .free = mmshScales_free,
    .getObjectTypeId = gMMSHScalesObjDescriptorTypeIdAdapter,
    .getExtraSize = gMMSHScalesObjDescriptorExtraSizeAdapter,
};
