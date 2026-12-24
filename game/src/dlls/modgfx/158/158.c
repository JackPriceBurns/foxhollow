/*
 * DLL 158 / 0x9E - a multi-layer pickup effect spawner.
 */
#include "main/dll/dll_009E_modgfx.h"
#include "main/dll/modgfx_interface.h"
#include "main/dll/modgfx_types.h"

typedef struct Dll9ESevenIndexList {
    s16 indices[7];
    s16 opaqueTail;
} Dll9ESevenIndexList;

STATIC_ASSERT(offsetof(Dll9ESevenIndexList, indices) == 0x00);
STATIC_ASSERT(offsetof(Dll9ESevenIndexList, opaqueTail) == 0x0E);
STATIC_ASSERT(sizeof(Dll9ESevenIndexList) == 0x10);

typedef struct Dll9EEffectResourceView {
    ModgfxEffectVertex vertices[21];
    u8 opaqueD2[2];
    s16 triangles[24][3];
    Dll9ESevenIndexList sevenVertexIndexLists[3];
    s16 firstAndThirdVertexIndices[14];
    s16 allVertexIndices[21];
    s16 opaque1DA;
    s16 lastFourteenVertexIndices[14];
    s16 sequenceParams[7];
    s16 opaqueTail;
} Dll9EEffectResourceView;

STATIC_ASSERT(offsetof(Dll9EEffectResourceView, vertices) == 0x000);
STATIC_ASSERT(offsetof(Dll9EEffectResourceView, opaqueD2) == 0x0D2);
STATIC_ASSERT(offsetof(Dll9EEffectResourceView, triangles) == 0x0D4);
STATIC_ASSERT(offsetof(Dll9EEffectResourceView, sevenVertexIndexLists) == 0x164);
STATIC_ASSERT(offsetof(Dll9EEffectResourceView, firstAndThirdVertexIndices) == 0x194);
STATIC_ASSERT(offsetof(Dll9EEffectResourceView, allVertexIndices) == 0x1B0);
STATIC_ASSERT(offsetof(Dll9EEffectResourceView, opaque1DA) == 0x1DA);
STATIC_ASSERT(offsetof(Dll9EEffectResourceView, lastFourteenVertexIndices) == 0x1DC);
STATIC_ASSERT(offsetof(Dll9EEffectResourceView, sequenceParams) == 0x1F8);
STATIC_ASSERT(offsetof(Dll9EEffectResourceView, opaqueTail) == 0x206);
STATIC_ASSERT(sizeof(Dll9EEffectResourceView) == 0x208);

extern u16 gDll9EEffectResourceData[sizeof(Dll9EEffectResourceView) / sizeof(u16)];

