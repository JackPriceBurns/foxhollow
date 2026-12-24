/*
 * CCqueen (DLL 0x187) - Crystal Caves Queen.
 *
 * Completing the gas puzzle and approaching the Queen sets her proximity
 * latch. Another progression bit hides and disables her; otherwise she
 * advances her movement and eye animation.
 */
#include "dlls/objects/391_CCqueen.h"

#include "dlls/objects/390_CCgasventCo.h"
#include "game/objects/object.h"
#include "game/objects/object_setup.h"
#include "main/frame_timing.h"
#include "main/gamebit_ids.h"
#include "main/gamebits.h"
#include "main/object_render.h"
#include "main/vecmath_distance.h"
#include "sys/objects.h"
#include "main/objhits.h"
#include "main/objprint_character.h"
#include "main/dll/dll_002E_moveLib.h"

#define CC_QUEEN_PROXIMITY_LATCH_GAMEBIT     0x1C2
#define CC_QUEEN_PROXIMITY_DISTANCE_SQUARED  18225.0f
#define CC_QUEEN_RENDER_SCALE                1.0f
#define CC_QUEEN_MOVE_STEP_SCALE             0.005f
#define CC_QUEEN_MOVE_YAW_LIMIT_A            0x71C7
#define CC_QUEEN_MOVE_YAW_LIMIT_B            0x3555
#define CC_QUEEN_MOVE_POINT_COUNT            3
#define CC_QUEEN_MOVE_REATTACK_DELAY_BASE    0x258
#define CC_QUEEN_MOVE_REATTACK_DELAY_MINIMUM 0xF0
#define CC_QUEEN_MOVE_LIB_MODE_BITS          0x0A
#define CC_QUEEN_ROT_X_SHIFT                 8

typedef struct CCQueenPlacement {
    ObjPlacement base;
    u8 unknown18[2];
    u8 rotXByte;
    u8 unknown1B[0x20 - 0x1B];
} CCQueenPlacement;

STATIC_ASSERT(sizeof(CCQueenPlacement) == 0x20);
STATIC_ASSERT(offsetof(CCQueenPlacement, base) == 0x00);
STATIC_ASSERT(offsetof(CCQueenPlacement, unknown18) == 0x18);
STATIC_ASSERT(offsetof(CCQueenPlacement, rotXByte) == 0x1A);
STATIC_ASSERT(offsetof(CCQueenPlacement, unknown1B) == 0x1B);

typedef struct CCQueenState {
    MoveLibState moveLib;
    CharacterEyeAnimState eyeAnimState;
    u8 pad64C[0x8];
} CCQueenState;

STATIC_ASSERT(sizeof(CCQueenState) == 0x654);
STATIC_ASSERT(offsetof(CCQueenState, moveLib) == 0x000);
STATIC_ASSERT(offsetof(CCQueenState, eyeAnimState) == 0x624);

typedef struct CCQueenMoveTable {
    s16 entries[CC_QUEEN_MOVE_POINT_COUNT];
} CCQueenMoveTable;

STATIC_ASSERT(sizeof(CCQueenMoveTable) == 0x06);

static const CCQueenMoveTable sCCQueenMoveEventTable = {{0x1E, 0, 0}};
static const CCQueenMoveTable sCCQueenMoveTurnTable = {{0x19, 0x19, 0x19}};

int ccQueen_getExtraSize(void) {
    return sizeof(CCQueenState);
}

void ccQueen_render(GameObject* obj, int renderArg2, int renderArg3, int renderArg4, int renderArg5, s8 unusedVisible) {
    CCQueenState* state = obj->extra;

    objRenderModelAndHitVolumes(obj, renderArg2, renderArg3, renderArg4, renderArg5, CC_QUEEN_RENDER_SCALE);
    dll_2E_setTargetFromPathPoint(obj, &state->moveLib, 0);
}

void ccQueen_update(GameObject* obj) {
    CCQueenState* state;
    GameObject* player;

    state = obj->extra;
    if (mainGetBit(CC_QUEEN_PROXIMITY_LATCH_GAMEBIT) == 0 &&
        mainGetBit(GAMEBIT_CC_GasVentPuzzleComplete) != 0) {
        player = Obj_GetPlayerObject();
        if (vec3f_distanceSquared(&obj->anim.worldPosX, &player->anim.worldPosX) <
            CC_QUEEN_PROXIMITY_DISTANCE_SQUARED) {
            mainSetBits(CC_QUEEN_PROXIMITY_LATCH_GAMEBIT, 1);
        }
    }
    if (mainGetBit(GAMEBIT_ITEM_NWKey_Got2) != 0) {
        obj->anim.flags = (s16)(obj->anim.flags | OBJANIM_FLAG_HIDDEN);
        obj->objectFlags = (u16)(obj->objectFlags | OBJECT_OBJFLAG_UPDATE_DISABLED);
        ObjHits_DisableObject(obj);
    } else {
        ObjAnim_AdvanceCurrentMove(obj, CC_QUEEN_MOVE_STEP_SCALE, timeDelta, NULL);
        dll_2E_updateLookAt(obj, &state->moveLib);
        characterDoEyeAnims(obj, &state->eyeAnimState);
    }
}

void ccQueen_init(GameObject* obj, const CCQueenPlacement* placement) {
    CCQueenState* state;
    CCQueenMoveTable eventTable;
    CCQueenMoveTable turnTable;

    state = obj->extra;
    eventTable = sCCQueenMoveEventTable;
    turnTable = sCCQueenMoveTurnTable;
    obj->anim.rotX = (s16)(placement->rotXByte << CC_QUEEN_ROT_X_SHIFT);
    dll_2E_initState(obj, &state->moveLib, CC_QUEEN_MOVE_YAW_LIMIT_A, CC_QUEEN_MOVE_YAW_LIMIT_B,
                  CC_QUEEN_MOVE_POINT_COUNT);
    dll_2E_setReattackDelay(&state->moveLib, CC_QUEEN_MOVE_REATTACK_DELAY_BASE, CC_QUEEN_MOVE_REATTACK_DELAY_MINIMUM);
    dll_2E_setMoveTables(&state->moveLib, &turnTable, &eventTable, CC_QUEEN_MOVE_POINT_COUNT);
    state->moveLib.modeBits = (u8)(state->moveLib.modeBits | CC_QUEEN_MOVE_LIB_MODE_BITS);
}

OBJECT_INIT_ADAPTER(gCCQueenObjDescriptorInitAdapter, ccQueen_init, obj, placement)
OBJECT_EXTRA_SIZE_ADAPTER(gCCQueenObjDescriptorExtraSizeAdapter, ccQueen_getExtraSize)

ObjectDescriptor gCCQueenObjDescriptor = {
    .header =
        {
            .metadata = {0, 0, 0, OBJECT_DESCRIPTOR_FLAGS_10_SLOTS},
            .acquire = NULL,
            .release = NULL,
        },
    .init = gCCQueenObjDescriptorInitAdapter,
    .update = ccQueen_update,
    .render = ccQueen_render,
    .getExtraSize = gCCQueenObjDescriptorExtraSizeAdapter,
};
