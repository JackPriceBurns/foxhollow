/*
 * DLL 150 / 0x96 - a game-bit-gated seven-command modgfx effect spawner.
 */
#include "main/dll/dll_0096_modgfx.h"
#include "main/dll/modgfx_interface.h"
#include "main/dll/modgfx_types.h"
#include "main/gamebits.h"
#include "main/vecmath.h"

typedef struct Dll96EffectResourceView {
    ModgfxEffectVertex vertices[21];
    u8 padD2[2];
    s16 triangles[24][3];
    s16 firstSevenVertexIndices[7];
    s16 opaque172;
    u8 opaque174[0x3C];
    s16 allVertexIndices[21];
    s16 opaque1DA;
    u8 opaque1DC[0x1C];
    s16 sequenceParams[7];
    s16 opaqueTail;
} Dll96EffectResourceView;

STATIC_ASSERT(offsetof(Dll96EffectResourceView, vertices) == 0x000);
STATIC_ASSERT(offsetof(Dll96EffectResourceView, padD2) == 0x0D2);
STATIC_ASSERT(offsetof(Dll96EffectResourceView, triangles) == 0x0D4);
STATIC_ASSERT(offsetof(Dll96EffectResourceView, firstSevenVertexIndices) == 0x164);
STATIC_ASSERT(offsetof(Dll96EffectResourceView, opaque172) == 0x172);
STATIC_ASSERT(offsetof(Dll96EffectResourceView, opaque174) == 0x174);
STATIC_ASSERT(offsetof(Dll96EffectResourceView, allVertexIndices) == 0x1B0);
STATIC_ASSERT(offsetof(Dll96EffectResourceView, opaque1DA) == 0x1DA);
STATIC_ASSERT(offsetof(Dll96EffectResourceView, opaque1DC) == 0x1DC);
STATIC_ASSERT(offsetof(Dll96EffectResourceView, sequenceParams) == 0x1F8);
STATIC_ASSERT(offsetof(Dll96EffectResourceView, opaqueTail) == 0x206);
STATIC_ASSERT(sizeof(Dll96EffectResourceView) == 0x208);

extern u16 gDll96EffectResourceData[sizeof(Dll96EffectResourceView) / sizeof(u16)];

s16 dll_96_spawnEffect(GameObject* sourceObj, int variant, PartFxSpawnParams* spawnParams, u32 spawnFlags) {
    ModgfxSpawnPacket packet;
    u8* resourceData = (u8*)gDll96EffectResourceData;
    ModgfxCommand* commands;

    if (mainGetBit(GAMEBIT_ITEM_SpellStone3_Got) != 0) {
        return -1;
    }
    commands = packet.entries;
    commands[0].stageIndex = 0;
    commands[0].parameter = 0x15;
    commands[0].vertexIndices = (s16*)&resourceData[offsetof(Dll96EffectResourceView, allVertexIndices)];
    commands[0].flags = 0x4;
    commands[0].valueX = 0.0f;
    commands[0].valueY = 0.0f;
    commands[0].valueZ = 0.0f;
    commands[1].stageIndex = 0;
    commands[1].parameter = 0x15;
    commands[1].vertexIndices = (s16*)&resourceData[offsetof(Dll96EffectResourceView, allVertexIndices)];
    commands[1].flags = 0x2;
    if (mainGetBit(GAMEBIT_ITEM_SpellStone1_Used) != 0) {
        commands[1].valueX = 0.15f;
    } else {
        commands[1].valueX = 0.03f * randomGetRange(5, 10);
    }
    commands[1].valueY = 10.5f;
    commands[1].valueZ = commands[1].valueX;
    commands[2].stageIndex = 1;
    commands[2].parameter = 7;
    commands[2].vertexIndices = (s16*)&resourceData[offsetof(Dll96EffectResourceView, firstSevenVertexIndices)];
    commands[2].flags = 0x2;
    commands[2].valueX = 4.0f;
    commands[2].valueY = 1.0f;
    commands[2].valueZ = 4.0f;
    commands[3].stageIndex = 1;
    commands[3].parameter = 0x15;
    commands[3].vertexIndices = (s16*)&resourceData[offsetof(Dll96EffectResourceView, allVertexIndices)];
    commands[3].flags = 0x4;
    commands[3].valueX = 255.0f;
    commands[3].valueY = 0.0f;
    commands[3].valueZ = 0.0f;
    commands[4].stageIndex = 1;
    commands[4].parameter = 0x15;
    commands[4].vertexIndices = (s16*)&resourceData[offsetof(Dll96EffectResourceView, allVertexIndices)];
    commands[4].flags = 0x4000;
    commands[4].valueX = 0.0f;
    commands[4].valueY = 4.0f;
    commands[4].valueZ = 0.0f;
    commands[5].stageIndex = 2;
    commands[5].parameter = 0x15;
    commands[5].vertexIndices = (s16*)&resourceData[offsetof(Dll96EffectResourceView, allVertexIndices)];
    commands[5].flags = 0x4;
    commands[5].valueX = 0.0f;
    commands[5].valueY = 0.0f;
    commands[5].valueZ = 0.0f;
    commands[6].stageIndex = 2;
    commands[6].parameter = 0x15;
    commands[6].vertexIndices = (s16*)&resourceData[offsetof(Dll96EffectResourceView, allVertexIndices)];
    commands[6].flags = 0x4000;
    commands[6].valueX = 0.0f;
    commands[6].valueY = 4.0f;
    commands[6].valueZ = 0.0f;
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
    packet.context.initialStateByte = 0xE;
    packet.context.byte5A = 0;
    packet.context.textureFrameTimer = 0;
    packet.context.commandCount = (ModgfxCommand*)((u8*)commands + sizeof(ModgfxCommand) * 7) - commands;
    packet.context.stageDurations[0] = *(s16*)&resourceData[offsetof(Dll96EffectResourceView, sequenceParams[0])];
    packet.context.stageDurations[1] = *(s16*)&resourceData[offsetof(Dll96EffectResourceView, sequenceParams[1])];
    packet.context.stageDurations[2] = *(s16*)&resourceData[offsetof(Dll96EffectResourceView, sequenceParams[2])];
    packet.context.stageDurations[3] = *(s16*)&resourceData[offsetof(Dll96EffectResourceView, sequenceParams[3])];
    packet.context.stageDurations[4] = *(s16*)&resourceData[offsetof(Dll96EffectResourceView, sequenceParams[4])];
    packet.context.stageDurations[5] = *(s16*)&resourceData[offsetof(Dll96EffectResourceView, sequenceParams[5])];
    packet.context.stageDurations[6] = *(s16*)&resourceData[offsetof(Dll96EffectResourceView, sequenceParams[6])];
    packet.context.commands = packet.entries;
    packet.context.flags = 0xc0104c0;
    packet.context.flags |= spawnFlags;
    if ((packet.context.flags & 1) != 0) {
        if ((u32)sourceObj != 0) {
            packet.context.position[0] += sourceObj->anim.localPosX;
            packet.context.position[1] += sourceObj->anim.localPosY;
            packet.context.position[2] += sourceObj->anim.localPosZ;
        } else {
            packet.context.position[0] += spawnParams->posX;
            packet.context.position[1] += spawnParams->posY;
            packet.context.position[2] += spawnParams->posZ;
        }
    }
    return (*gModgfxInterface)
        ->spawnEffect(&packet.context, 0, 0x15, (ModgfxEffectVertex*)gDll96EffectResourceData, 0x18,
                      (s16*)(&resourceData[offsetof(Dll96EffectResourceView, triangles)]), 0x89, 0);
}

