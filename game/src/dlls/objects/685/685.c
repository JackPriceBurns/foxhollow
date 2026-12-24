/*
 * DLL 685 - a decorative wobbling/swaying object whose
 * animation move is driven by a pair of shared, free-running phase
 * accumulators. The first non-disabled instance to update becomes the
 * global phase driver
 * and advances both phases by timeDelta each frame, wrapping each at
 * 1.0f; every softbody then samples one of the two phases to
 * pick its current animation move. Which phase is used depends on the
 * object's romDefNo: moves in [0x6AF,0x6B2) use the first phase, all
 * others use the second.
 *
 * init applies the placement's packed 1/256-turn rotations and optional
 * scale (also scaling the hit sphere); the object has no per-instance
 * extra state (getExtraSize returns 0).
 */
#include "main/dll/dll_02AD_softbody.h"
#include "main/frame_timing.h"
#include "main/object_render.h"
#include "main/objhits.h"

typedef enum SoftBodyObjectId {
    SOFT_BODY_SLOW_PHASE_OBJECT_A = 0x6AF,
    SOFT_BODY_SLOW_PHASE_OBJECT_B,
    SOFT_BODY_SLOW_PHASE_OBJECT_C
} SoftBodyObjectId;

static f32 gSoftBodySlowPhase;
static f32 gSoftBodyFastPhase;
static GameObject* gSoftBodyPhaseDriver;

int SoftBody_getExtraSize(void)
{
    return 0;
}

int SoftBody_getObjectTypeId(void)
{
    return 0;
}

void SoftBody_free(GameObject* obj)
{
    if (obj == gSoftBodyPhaseDriver)
    {
        gSoftBodyPhaseDriver = NULL;
    }
}

void SoftBody_render(GameObject* obj, int p2, int p3, int p4, int p5, s8 visible)
{
    if (visible != 0)
    {
        objRenderModelAndHitVolumes(obj, p2, p3, p4, p5, 1.0f);
    }
}

void SoftBody_hitDetect(void)
{
}

void SoftBody_update(GameObject* obj)
{
    const SoftBodyPlacement* placement = obj->anim.placementData;

    if (gSoftBodyPhaseDriver == NULL && placement->phaseDriverDisabled == 0)
    {
        gSoftBodyPhaseDriver = obj;
    }

    if (obj == gSoftBodyPhaseDriver)
    {
        gSoftBodySlowPhase = 0.001f * timeDelta + gSoftBodySlowPhase;
        while (gSoftBodySlowPhase > 1.0f)
        {
            gSoftBodySlowPhase -= 1.0f;
        }
        gSoftBodyFastPhase = 0.005f * timeDelta + gSoftBodyFastPhase;
        while (gSoftBodyFastPhase > 1.0f)
        {
            gSoftBodyFastPhase -= 1.0f;
        }
    }

    switch (obj->anim.romDefNo)
    {
    case SOFT_BODY_SLOW_PHASE_OBJECT_A:
    case SOFT_BODY_SLOW_PHASE_OBJECT_B:
    case SOFT_BODY_SLOW_PHASE_OBJECT_C:
        ObjAnim_SetCurrentMove(obj, 0, gSoftBodySlowPhase, 0);
        break;
    default:
        ObjAnim_SetCurrentMove(obj, 0, gSoftBodyFastPhase, 0);
        break;
    }
}

void SoftBody_init(GameObject* obj, const SoftBodyPlacement* placement)
{
    obj->anim.rotZ = (s16)((u32)placement->rotationZByte * 256);
    obj->anim.rotY = (s16)((u32)placement->rotationYByte * 256);
    obj->anim.rotX = (s16)((u32)placement->rotationXByte * 256);
    if (placement->scaleByte != 0)
    {
        obj->anim.rootMotionScale = (f32)(u32)placement->scaleByte / 255.0f;
        if (obj->anim.rootMotionScale == 0.0f)
        {
            obj->anim.rootMotionScale = 1.0f;
        }
        obj->anim.rootMotionScale *= obj->anim.modelInstance->rootMotionScaleBase;
    }
    obj->objectFlags |= OBJECT_OBJFLAG_HITDETECT_DISABLED;
    ObjAnim_SetCurrentMove(obj, 0, 0.0f, 0);
    if (obj->anim.hitReactState != NULL)
    {
        ObjHitsPriorityState* hitState = (ObjHitsPriorityState*)obj->anim.hitReactState;

        ObjHitbox_SetSphereRadius(&obj->anim, (s16)((f32)hitState->primaryRadius * obj->anim.rootMotionScale));
    }
}

void SoftBody_release(void)
{
}

void SoftBody_initialise(void)
{
    gSoftBodyPhaseDriver = NULL;
    gSoftBodySlowPhase = 0.0f;
    gSoftBodyFastPhase = 0.0f;
}

OBJECT_INIT_ADAPTER(gSoftBodyObjDescriptorInitAdapter, SoftBody_init, obj, placement)
OBJECT_HIT_DETECT_ADAPTER(gSoftBodyObjDescriptorHitDetectAdapter, SoftBody_hitDetect)
OBJECT_FREE_ADAPTER(gSoftBodyObjDescriptorFreeAdapter, SoftBody_free, obj)
OBJECT_TYPE_ID_ADAPTER(gSoftBodyObjDescriptorTypeIdAdapter, SoftBody_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gSoftBodyObjDescriptorExtraSizeAdapter, SoftBody_getExtraSize)

RESOURCE_ACQUIRE_ADAPTER(gSoftBodyObjDescriptorAcquire, SoftBody_initialise)

ObjectDescriptor gSoftBodyObjDescriptor = {
    {
        {
            0,
            0,
            0,
            OBJECT_DESCRIPTOR_FLAGS_10_SLOTS,
        },
        gSoftBodyObjDescriptorAcquire,
        SoftBody_release,
    },
    0,
    gSoftBodyObjDescriptorInitAdapter,
    SoftBody_update,
    gSoftBodyObjDescriptorHitDetectAdapter,
    SoftBody_render,
    gSoftBodyObjDescriptorFreeAdapter,
    gSoftBodyObjDescriptorTypeIdAdapter,
    gSoftBodyObjDescriptorExtraSizeAdapter,
};