void dll_9E_spawnEffect(GameObject* sourceObj, int variant, PartFxSpawnParams* spawnParams, u32 flags) {
    ModgfxSpawnPacket packet;
    u8* resourceData = (u8*)gDll9EEffectResourceData;
    ModgfxCommand* commands = packet.entries;
    u32 spawnFlags;

    commands[0].stageIndex = 0;
    commands[0].parameter = 0x15;
    commands[0].vertexIndices = (s16*)&resourceData[offsetof(Dll9EEffectResourceView, allVertexIndices)];
    commands[0].flags = 4;
    commands[0].valueX = 0.0f;
    commands[0].valueY = 0.0f;
    commands[0].valueZ = 0.0f;
    commands[1].stageIndex = 0;
    commands[1].parameter = 0x15;
    commands[1].vertexIndices = (s16*)&resourceData[offsetof(Dll9EEffectResourceView, allVertexIndices)];
    commands[1].flags = 2;
    commands[1].valueX = 1.0f;
    commands[1].valueY = 20.0f;
    commands[1].valueZ = 1.0f;
    commands[2].stageIndex = 0;
    commands[2].parameter = 0;
    commands[2].vertexIndices = NULL;
    commands[2].flags = 0x400000;
    commands[2].valueX = 0.0f;
    commands[2].valueY = -300.0f;
    commands[2].valueZ = 0.0f;
    commands[3].stageIndex = 1;
    commands[3].parameter = 0x15;
    commands[3].vertexIndices = (s16*)&resourceData[offsetof(Dll9EEffectResourceView, allVertexIndices)];
    commands[3].flags = 2;
    commands[3].valueX = 1.5f;
    commands[3].valueY = 1.5f;
    commands[3].valueZ = 1.5f;
    commands[4].stageIndex = 1;
    commands[4].parameter = 7;
    commands[4].vertexIndices =
        (s16*)&resourceData[offsetof(Dll9EEffectResourceView, sevenVertexIndexLists[1].indices)];
    commands[4].flags = 4;
    commands[4].valueX = 155.0f;
    commands[4].valueY = 0.0f;
    commands[4].valueZ = 0.0f;
    commands[5].stageIndex = 1;
    commands[5].parameter = 0x15;
    commands[5].vertexIndices = (s16*)&resourceData[offsetof(Dll9EEffectResourceView, allVertexIndices)];
    commands[5].flags = 0x4000;
    commands[5].valueX = 2.0f;
    commands[5].valueY = 0.0f;
    commands[5].valueZ = 0.0f;
    commands[6].stageIndex = 1;
    commands[6].parameter = 0;
    commands[6].vertexIndices = NULL;
    commands[6].flags = 0x400000;
    commands[6].valueX = 0.0f;
    commands[6].valueY = 0.0f;
    commands[6].valueZ = 0.0f;
    commands[7].stageIndex = 2;
    commands[7].parameter = 0x7a;
    commands[7].vertexIndices = NULL;
    commands[7].flags = 0x10000;
    commands[7].valueX = 0.0f;
    commands[7].valueY = 0.0f;
    commands[7].valueZ = 0.0f;
    commands[8].stageIndex = 2;
    commands[8].parameter = 0x15;
    commands[8].vertexIndices = (s16*)&resourceData[offsetof(Dll9EEffectResourceView, allVertexIndices)];
    commands[8].flags = 8;
    commands[8].valueX = 255.0f;
    commands[8].valueY = 125.0f;
    commands[8].valueZ = 0.0f;
    commands[9].stageIndex = 2;
    commands[9].parameter = 0x15;
    commands[9].vertexIndices = (s16*)&resourceData[offsetof(Dll9EEffectResourceView, allVertexIndices)];
    commands[9].flags = 0x4000;
    commands[9].valueX = 2.0f;
    commands[9].valueY = 0.0f;
    commands[9].valueZ = 0.0f;
    commands[10].stageIndex = 2;
    commands[10].parameter = 0;
    commands[10].vertexIndices = NULL;
    commands[10].flags = 0x400000;
    commands[10].valueX = 0.0f;
    commands[10].valueY = 600.0f;
    commands[10].valueZ = 0.0f;
    commands[11].stageIndex = 3;
    commands[11].parameter = 0x15;
    commands[11].vertexIndices = (s16*)&resourceData[offsetof(Dll9EEffectResourceView, allVertexIndices)];
    commands[11].flags = 0x4000;
    commands[11].valueX = 2.0f;
    commands[11].valueY = 0.0f;
    commands[11].valueZ = 0.0f;
    commands[12].stageIndex = 3;
    commands[12].parameter = 0;
    commands[12].vertexIndices = NULL;
    commands[12].flags = 0x400000;
    commands[12].valueX = 0.0f;
    commands[12].valueY = 600.0f;
    commands[12].valueZ = 0.0f;
    commands[13].stageIndex = 3;
    commands[13].parameter = 7;
    commands[13].vertexIndices =
        (s16*)&resourceData[offsetof(Dll9EEffectResourceView, sevenVertexIndexLists[1].indices)];
    commands[13].flags = 4;
    commands[13].valueX = 0.0f;
    commands[13].valueY = 0.0f;
    commands[13].valueZ = 0.0f;

    packet.context.modeByte = 0;
    packet.context.sourceObject = sourceObj;
    packet.context.variant = variant;
    packet.context.position[0] = 0.0f;
    packet.context.position[1] = 0.0f;
    packet.context.position[2] = 0.0f;
    packet.context.velocity[0] = 0.0f;
    packet.context.velocity[1] = 0.0f;
    packet.context.velocity[2] = 0.0f;
    packet.context.scale = 4.0f;
    packet.context.drawGroupCount = 2;
    packet.context.drawGroupStride = 7;
    packet.context.initialStateByte = 0xe;
    packet.context.byte5A = 0;
    packet.context.textureFrameTimer = 0x1e;
    packet.context.commandCount = (ModgfxCommand*)((u8*)commands + (int)sizeof(ModgfxCommand) * 14) - commands;
    packet.context.stageDurations[0] = *(s16*)&resourceData[offsetof(Dll9EEffectResourceView, sequenceParams[0])];
    packet.context.stageDurations[1] = *(s16*)&resourceData[offsetof(Dll9EEffectResourceView, sequenceParams[1])];
    packet.context.stageDurations[2] = *(s16*)&resourceData[offsetof(Dll9EEffectResourceView, sequenceParams[2])];
    packet.context.stageDurations[3] = *(s16*)&resourceData[offsetof(Dll9EEffectResourceView, sequenceParams[3])];
    packet.context.stageDurations[4] = *(s16*)&resourceData[offsetof(Dll9EEffectResourceView, sequenceParams[4])];
    packet.context.stageDurations[5] = *(s16*)&resourceData[offsetof(Dll9EEffectResourceView, sequenceParams[5])];
    packet.context.stageDurations[6] = *(s16*)&resourceData[offsetof(Dll9EEffectResourceView, sequenceParams[6])];
    packet.context.commands = commands;
    spawnFlags = 0xc0100c0;
    packet.context.flags = spawnFlags;
    spawnFlags |= flags;
    packet.context.flags = spawnFlags;
    if (spawnFlags & 1) {
        if (sourceObj != NULL) {
            packet.context.position[0] += sourceObj->anim.worldPosX;
            packet.context.position[1] += sourceObj->anim.worldPosY;
            packet.context.position[2] += sourceObj->anim.worldPosZ;
        } else {
            packet.context.position[0] += spawnParams->posX;
            packet.context.position[1] += spawnParams->posY;
            packet.context.position[2] += spawnParams->posZ;
        }
    }
    (*gModgfxInterface)
        ->spawnEffect(&packet.context, 0, 0x15, (ModgfxEffectVertex*)gDll9EEffectResourceData, 0x18,
                      (s16*)(&resourceData[offsetof(Dll9EEffectResourceView, triangles)]), 0x46c, 0);
}

