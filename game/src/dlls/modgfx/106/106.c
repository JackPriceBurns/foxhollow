/*
 * DLL 106 / 0x6A - a modgfx effect spawner.
 */
#include "main/dll/dll_006A_modgfx.h"
#include "main/dll/modgfx_interface.h"
#include "main/dll/modgfx_types.h"

typedef struct Dll6AEffectResourceView {
    ModgfxEffectVertex vertices[18];
    s16 triangleIndices[16][3];
    s16 firstGroupIndices[10];
    s16 allVertexIndices[28];
    s16 sequenceParams[7];
    u8 pad16E[2];
    u8 variantColors[4][3];
} Dll6AEffectResourceView;

STATIC_ASSERT(offsetof(Dll6AEffectResourceView, vertices) == 0x000);
STATIC_ASSERT(offsetof(Dll6AEffectResourceView, triangleIndices) == 0x0B4);
STATIC_ASSERT(offsetof(Dll6AEffectResourceView, firstGroupIndices) == 0x114);
STATIC_ASSERT(offsetof(Dll6AEffectResourceView, allVertexIndices) == 0x128);
STATIC_ASSERT(offsetof(Dll6AEffectResourceView, sequenceParams) == 0x160);
STATIC_ASSERT(offsetof(Dll6AEffectResourceView, variantColors) == 0x170);
STATIC_ASSERT(sizeof(Dll6AEffectResourceView) == 0x17C);

u16 gDll6AEffectResourceData[sizeof(Dll6AEffectResourceView) / sizeof(u16)] = {
    0x03e8, 0x0000, 0x0000, 0x0000, 0x0000, 0x02c3, 0x0000, 0xfd3d, 0x000f,
    0x0000, 0x0000, 0x0000, 0xfc18, 0x001f, 0x0000, 0xfd3d, 0x0000, 0xfd3d,
    0x002f, 0x0000, 0xfc18, 0x0000, 0x0000, 0x003f, 0x0000, 0xfd3d, 0x0000,
    0x02c3, 0x004f, 0x0000, 0x0000, 0x0000, 0x03e8, 0x005f, 0x0000, 0x02c3,
    0x0000, 0x02c3, 0x006f, 0x0000, 0x03e8, 0x0000, 0x0000, 0x007f, 0x0000,
    0x03e8, 0x07d0, 0x0000, 0x0000, 0x000f, 0x02c3, 0x07d0, 0xfd3d, 0x000f,
    0x000f, 0x0000, 0x07d0, 0xfc18, 0x001f, 0x000f, 0xfd3d, 0x07d0, 0xfd3d,
    0x002f, 0x000f, 0xfc18, 0x07d0, 0x0000, 0x003f, 0x000f, 0xfd3d, 0x07d0,
    0x02c3, 0x004f, 0x000f, 0x0000, 0x07d0, 0x03e8, 0x005f, 0x000f, 0x02c3,
    0x07d0, 0x02c3, 0x006f, 0x000f, 0x03e8, 0x07d0, 0x0000, 0x007f, 0x000f,
    0x0000, 0x0001, 0x000a, 0x0000, 0x000a, 0x0009, 0x0001, 0x0002, 0x000b,
    0x0001, 0x000b, 0x000a, 0x0002, 0x0003, 0x000c, 0x0002, 0x000c, 0x000b,
    0x0003, 0x0004, 0x000d, 0x0003, 0x000d, 0x000c, 0x0004, 0x0005, 0x000e,
    0x0004, 0x000e, 0x000d, 0x0005, 0x0006, 0x000f, 0x0005, 0x000f, 0x000e,
    0x0006, 0x0007, 0x0010, 0x0006, 0x0010, 0x000f, 0x0007, 0x0008, 0x0011,
    0x0007, 0x0011, 0x0010, 0x0000, 0x0001, 0x0002, 0x0003, 0x0004, 0x0005,
    0x0006, 0x0007, 0x0008, 0x0000, 0x0000, 0x0001, 0x0002, 0x0003, 0x0004,
    0x0005, 0x0006, 0x0007, 0x0008, 0x0009, 0x000a, 0x000b, 0x000c, 0x000d,
    0x000e, 0x000f, 0x0010, 0x0011, 0x0009, 0x000a, 0x000b, 0x000c, 0x000d,
    0x000e, 0x000f, 0x0010, 0x0011, 0x0000, 0x0000, 0x0032, 0x0000, 0x0064,
    0x0000, 0x0032, 0x0000, 0x0000, 0x9632, 0x32ff, 0x96ff, 0x649b, 0xff0a,
    0x8264,
};

