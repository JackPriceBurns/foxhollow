#include "dolphin/mtx/vec.h"
#include "main/camera.h"
#include "main/dll/WM/dll_0215_wmnewcrystal.h"
#include "main/dll/partfx_interface.h"
#include "main/gamebits.h"
#include "main/gamebit_ids.h"
#include "main/mapEventTypes.h"
#include "main/obj_path.h"
#include "main/objfx.h"
#include "main/object_render.h"
#include "main/objseq.h"

typedef enum WmNewCrystalEvent {
    WMNEWCRYSTAL_EVENT_DETONATE = 1,
    WMNEWCRYSTAL_EVENT_STOP_GREEN_BURSTS = 2
} WmNewCrystalEvent;

typedef enum WmNewCrystalObjectId {
    WMNEWCRYSTAL_OBJECT_BLUE = 0x783,
    WMNEWCRYSTAL_OBJECT_GREEN = 0x784
} WmNewCrystalObjectId;

typedef enum WmNewCrystalParticleId {
    WMNEWCRYSTAL_PARTICLE_ID = 0x7ed
} WmNewCrystalParticleId;

typedef struct WmNewCrystalState {
    s16 fxState[0x1A];
    s16 secondaryFxState[0x1A];
    u8 greenBurstsActive;
    u8 pad69[3];
} WmNewCrystalState;

STATIC_ASSERT(offsetof(WmNewCrystalState, secondaryFxState) == 0x34);
STATIC_ASSERT(offsetof(WmNewCrystalState, greenBurstsActive) == 0x68);
STATIC_ASSERT(sizeof(WmNewCrystalState) == 0x6C);

int WM_newcrystal_SeqFn(GameObject* obj, int unused, ObjSeqState* animUpdate) {
    WmNewCrystalState* state;
    PartFxSpawnParams params;
    Vec cameraDelta;

    state = obj->extra;
    for (s32 eventIndex = 0; eventIndex < animUpdate->eventCount; eventIndex++) {
        switch (animUpdate->eventIds[eventIndex]) {
        case WMNEWCRYSTAL_EVENT_DETONATE:
            PSVECSubtract((Vec*)&Camera_GetCurrent()->x, &obj->anim.localPos, &cameraDelta);
            PSVECNormalize(&cameraDelta, &cameraDelta);
            PSVECScale(&cameraDelta, &cameraDelta, 100.0f);
            PSVECAdd(&obj->anim.localPos, &cameraDelta, &obj->anim.localPos);
            obj->anim.worldPosX = obj->anim.localPosX;
            obj->anim.worldPosY = obj->anim.localPosY;
            obj->anim.worldPosZ = obj->anim.localPosZ;
            spawnExplosion(obj, 100.0f, 1, 1, 0, 0, 0, 0, 0);
            obj->anim.flags |= OBJANIM_FLAG_HIDDEN;
            if (obj->anim.romDefNo == WMNEWCRYSTAL_OBJECT_BLUE) {
                mainSetBits(GAMEBIT_WM_KrystalCrystalized, 0);
            }
            break;
        case WMNEWCRYSTAL_EVENT_STOP_GREEN_BURSTS:
            state->greenBurstsActive = 0;
            break;
        }
    }

    if (mainGetBit(GAMEBIT_WM_KrystalCrystalized) == 0) {
        return 0;
    }

    if (obj->anim.romDefNo == WMNEWCRYSTAL_OBJECT_BLUE) {
        if (mainGetBit(GAMEBIT_WM_NewCrystalAmbientFx) == 0) {
            (*gPartfxInterface)->spawnEffect(obj, WMNEWCRYSTAL_PARTICLE_ID, NULL, 2, -1, NULL);
            (*gPartfxInterface)->spawnEffect(obj, WMNEWCRYSTAL_PARTICLE_ID, &params, 2, -1, NULL);
        }
        objfx_spawnCrystalOrbitEffects(obj, state->fxState, 640.0f, 36.0f, -60.0f, 5.0f, 100.0f, 1);
        objfx_spawnCrystalOrbitEffects(obj, state->secondaryFxState, 640.0f, 36.0f, 60.0f, 5.0f, 0.0f, 1);
    } else if (obj->anim.romDefNo == WMNEWCRYSTAL_OBJECT_GREEN && state->greenBurstsActive != 0) {
        ObjPath_GetPointLocalPosition(obj, 0, &params.x, &params.y, &params.z);
        params.x *= obj->anim.rootMotionScale;
        params.y *= obj->anim.rootMotionScale;
        params.z *= obj->anim.rootMotionScale;
        params.effectParam = 1;
        objfx_spawnDirectionalBurst(obj, 5, 2.0f, 1, 1, 10, 4.0f, &params, 0);

        ObjPath_GetPointLocalPosition(obj, 1, &params.x, &params.y, &params.z);
        params.x *= obj->anim.rootMotionScale;
        params.y *= obj->anim.rootMotionScale;
        params.z *= obj->anim.rootMotionScale;
        params.effectParam = 0;
        objfx_spawnDirectionalBurst(obj, 5, 2.0f, 1, 1, 10, 4.0f, &params, 0);
    }
    return 0;
}