void dll_9E_release(void) {
}

void dll_9E_initialise(void) {
}

u16 gDll9EEffectResourceData[sizeof(Dll9EEffectResourceView) / sizeof(u16)] = {
    0x0000, 0x0000, 0x03e8, 0x0000, 0x0000, 0x0362, 0x0000, 0x01f4, 0x0016,
    0x0000, 0x0362, 0x0000, 0xfe0c, 0x002c, 0x0000, 0x0000, 0x0000, 0xfc18,
    0x003f, 0x0000, 0xfc9e, 0x0000, 0xfe0c, 0x002c, 0x0000, 0xfc9e, 0x0000,
    0x01f4, 0x0016, 0x0000, 0x0000, 0x0000, 0x03e8, 0x0000, 0x0000, 0x0000,
    0x0bb8, 0x03e8, 0x0000, 0x003f, 0x0362, 0x0bb8, 0x01f4, 0x0016, 0x003f,
    0x0362, 0x0bb8, 0xfe0c, 0x002c, 0x003f, 0x0000, 0x0bb8, 0xfc18, 0x003f,
    0x003f, 0xfc9e, 0x0bb8, 0xfe0c, 0x002c, 0x003f, 0xfc9e, 0x0bb8, 0x01f4,
    0x0016, 0x003f, 0x0000, 0x0bb8, 0x03e8, 0x0000, 0x003f, 0x0000, 0x1770,
    0x03e8, 0x0000, 0x0000, 0x0362, 0x1770, 0x01f4, 0x0016, 0x0000, 0x0362,
    0x1770, 0xfe0c, 0x002c, 0x0000, 0x0000, 0x1770, 0xfc18, 0x003f, 0x0000,
    0xfc9e, 0x1770, 0xfe0c, 0x002c, 0x0000, 0xfc9e, 0x1770, 0x01f4, 0x0016,
    0x0000, 0x0000, 0x1770, 0x03e8, 0x0000, 0x0000, 0x0000, 0x0000, 0x0001,
    0x0008, 0x0000, 0x0008, 0x0007, 0x0001, 0x0002, 0x0009, 0x0001, 0x0009,
    0x0008, 0x0002, 0x0003, 0x000a, 0x0002, 0x000a, 0x0009, 0x0003, 0x0004,
    0x000b, 0x0003, 0x000b, 0x000a, 0x0004, 0x0005, 0x000c, 0x0004, 0x000c,
    0x000b, 0x0005, 0x0006, 0x000d, 0x0005, 0x000d, 0x000c, 0x0007, 0x0008,
    0x000f, 0x0007, 0x000f, 0x000e, 0x0008, 0x0009, 0x0010, 0x0008, 0x0010,
    0x000f, 0x0009, 0x000a, 0x0011, 0x0009, 0x0011, 0x0010, 0x000a, 0x000b,
    0x0012, 0x000a, 0x0012, 0x0011, 0x000b, 0x000c, 0x0013, 0x000b, 0x0013,
    0x0012, 0x000c, 0x000d, 0x0014, 0x000c, 0x0014, 0x0013, 0x0000, 0x0001,
    0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0000, 0x0007, 0x0008, 0x0009,
    0x000a, 0x000b, 0x000c, 0x000d, 0x0000, 0x000e, 0x000f, 0x0010, 0x0011,
    0x0012, 0x0013, 0x0014, 0x0000, 0x0000, 0x0001, 0x0002, 0x0003, 0x0004,
    0x0005, 0x0006, 0x000e, 0x000f, 0x0010, 0x0011, 0x0012, 0x0013, 0x0014,
    0x0000, 0x0001, 0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0007, 0x0008,
    0x0009, 0x000a, 0x000b, 0x000c, 0x000d, 0x000e, 0x000f, 0x0010, 0x0011,
    0x0012, 0x0013, 0x0014, 0x0000, 0x0007, 0x0008, 0x0009, 0x000a, 0x000b,
    0x000c, 0x000d, 0x000e, 0x000f, 0x0010, 0x0011, 0x0012, 0x0013, 0x0014,
    0x0000, 0x0096, 0x0096, 0x0096, 0x0001, 0x0000, 0x0000, 0x0000,
};
RESOURCE_ACQUIRE_ADAPTER(gDll9EResourceDescriptorAcquire, dll_9E_initialise)

Dll9EResourceDescriptor gDll9EResourceDescriptor = {
    { {0x00000000, 0x00000000, 0x00000000, 0x00030000}, gDll9EResourceDescriptorAcquire, dll_9E_release },
    NULL,
    dll_9E_spawnEffect,
};