s16 dll_6A_spawnEffect(GameObject* sourceObj, int variant, PartFxSpawnParams* spawnParams, u32 spawnFlags,
                       int unusedArg4, void* unusedArg5) {
    ModgfxSpawnPacket packet;
    u8* resourceData = (u8*)gDll6AEffectResourceData;
    ModgfxCommand* commands = packet.entries;

    commands[0].stageIndex = 0;
    commands[0].parameter = 0x12;
    commands[0].vertexIndices = (s16*)&resourceData[offsetof(Dll6AEffectResourceView, allVertexIndices)];
    commands[0].flags = 4;
    commands[0].valueX = 0.0f;
    commands[0].valueY = 0.0f;
    commands[0].valueZ = 0.0f;
    commands[1].stageIndex = 0;
    commands[1].parameter = 0x12;
    commands[1].vertexIndices = (s16*)&resourceData[offsetof(Dll6AEffectResourceView, allVertexIndices)];
    commands[1].flags = 2;
    commands[1].valueX = 0.2f;
    commands[1].valueY = 4.0f;
    commands[1].valueZ = 0.2f;
    commands[2].stageIndex = 0;
    commands[2].parameter = 9;
    commands[2].vertexIndices = (s16*)&resourceData[offsetof(Dll6AEffectResourceView, firstGroupIndices)];
    commands[2].flags = 8;
    commands[2].valueX = (f32)(u32)resourceData[offsetof(Dll6AEffectResourceView, variantColors) + variant * 3];
    commands[2].valueY = (f32)(u32)resourceData[offsetof(Dll6AEffectResourceView, variantColors) + variant * 3 + 1];
    commands[2].valueZ = (f32)(u32)resourceData[offsetof(Dll6AEffectResourceView, variantColors) + variant * 3 + 2];
    commands[3].stageIndex = 1;
    commands[3].parameter = 0x12;
    commands[3].vertexIndices = (s16*)&resourceData[offsetof(Dll6AEffectResourceView, allVertexIndices)];
    commands[3].flags = 4;
    commands[3].valueX = 85.0f;
    commands[3].valueY = 0.0f;
    commands[3].valueZ = 0.0f;
    commands[4].stageIndex = 1;
    commands[4].parameter = 0x12;
    commands[4].vertexIndices = (s16*)&resourceData[offsetof(Dll6AEffectResourceView, allVertexIndices)];
    commands[4].flags = 2;
    commands[4].valueX = 15.0f;
    commands[4].valueY = 0.15f;
    commands[4].valueZ = 15.0f;
    commands[5].stageIndex = 3;
    commands[5].parameter = 0x12;
    commands[5].vertexIndices = (s16*)&resourceData[offsetof(Dll6AEffectResourceView, allVertexIndices)];
    commands[5].flags = 0x100;
    commands[5].valueX = 0.0f;
    commands[5].valueY = 0.0f;
    commands[5].valueZ = 30.0f;
    commands[6].stageIndex = 4;
    commands[6].parameter = 2;
    commands[6].vertexIndices = NULL;
    commands[6].flags = 0x2000;
    commands[6].valueX = 0.0f;
    commands[6].valueY = 0.0f;
    commands[6].valueZ = 0.0f;
    commands[7].stageIndex = 5;
    commands[7].parameter = 0x12;
    commands[7].vertexIndices = (s16*)&resourceData[offsetof(Dll6AEffectResourceView, allVertexIndices)];
    commands[7].flags = 4;
    commands[7].valueX = 0.0f;
    commands[7].valueY = 0.0f;
    commands[7].valueZ = 0.0f;
    commands[8].stageIndex = 5;
    commands[8].parameter = 0x12;
    commands[8].vertexIndices = (s16*)&resourceData[offsetof(Dll6AEffectResourceView, allVertexIndices)];
    commands[8].flags = 2;
    commands[8].valueX = 0.1f;
    commands[8].valueY = 10.0f;
    commands[8].valueZ = 0.1f;
    commands[9].stageIndex = 5;
    commands[9].parameter = 0x7a;
    commands[9].vertexIndices = NULL;
    commands[9].flags = 0x10000;
    commands[9].valueX = 0.0f;
    commands[9].valueY = 0.0f;
    commands[9].valueZ = 0.0f;
    packet.context.modeByte = 0;
    packet.context.sourceObject = sourceObj;
    packet.context.variant = variant;
    packet.context.position[0] = 0.0f;
    packet.context.position[1] = 0.0f;
    packet.context.position[2] = 0.0f;
    packet.context.velocity[0] = 0.0f;
    packet.context.velocity[1] = 0.0f;
    packet.context.velocity[2] = 0.0f;
    packet.context.scale = 1.0f;
    packet.context.drawGroupCount = 1;
    packet.context.drawGroupStride = 0;
    packet.context.initialStateByte = 0x12;
    packet.context.byte5A = 0;
    packet.context.textureFrameTimer = 0x10;
    packet.context.flags = 0x5000004;
    packet.context.commandCount = (commands + 10) - packet.entries;
    packet.context.stageDurations[0] = *(s16*)&resourceData[offsetof(Dll6AEffectResourceView, sequenceParams[0])];
    packet.context.stageDurations[1] = *(s16*)&resourceData[offsetof(Dll6AEffectResourceView, sequenceParams[1])];
    packet.context.stageDurations[2] = *(s16*)&resourceData[offsetof(Dll6AEffectResourceView, sequenceParams[2])];
    packet.context.stageDurations[3] = *(s16*)&resourceData[offsetof(Dll6AEffectResourceView, sequenceParams[3])];
    packet.context.stageDurations[4] = *(s16*)&resourceData[offsetof(Dll6AEffectResourceView, sequenceParams[4])];
    packet.context.stageDurations[5] = *(s16*)&resourceData[offsetof(Dll6AEffectResourceView, sequenceParams[5])];
    packet.context.stageDurations[6] = *(s16*)&resourceData[offsetof(Dll6AEffectResourceView, sequenceParams[6])];
    packet.context.commands = packet.entries;
    packet.context.flags |= spawnFlags;
    if ((packet.context.flags & 1) != 0) {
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
    return (*gModgfxInterface)
        ->spawnEffect(&packet.context, 0, 0x12, (ModgfxEffectVertex*)gDll6AEffectResourceData, 0x10,
                      (s16*)(&resourceData[offsetof(Dll6AEffectResourceView, triangleIndices)]), 0x3e, 0);
}

void dll_6A_release(void) {
}

void dll_6A_initialise(void) {
}

RESOURCE_ACQUIRE_ADAPTER(gDll6AResourceDescriptorAcquire, dll_6A_initialise)

Dll6AResourceDescriptor gDll6AResourceDescriptor = {
    { {0x00000000, 0x00000000, 0x00000000, 0x00030000}, gDll6AResourceDescriptorAcquire, dll_6A_release },
    NULL,
    dll_6A_spawnEffect,
    0,
};