void dll_96_release(void) {
}

void dll_96_initialise(void) {
}

u16 gDll96EffectResourceData[sizeof(Dll96EffectResourceView) / sizeof(u16)] = {
    0x0000, 0x0000, 0x03e8, 0x0000, 0x00ff, 0x0362, 0x0000, 0x01f4, 0x000b,
    0x00ff, 0x0362, 0x0000, 0xfe0c, 0x0016, 0x00ff, 0x0000, 0x0000, 0xfc18,
    0x0020, 0x00ff, 0xfc9e, 0x0000, 0xfe0c, 0x0016, 0x00ff, 0xfc9e, 0x0000,
    0x01f4, 0x000b, 0x00ff, 0x0000, 0x0000, 0x03e8, 0x0000, 0x00ff, 0x0000,
    0x0bb8, 0x03e8, 0x0000, 0x007f, 0x0362, 0x0bb8, 0x01f4, 0x000b, 0x007f,
    0x0362, 0x0bb8, 0xfe0c, 0x0016, 0x007f, 0x0000, 0x0bb8, 0xfc18, 0x0020,
    0x007f, 0xfc9e, 0x0bb8, 0xfe0c, 0x0016, 0x007f, 0xfc9e, 0x0bb8, 0x01f4,
    0x000b, 0x007f, 0x0000, 0x0bb8, 0x03e8, 0x0000, 0x007f, 0x0000, 0x1770,
    0x03e8, 0x0000, 0x0000, 0x0362, 0x1770, 0x01f4, 0x000b, 0x0000, 0x0362,
    0x1770, 0xfe0c, 0x0016, 0x0000, 0x0000, 0x1770, 0xfc18, 0x0020, 0x0000,
    0xfc9e, 0x1770, 0xfe0c, 0x0016, 0x0000, 0xfc9e, 0x1770, 0x01f4, 0x000b,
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
    0x0000, 0x0032, 0x0032, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
};
RESOURCE_ACQUIRE_ADAPTER(gDll96ResourceDescriptorAcquire, dll_96_initialise)

Dll96ResourceDescriptor gDll96ResourceDescriptor = {
    { {0x00000000, 0x00000000, 0x00000000, 0x00030000}, gDll96ResourceDescriptorAcquire, dll_96_release },
    NULL,
    dll_96_spawnEffect,
};
