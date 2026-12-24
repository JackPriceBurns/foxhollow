/*
 * DLL 0x102 - StayPoint.
 *
 * Offers a conditional stay command and tracks whether Tricky is holding
 * position within this object's engagement radius.
 */
#include "dlls/objects/258_StayPoint.h"
#include "dlls/objects/196_Tricky.h"
#include "main/gamebits.h"
#include "main/vecmath_distance.h"
#include "sys/objects/lifecycle.h"
#include "main/dll/dll_0000_gameui.h"
#include "main/objprint_render.h"

#define STAYPOINT_ENGAGE_RADIUS_SQ 1e+02f

#define STAYPOINT_GAMEBIT_NONE   -1
#define STAYPOINT_MENU_ITEM_NONE -1

#define STAYPOINT_PRIORITY_DEFAULT 0
#define STAYPOINT_PRIORITY_MENU    0x10

#define STAYPOINT_MODEL_VISIBLE_FLAG 0x01

void StayPoint_update(GameObject* obj) {
    StayPointPlacement* placement;
    GameObject* tricky;
    int isCurrentStayPoint;
    s16 activeGameBit;
    s16 requiredGameBit;

    placement = (StayPointPlacement*)obj->anim.placementData;
    tricky = getTrickyObject();
    obj->anim.resetHitboxFlags |= INTERACT_FLAG_DISABLED;
    if (tricky != NULL) {
        activeGameBit = ObjAnim_ReadPlacementS16(&obj->anim, &placement->activeGameBit);
        requiredGameBit = ObjAnim_ReadPlacementS16(&obj->anim, &placement->requiredGameBit);
        isCurrentStayPoint = (obj == trickyGetStayPoint(tricky));
        if (isCurrentStayPoint == 0 && activeGameBit != STAYPOINT_GAMEBIT_NONE) {
            mainSetBits(activeGameBit, 0);
        }
        if (requiredGameBit == STAYPOINT_GAMEBIT_NONE || mainGetBit(requiredGameBit) != 0) {
            if (isCurrentStayPoint != 0 &&
                vec3f_distanceSquared(&obj->anim.worldPosX, &tricky->anim.worldPosX) < STAYPOINT_ENGAGE_RADIUS_SQ) {
                if (activeGameBit != STAYPOINT_GAMEBIT_NONE) {
                    mainSetBits(activeGameBit, 1);
                }
                return;
            }
            if (cMenuGetSelectedItem() == STAYPOINT_MENU_ITEM_NONE) {
                obj->anim.modelInstance->hitVolumes[0].priority = STAYPOINT_PRIORITY_DEFAULT;
            } else {
                obj->anim.modelInstance->hitVolumes[0].priority = STAYPOINT_PRIORITY_MENU;
            }
            obj->anim.resetHitboxFlags &= ~INTERACT_FLAG_DISABLED;
            if (((obj->anim.modelInstance->flags & STAYPOINT_MODEL_VISIBLE_FLAG) != 0) &&
                obj->anim.hitVolumeTransforms != NULL) {
                objUpdateHitVolumeTransforms(obj);
            }
            if ((obj->anim.resetHitboxFlags & INTERACT_FLAG_IN_RANGE) != 0) {
                TRICKY_INTERFACE(tricky)->sideCommandEnable(tricky, obj, TRICKY_COMMAND_KIND_PRIORITY,
                                                           TRICKY_COMMAND_TYPE_STAY);
            }
        }
    }
}

void StayPoint_init(GameObject* obj) {
    u32 flags;

    flags = obj->objectFlags;
    flags |= OBJECT_OBJFLAG_HIDDEN;
    obj->objectFlags = flags;
}

OBJECT_INIT_ADAPTER(gStayPointObjDescriptorInitAdapter, StayPoint_init, obj)

ObjectDescriptor gStayPointObjDescriptor = {
    {
        {
            0,
            0,
            0,
            OBJECT_DESCRIPTOR_FLAGS_10_SLOTS,
        },
        0,
        0,
    },
    0,
    gStayPointObjDescriptorInitAdapter,
    StayPoint_update,
    0,
    0,
    0,
    0,
    0,
};
