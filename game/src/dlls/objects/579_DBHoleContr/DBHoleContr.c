/* DBHoleContr (DLL 0x243) */
#include "dlls/objects/575_DB_egg.h"
#include "main/obj_message.h"
#include "main/object_render.h"
#include "main/object_update_list.h"
#include "main/objtype.h"
#include "string.h"
#include "sys/objects/lifecycle.h"
#include "main/dll/dbholecontrol1state_struct.h"
#include "main/objseq.h"
#include "main/gamebit_ids.h"
#include "main/gamebits.h"
#include "sys/objects.h"
#include "main/dll/dll_0243_dbholecontrol1.h"
#include "main/dll/baddie_state.h"
#include "main/lightmap.h"

STATIC_ASSERT(sizeof(DbHoleControl1State) == 0xC);

#define DBHOLECONTROL1_CHILD_OBJ        1337
#define DBHOLECONTROL1_CHILD_SETUP_SIZE 56

int lbl_803DDCE0;

int dbholecontrol1_SeqFn(GameObject* obj, int unused, ObjSeqState* animUpdate) {
    GroundBaddiePlacement* childPlacement;
    void* res;
    GameObject** objs;
    int count;
    DbHoleControl1Placement* data = (DbHoleControl1Placement*)obj->anim.placementData;
    int i;

    for (i = 0; i < animUpdate->eventCount; i++) {
        switch (animUpdate->eventIds[i]) {
        case 1:
            if (mainGetBit((s32)data->triggerSequenceId + 2601) != 0) {
                continue;
            }
            if ((u8)Obj_CanSetupObject() == 0) {
                continue;
            }
            res = mapRomListFindItem(0x4658A, 0, 0, 0, 0);
            if (res == NULL) {
                continue;
            }
            childPlacement =
                (GroundBaddiePlacement*)Obj_AllocObjectSetup(DBHOLECONTROL1_CHILD_SETUP_SIZE, DBHOLECONTROL1_CHILD_OBJ);
            memcpy(childPlacement, res, DBHOLECONTROL1_CHILD_SETUP_SIZE);
            childPlacement->gameBitA = fhReadBES16(&childPlacement->gameBitA);
            childPlacement->gameBitC = fhReadBES16(&childPlacement->gameBitC);
            childPlacement->gameBitD = fhReadBES16(&childPlacement->gameBitD);
            childPlacement->soundIdB = fhReadBES16(&childPlacement->soundIdB);
            childPlacement->soundIdA = fhReadBES16(&childPlacement->soundIdA);
            childPlacement->triggerId = fhReadBES16(&childPlacement->triggerId);
            childPlacement->unk24 = fhReadBES16(&childPlacement->unk24);
            childPlacement->respawnDelay = fhReadBES16(&childPlacement->respawnDelay);
            childPlacement->gameBitB = fhReadBES16(&childPlacement->gameBitB);
            childPlacement->base.posX = obj->anim.localPosX;
            childPlacement->base.posY = obj->anim.localPosY;
            childPlacement->base.posZ = obj->anim.localPosZ;
            childPlacement->base.ident = -1;
            childPlacement->gameBitC = GAMEBIT_Always1;
            loadObjectAtObject(obj, &childPlacement->base);
            break;
        }
    }

    if (mainGetBit(ObjAnim_ReadPlacementS16(&obj->anim, &data->hideGameBit)) != 0 || lbl_803DDCE0 != 0) {
        objs = objGetAllOfType(DBEGG_OBJGROUP, &count);
        ObjMsg_SendToObjects(0, 3, obj, 17, 0);
        while (count-- != 0) {
            objFreeObjectType(*objs++, DBEGG_OBJGROUP);
        }
        return 4;
    }
    return 0;
}

int dbholecontrol1_getExtraSize(void) {
    return sizeof(DbHoleControl1State);
}
int dbholecontrol1_getObjectTypeId(void) {
    return 0x0;
}

void dbholecontrol1_free(GameObject* obj) {
    objFreeObjectType(obj, DBHOLE_CONTROL1_OBJECT_GROUP);
}

void dbholecontrol1_render(GameObject* obj, int p2, int p3, int p4, int p5, s8 visible) {
    if (visible != 0) {
        objRenderModelAndHitVolumes(obj, p2, p3, p4, p5, (1.0f));
    }
}

void dbholecontrol1_hitDetect(void) {
}

void dbholecontrol1_update(GameObject* obj) {

    DbHoleControl1Placement* def;
    def = (DbHoleControl1Placement*)obj->anim.placementData;
    if (mainGetBit(ObjAnim_ReadPlacementS16(&obj->anim, &def->hideGameBit)) != 0) {
        Obj_RemoveFromUpdateList(obj);
        obj->anim.flags |= OBJANIM_FLAG_HIDDEN;
    } else if (mainGetBit(ObjAnim_ReadPlacementS16(&obj->anim, &def->triggerGameBit)) != 0) {
        (*gObjectTriggerInterface)->runSequence(def->triggerSequenceId, obj, -1);
    }
}

void dbholecontrol1_init(GameObject* obj, const DbHoleControl1Placement* placement) {
    DbHoleControl1State* state = obj->extra;
    objAddObjectType(obj, DBHOLE_CONTROL1_OBJECT_GROUP);
    obj->anim.rotX = (s16)((s32)placement->rotXByte * 256);
    obj->animEventCallback = dbholecontrol1_SeqFn;
    state->gameBitA = ObjAnim_ReadPlacementS16(&obj->anim, &placement->gameBitA);
    state->gameBitB = ObjAnim_ReadPlacementS16(&obj->anim, &placement->gameBitB);
}

void dbholecontrol1_release(void) {
}

void dbholecontrol1_initialise(void) {
}

OBJECT_INIT_ADAPTER(gDBHoleControl1ObjDescriptorInitAdapter, dbholecontrol1_init, obj, placement)
OBJECT_HIT_DETECT_ADAPTER(gDBHoleControl1ObjDescriptorHitDetectAdapter, dbholecontrol1_hitDetect)
OBJECT_FREE_ADAPTER(gDBHoleControl1ObjDescriptorFreeAdapter, dbholecontrol1_free, obj)
OBJECT_TYPE_ID_ADAPTER(gDBHoleControl1ObjDescriptorTypeIdAdapter, dbholecontrol1_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gDBHoleControl1ObjDescriptorExtraSizeAdapter, dbholecontrol1_getExtraSize)

RESOURCE_ACQUIRE_ADAPTER(gDBHoleControl1ObjDescriptorAcquire, dbholecontrol1_initialise)

ObjectDescriptor gDBHoleControl1ObjDescriptor = {
    {
        {
            0,
            0,
            0,
            OBJECT_DESCRIPTOR_FLAGS_10_SLOTS,
        },
        gDBHoleControl1ObjDescriptorAcquire,
        dbholecontrol1_release,
    },
    0,
    gDBHoleControl1ObjDescriptorInitAdapter,
    dbholecontrol1_update,
    gDBHoleControl1ObjDescriptorHitDetectAdapter,
    dbholecontrol1_render,
    gDBHoleControl1ObjDescriptorFreeAdapter,
    gDBHoleControl1ObjDescriptorTypeIdAdapter,
    gDBHoleControl1ObjDescriptorExtraSizeAdapter,
};