int WM_newcrystal_getExtraSize(void) {
    return sizeof(WmNewCrystalState);
}

int WM_newcrystal_getObjectTypeId(void) {
    return 0x0;
}

void WM_newcrystal_free(void) {
}

void WM_newcrystal_render(GameObject* obj, int p2, int p3, int p4, int p5, s8 visible) {
    objRenderModelAndHitVolumes(obj, p2, p3, p4, p5, 1.0f);
}

void WM_newcrystal_hitDetect(void) {
}

void WM_newcrystal_update(void) {
}

void WM_newcrystal_init(GameObject* obj, ObjPlacement* unused) {
    WmNewCrystalState* state = obj->extra;
    obj->animEventCallback = WM_newcrystal_SeqFn;
    if ((*gMapEventInterface)->getMapAct(obj->anim.mapEventSlot) > 1) {
        mainSetBits(GAMEBIT_WM_KrystalCrystalized, 1);
        state->greenBurstsActive = 1;
    }
}

void WM_newcrystal_release(void) {
}

void WM_newcrystal_initialise(void) {
}

OBJECT_INIT_ADAPTER(gWM_newcrystalObjDescriptorInitAdapter, WM_newcrystal_init, obj, placement)
OBJECT_UPDATE_ADAPTER(gWM_newcrystalObjDescriptorUpdateAdapter, WM_newcrystal_update)
OBJECT_HIT_DETECT_ADAPTER(gWM_newcrystalObjDescriptorHitDetectAdapter, WM_newcrystal_hitDetect)
OBJECT_FREE_ADAPTER(gWM_newcrystalObjDescriptorFreeAdapter, WM_newcrystal_free)
OBJECT_TYPE_ID_ADAPTER(gWM_newcrystalObjDescriptorTypeIdAdapter, WM_newcrystal_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gWM_newcrystalObjDescriptorExtraSizeAdapter, WM_newcrystal_getExtraSize)

RESOURCE_ACQUIRE_ADAPTER(gWM_newcrystalObjDescriptorAcquire, WM_newcrystal_initialise)

ObjectDescriptor gWM_newcrystalObjDescriptor = {
    {
        {
            0,
            0,
            0,
            OBJECT_DESCRIPTOR_FLAGS_10_SLOTS,
        },
        gWM_newcrystalObjDescriptorAcquire,
        WM_newcrystal_release,
    },
    0,
    gWM_newcrystalObjDescriptorInitAdapter,
    gWM_newcrystalObjDescriptorUpdateAdapter,
    gWM_newcrystalObjDescriptorHitDetectAdapter,
    WM_newcrystal_render,
    gWM_newcrystalObjDescriptorFreeAdapter,
    gWM_newcrystalObjDescriptorTypeIdAdapter,
    gWM_newcrystalObjDescriptorExtraSizeAdapter,
};
