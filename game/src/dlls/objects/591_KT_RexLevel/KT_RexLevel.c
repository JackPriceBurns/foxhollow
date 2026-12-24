/*
 * KT_RexLevel (DLL 0x24F) - level controller object for the SharpClaw
 * T-rex (Galdon) arena in the DarkIce Mines / Krazoa region.
 *
 * On init it forces the level's sky/cloud/lighting setup, primes the
 * path-selection game bits and arms its active-level bit; on the first
 * update tick it kicks off the environment fx and weather, then each
 * tick mirrors a status game bit into a shared global. The path game
 * bits (0x54a/0x54e/0x552/0x556, selected via 0x55a/0x55b) gate which
 * branch of the arena is open. The remaining bit literals are cross-TU
 * game bits without established names.
 *
 * The 4-byte extra block holds a single f32 scratch value seeded at init.
 */
#include "main/lightmap_render_control.h"
#include "main/render_envfx.h"
#include "main/gamebits.h"
#include "main/object_render.h"
#include "dlls/object_descriptor.h"
#include "main/sky.h"
#include "main/gamebit_ids.h"

int gKTRexPhaseCounter;

#define KTREXLEVEL_ENVFX_A 0x18f
#define KTREXLEVEL_ENVFX_B 0x18e
#define KTREXLEVEL_ENVFX_C 0x190

int KT_RexLevel_getExtraSize(void) {
    return 0x4;
}

int KT_RexLevel_getObjectTypeId(void) {
    return 0x0;
}

void KT_RexLevel_free(void) {
    mainSetBits(GAMEBIT_SETPIECE_ACTIVE, 0);
    mainSetBits(GAMEBIT_MusicLatch0CD1, 0);
    mainSetBits(GAMEBIT_MusicLatch0CCD, 0);
    mainSetBits(GAMEBIT_MusicLatch0CCF, 0);
    mainSetBits(GAMEBIT_WC_MusicLatch0CD0, 0);
    mainSetBits(GAMEBIT_WC_TempleBridgeActive, 0);
    mainSetBits(GAMEBIT_SHRINE_MUSIC_LOCK, 0);
}

void KT_RexLevel_render(void* obj, u32 p2, u32 p3, u32 p4, u32 p5, char visible) {
    if (visible == 0) {
        return;
    }

    objRenderModelAndHitVolumes(obj, p2, p3, p4, p5, 1.0f);
}

void KT_RexLevel_hitDetect(void) {
}

void ktrexlevel_clearPathGameBits(void) {
    mainSetBits(GAMEBIT_DR_KTrexBranchState0, 0);
    mainSetBits(GAMEBIT_DR_KTrexBranchState1, 0);
    mainSetBits(GAMEBIT_DR_KTrexBranchState2, 0);
    mainSetBits(GAMEBIT_DR_KTrexBranchState3, 0);
}

void ktrexlevel_updatePathGameBits(void) {
    if (mainGetBit(GAMEBIT_DR_KTrexPathA) != 0) {
        mainSetBits(GAMEBIT_DR_KTrexBranchState0, 2);
        mainSetBits(GAMEBIT_DR_KTrexBranchState1, 2);
        mainSetBits(GAMEBIT_DR_KTrexBranchState2, 1);
        mainSetBits(GAMEBIT_DR_KTrexBranchState3, 1);
    } else if (mainGetBit(GAMEBIT_DR_KTrexPathB) != 0) {
        mainSetBits(GAMEBIT_DR_KTrexBranchState0, 1);
        mainSetBits(GAMEBIT_DR_KTrexBranchState1, 1);
        mainSetBits(GAMEBIT_DR_KTrexBranchState2, 2);
        mainSetBits(GAMEBIT_DR_KTrexBranchState3, 2);
    }
}

void KT_RexLevel_update(GameObject* obj) {
    if (obj->userData1 == 0) {
        skySetSlotFlag80(7, 1);
        getEnvfxAct(obj, obj, KTREXLEVEL_ENVFX_A, 0);
        getEnvfxAct(obj, obj, KTREXLEVEL_ENVFX_B, 0);
        getEnvfxAct(obj, obj, KTREXLEVEL_ENVFX_C, 0);
        skySetLightIndex(1, 0.0f);
        mainSetBits(GAMEBIT_DR_KTrexArenaEnvReady, 1);
        obj->userData1 = 1;
    }
    gKTRexPhaseCounter = mainGetBit(GAMEBIT_DR_KTrexPhaseCounter);
}

void KT_RexLevel_init(GameObject* obj) {
    char* extra = obj->extra;
    setDrawCloudsAndLights(0);
    mainSetBits(GAMEBIT_DR_KTrexPhaseCounter, 0);
    mainSetBits(GAMEBIT_DR_KTrexArenaEntered, 1);
    mainSetBits(GAMEBIT_DR_KTrexLane0Enabled, 1);
    mainSetBits(GAMEBIT_DR_KTrexLane3Enabled, 1);
    *(f32*)extra = 6e+02f;
    mainSetBits(GAMEBIT_DR_KTrexPathA, 1);
    mainSetBits(GAMEBIT_DR_KTrexBranchState0, 2);
    mainSetBits(GAMEBIT_DR_KTrexBranchState1, 2);
    mainSetBits(GAMEBIT_DR_KTrexBranchState2, 1);
    mainSetBits(GAMEBIT_DR_KTrexBranchState3, 1);
    obj->userData1 = 0;
    mainSetBits(GAMEBIT_SETPIECE_ACTIVE, 1);
}

void KT_RexLevel_release(void) {
}

void KT_RexLevel_initialise(void) {
}

OBJECT_INIT_ADAPTER(gKtRexLevelObjDescriptorInitAdapter, KT_RexLevel_init, obj)
OBJECT_HIT_DETECT_ADAPTER(gKtRexLevelObjDescriptorHitDetectAdapter, KT_RexLevel_hitDetect)
OBJECT_RENDER_ADAPTER(gKtRexLevelObjDescriptorRenderAdapter, KT_RexLevel_render, obj, arg2, arg3, arg4, arg5, visible)
OBJECT_FREE_ADAPTER(gKtRexLevelObjDescriptorFreeAdapter, KT_RexLevel_free)
OBJECT_TYPE_ID_ADAPTER(gKtRexLevelObjDescriptorTypeIdAdapter, KT_RexLevel_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gKtRexLevelObjDescriptorExtraSizeAdapter, KT_RexLevel_getExtraSize)

RESOURCE_ACQUIRE_ADAPTER(gKtRexLevelObjDescriptorAcquire, KT_RexLevel_initialise)

ObjectDescriptor gKtRexLevelObjDescriptor = {
    {
        {
            0,
            0,
            0,
            OBJECT_DESCRIPTOR_FLAGS_10_SLOTS,
        },
        gKtRexLevelObjDescriptorAcquire,
        KT_RexLevel_release,
    },
    0,
    gKtRexLevelObjDescriptorInitAdapter,
    KT_RexLevel_update,
    gKtRexLevelObjDescriptorHitDetectAdapter,
    gKtRexLevelObjDescriptorRenderAdapter,
    gKtRexLevelObjDescriptorFreeAdapter,
    gKtRexLevelObjDescriptorTypeIdAdapter,
    gKtRexLevelObjDescriptorExtraSizeAdapter,
};
