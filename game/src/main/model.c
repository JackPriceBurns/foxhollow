#include "main/asset_load.h"
#include "dolphin/mtx.h"
#include "track/intersect_texture.h"
#include "track/intersect_depth_state.h"
#include "main/hud_visibility.h"
#include "main/shader.h"
#include "main/debug.h"
#include "main/model.h"
#include "main/joint_pose.h"
#include "main/objmodel.h"
#include "main/model_engine.h"
#include "main/model_runtime.h"
#include "main/mm.h"
#include "game/objects/object.h"
#include "main/object_transform.h"
#include "main/objHitReact_types.h"
#include "main/texture.h"
#include "dolphin/os/OSCache.h"
#include "dolphin/PPCArch.h"
#include "main/rcp_dolphin.h"
#include "main/pi_dolphin.h"
#include "main/loaded_file_flags.h"
#include "main/table_file.h"
#include "main/frame_timing.h"
#include "dolphin/gx/GXPixel.h"
#include "dolphin/gx/GXTev.h"
#include "main/shader_init.h"
#include "MSL_C/PPCEABI/bare/H/inverse_trig.h"
#include "main/render_internal.h"
#include "string.h"
#include "main/vecmath.h"
#include "dolphin/os/OSFastCast.h"

typedef union ModelAnimationOffsetScratch {
    s16 modelAnimationOffsets[8];
    int animationMapOffsets[8];
    struct {
        u8 prefix[0x10];
        u8 tail[0x20];
    } opaque;
} ModelAnimationOffsetScratch;

typedef struct ModelResourceScratch {
    s16 ids[0x400];
    ModelAnimationOffsetScratch offsets;
} ModelResourceScratch;

STATIC_ASSERT(sizeof(ModelAnimationOffsetScratch) == 0x30);
STATIC_ASSERT(sizeof(ModelResourceScratch) == 0x830);
STATIC_ASSERT(offsetof(ModelResourceScratch, offsets) == 0x800);
STATIC_ASSERT(offsetof(ModelResourceScratch, offsets.opaque.tail) == 0x810);

static u32 sGQR7Config;
int gModelTabEntryCount;
s16* gModelResourceBuffer;
int* gModelAnimOffsetTable;
int* lbl_803DCB5C;
int lbl_803DCB58;
ModelList* gModelList;
ModelList* gModelAnimCacheList;
u32* gModelAnimDataOffsetTable;
f32 gModelChainJitterScale;

u16 gModelMorphChunkVertexLimit = 0x2A0;
#define MODEL_MORPH_VERTEX_INDEX_MASK 0x1fff
#define MODEL_MORPH_HAS_X             0x2000
#define MODEL_MORPH_HAS_Y             0x4000
#define MODEL_MORPH_HAS_Z             0x8000
void* animLoadFromTable(ModelFileHeader* file, int idx, int a, ObjAnimCachedMove* b);
int mergeTableFiles(void* table, int bankAFileId, int bankBFileId, int unusedCount);

static void modelSyncResourceTables(void) {
    mergeTableFiles(getCurrentDataFile(MLDF_FILEID_MODELS_TAB_A), MLDF_FILEID_MODELS_TAB_A, MLDF_FILEID_MODELS_TAB_B,
                    0x800);
    mergeTableFiles(getCurrentDataFile(MLDF_FILEID_ANIM_TAB_A), MLDF_FILEID_ANIM_TAB_A, MLDF_FILEID_ANIM_TAB_B, 0xbb8);
    mergeTableFiles(getCurrentDataFile(MLDF_FILEID_TEX0_TAB_A), MLDF_FILEID_TEX0_TAB_A, 0x4e, 0x1000);
    mergeTableFiles(getCurrentDataFile(MLDF_FILEID_TEX1_TAB_A), MLDF_FILEID_TEX1_TAB_A, 0x4c, 0x1000);
}
static inline void modelLoadInitialMove(ModelFileHeader* file, ObjAnimCachedMove* cache) {
    ObjAnimCachedMove* cachedMove;
    int animationOffset;
    int animationId;
    ObjAnimMoveData* animation;
    int animationBytes;
    int unusedSize;

    cachedMove = cache;
    animationId = file->cachedAnimIds[0];
    if ((getLoadedFileFlags(0) & LOADED_FILE_FLAG_PI_LOCKED) == 0 || file->modelId == 1 || file->modelId == 3) {
        if (cachedMove == NULL) {
            if (ModelList_getHeader(gModelAnimCacheList, animationId, &animation) == 0) {
                animationOffset = gModelAnimDataOffsetTable[animationId];
                loadAndDecompressDataFile(MLDF_FILEID_ANIM_BIN_A, 0, animationOffset, 0, &animationBytes, animationId,
                                          1);
                animation = mmAlloc(animationBytes, 10, 0);
                loadAndDecompressDataFile(MLDF_FILEID_ANIM_BIN_A, animation, animationOffset, animationBytes,
                                          &unusedSize, animationId, 0);
                animation->refCount = 1;
                modelInitModelList(gModelAnimCacheList, animationId, &animation);
            } else {
                animation->refCount += 1;
            }
        } else {
            animLoadFromTable(file, animationId, 0, cachedMove);
        }
    }
}

extern ModelJointAdjustmentBuffer gModelJointAdjustments;
#define APPEND_JOINT_ADJUSTMENT(FIELD, AXIS)                                                                           \
    if (poseAdjustments->FIELD[AXIS] != 0) {                                                                           \
        gModelJointAdjustments.words[wordCount++] = (s16)(poseOffsetA + offsetof(ModelJointPosePair, FIELD[0][AXIS])); \
        gModelJointAdjustments.words[wordCount++] = (s16)(poseOffsetB + offsetof(ModelJointPosePair, FIELD[0][AXIS])); \
        gModelJointAdjustments.words[wordCount++] = poseAdjustments->FIELD[AXIS];                                      \
        gModelJointAdjustments.words[wordCount++] = poseAdjustments->FIELD[AXIS];                                      \
    }
extern char sModelAnimationBufferOverflowWarning[];
extern Vec gModelJitterAxis;

void setGQR7Packed(int loadScale, int loadType, int storeScale, int storeType);
u8* modelReadMorphDelta(u8* stream, int* dx, int* dy, int* dz);
static inline void* modelGetBoneMtx(ObjModel* model, int idx);
void ObjModel_TransformVerticesWithTranslation(u8* m1, u8* m2, u8* src, u8* d1, u8* d2, int count);
void ObjModel_TransformVerticesLinear(u8* m1, u8* m2, u8* src, u8* d1, u8* d2, int count);
void ObjModel_TransformNormalTriplets(u8* m1, u8* m2, u8* src, u8* d1, u8* d2, int count);
void modelBlendMorphTargetChunk(u8* baseVertices, u8* outVertices, u16 vertexCount, u16** targetA, u16** targetB,
                                int weightB, u16 firstVertex) {
    u8* a = (u8*)*targetA;
    u8* b = (u8*)*targetB;
    int i = 0;
    int weightA = 0x10000 - weightB;
    int aIdx;
    int bIdx;
    int ax, ay, az;
    int bx, by, bz;

    while (i < vertexCount) {
        aIdx = (fhReadBES16(a) & MODEL_MORPH_VERTEX_INDEX_MASK) - firstVertex;
        bIdx = (fhReadBES16(b) & MODEL_MORPH_VERTEX_INDEX_MASK) - firstVertex;
        if (i >= aIdx) {
            if (i == bIdx) {
                b = modelReadMorphDelta(b, &bx, &by, &bz);
                a = modelReadMorphDelta(a, &ax, &ay, &az);
                *(u16*)outVertices = fhSwap16(((u32)(ax * weightA + bx * weightB) >> 16) + fhReadBES16(baseVertices));
                *(u16*)(outVertices + 2) =
                    fhSwap16(((u32)(ay * weightA + by * weightB) >> 16) + fhReadBES16(baseVertices + 2));
                *(u16*)(outVertices + 4) =
                    fhSwap16(((u32)(az * weightA + bz * weightB) >> 16) + fhReadBES16(baseVertices + 4));
            } else {
                a = modelReadMorphDelta(a, &ax, &ay, &az);
                *(u16*)outVertices = fhSwap16(((u32)(ax * weightA) >> 16) + fhReadBES16(baseVertices));
                *(u16*)(outVertices + 2) = fhSwap16(((u32)(ay * weightA) >> 16) + fhReadBES16(baseVertices + 2));
                *(u16*)(outVertices + 4) = fhSwap16(((u32)(az * weightA) >> 16) + fhReadBES16(baseVertices + 4));
            }
        } else if (i >= bIdx) {
            b = modelReadMorphDelta(b, &bx, &by, &bz);
            *(u16*)outVertices = fhSwap16(((u32)(bx * weightB) >> 16) + fhReadBES16(baseVertices));
            *(u16*)(outVertices + 2) = fhSwap16(((u32)(by * weightB) >> 16) + fhReadBES16(baseVertices + 2));
            *(u16*)(outVertices + 4) = fhSwap16(((u32)(bz * weightB) >> 16) + fhReadBES16(baseVertices + 4));
        } else {
            *(u32*)outVertices = *(u32*)baseVertices;
            *(u16*)(outVertices + 4) = *(s16*)(baseVertices + 4);
        }
        baseVertices += sizeof(Vec3s);
        outVertices += sizeof(Vec3s);
        i++;
    }
    *targetA = (u16*)a;
    *targetB = (u16*)b;
}

u8* modelReadMorphDelta(u8* stream, int* dx, int* dy, int* dz) {
    u16 flags = fhReadBE16(stream);

    stream += 2;
    *dx = 0;
    if (flags & MODEL_MORPH_HAS_X) {
        *dx = fhReadBES16(stream);
        stream += 2;
    }
    *dy = 0;
    if (flags & MODEL_MORPH_HAS_Y) {
        *dy = fhReadBES16(stream);
        stream += 2;
    }
    *dz = 0;
    if (flags & MODEL_MORPH_HAS_Z) {
        *dz = fhReadBES16(stream);
        stream += 2;
    }
    return stream;
}

void modelAnimUpdateChannels(ModelFileHeader* file, ObjAnimState* work, int channelCount) {
    int i;
    u8* mtxSlotRow;
    int frameStride;
    u8* frameStream;
    int boneByteOff;
    int boneIdx;
    int frameIdx;
    int streamOff;
    f32 frameIdxF;

    for (i = 0; i < channelCount; i++) {
        if (file->flags & MODEL_FLAG_CACHED_ANIMATIONS) {
            mtxSlotRow = work->cachedMoves[work->cacheSlots[i]]->jointMatrixSlots;
            frameStream = (u8*)&work->cachedMoves[work->cacheSlots[i]]->moveData;
        } else {
            mtxSlotRow = file->animationDataSection + work->cacheSlots[i] * (((file->jointCount - 1) & ~7) + 8);
            frameStream = (u8*)file->moveData[work->cacheSlots[i]];
        }
        frameStride = work->frameData[i]->frameStride;
        boneIdx = 0;
        boneByteOff = 0;
        while (boneIdx < file->jointCount) {
            (file->jointData + boneByteOff)[offsetof(ModelBone, animationMatrixSlots) + i] = mtxSlotRow[boneIdx];
            boneByteOff += sizeof(ModelBone);
            boneIdx++;
        }
        frameIdx = (int)work->framePhases[i];
        frameIdxF = frameIdx;
        if (frameIdxF != work->framePhases[i]) {
            work->frameStreamStrides[i] = frameStride;
        } else {
            work->frameStreamStrides[i] = 0;
        }
        if (work->frameTypes[i] != 0 && frameIdxF == work->frameLengths[i] - 1.0f) {
            work->frameStreamStrides[i] = (s16)(-frameStride * frameIdx);
        }
        streamOff = fhReadBES16(&((ObjAnimMoveData*)frameStream)->frameStreamOffset);
        work->frameStreamCursors[i] = frameStream + streamOff + frameStride * frameIdx;
    }
}

void modelAnimEvalSlotPair(f32* rootTransform, ObjModel* model, ObjAnimState* channel, f32 t, int flags, int slotA,
                           int slotB, int blendSel, int mode, s16 eventVal) {
    ObjAnimState work;
    u8* jointWorkspace;
    ModelFileHeader* file;
    u32 idxA;
    u8 idxB;

    file = model->file;
    jointWorkspace = model->jointMatrices[model->bufferFlags & 1];
    if ((u8)mode & 0x10) {
        channel->framePhase = t * channel->frameLength;
    }
    idxA = (u8)slotA;
    work.frameTypes[0] = channel->frameTypes[idxA];
    work.frameLengths[0] = channel->frameLengths[idxA];
    work.framePhases[0] = channel->framePhases[idxA];
    work.frameData[0] = channel->frameData[idxA];
    idxB = (u8)slotB;
    work.frameTypes[1] = channel->frameTypes[idxB];
    work.frameLengths[1] = channel->frameLengths[idxB];
    work.framePhases[1] = channel->framePhases[idxB];
    idxB = (u8)blendSel;
    work.frameData[1] = channel->frameData[idxB];
    if (file->flags & MODEL_FLAG_CACHED_ANIMATIONS) {
        work.cacheSlots[0] = 0;
        work.cacheSlots[1] = 1;
        work.cachedMoves[0] = channel->cachedMoves[channel->cacheSlots[idxA]];
        if (idxB < 2) {
            work.cachedMoves[1] = channel->cachedMoves[channel->cacheSlots[idxB]];
        } else {
            work.cachedMoves[1] = channel->cachedMoves[2 + channel->cacheSlots[idxB]];
        }
    } else {
        work.cacheSlots[0] = channel->cacheSlots[idxA];
        work.cacheSlots[1] = channel->cacheSlots[idxB];
    }
    if (eventVal == 0) {
        eventVal = 1;
    }
    work.eventCountdown = eventVal;
    modelAnimUpdateChannels(file, &work, 2);
    {
        int modeLow = mode & 0xF;
        mode = modeLow;
        if ((modeLow & 0xC) == 0) {
            int sv = channel->moveControlFlags;
            if (sv & 1) {
                mode = (modeLow | 0x10) & 0xFF;
            }
            if (sv & 4) {
                mode = (mode | 0x20) & 0xFF;
            }
        }
    }
    modelAnimBuildJointMatrices(&jointWorkspace, rootTransform, &work, (const ModelBone*)file->jointData,
                                file->jointCount, gModelJointAdjustments.entries, flags, (u8)mode);
}
void modelAnimEvalChannels(f32* rootTransform, ObjModel* model, ObjAnimState* channel, f32 blend, int flags) {
    ObjAnimState work;
    u8* jointWorkspace;
    int slotEvent;
    int outFlags;
    ModelFileHeader* file;
    int ctrlFlags;
    int slotCount;
    int j;
    int srcSlot;

    file = model->file;
    jointWorkspace = model->jointMatrices[model->bufferFlags & 1];
    channel->framePhase = blend * channel->frameLength;
    outFlags = 0;
    if (file->flags & 8) {
        work.cachedMoves[0] = channel->cachedMoves[0];
        work.cachedMoves[1] = channel->cachedMoves[1];
        work.cachedMoves[2] = channel->cachedMoves[2];
        work.cachedMoves[3] = channel->cachedMoves[3];
        for (j = 0; j < 2; j++) {
            if (channel->eventCountdown != 0) {
                srcSlot = j;
            } else {
                srcSlot = 0;
            }
            work.cacheSlots[j] = channel->cacheSlots[srcSlot];
            work.frameTypes[j] = channel->frameTypes[srcSlot];
            work.frameLengths[j] = channel->frameLengths[srcSlot];
            work.framePhases[j] = channel->framePhases[srcSlot];
            work.frameData[j] = channel->frameData[srcSlot];
        }
        work.eventCountdown = channel->eventCountdown;
        modelAnimUpdateChannels(file, &work, 2);
        ctrlFlags = channel->moveControlFlags;
        if (ctrlFlags & 1) {
            outFlags |= 0x10;
        }
        if (ctrlFlags & 4) {
            outFlags |= 0x20;
        }
        modelAnimBuildJointMatrices(&jointWorkspace, rootTransform, &work, (const ModelBone*)file->jointData,
                                    file->jointCount, gModelJointAdjustments.entries, flags, outFlags | 0x40);
    } else {
        int i;
        int blendMask;

        for (i = 0; i < 2; i++) {
            if (i != 0) {
                slotEvent = channel->prevEventState;
            } else {
                slotEvent = channel->eventState;
            }
            if (slotEvent != 0) {
                if (channel->eventCountdown != 0) {
                    blendMask = 4 << i;
                } else {
                    blendMask = 0;
                }
                work.frameTypes[0] = channel->frameTypes[i];
                work.frameLengths[0] = channel->frameLengths[i];
                work.framePhases[0] = channel->framePhases[i];
                work.frameData[0] = channel->frameData[i];
                work.frameTypes[1] = channel->frameTypes[i];
                work.frameLengths[1] = channel->frameLengths[i];
                work.framePhases[1] = channel->framePhases[i];
                work.frameData[1] = channel->frameData[i + 2];
                if (file->flags & MODEL_FLAG_CACHED_ANIMATIONS) {
                    work.cacheSlots[0] = 0;
                    work.cacheSlots[1] = 1;
                    work.cachedMoves[0] = channel->cachedMoves[channel->cacheSlots[i]];
                    work.cachedMoves[1] = channel->cachedMoves[2 + channel->cacheSlots[i + 2]];
                } else {
                    work.cacheSlots[0] = channel->cacheSlots[i];
                    work.cacheSlots[1] = channel->cacheSlots[i + 2];
                }
                work.eventCountdown = slotEvent;
                modelAnimUpdateChannels(file, &work, 2);
                modelAnimBuildJointMatrices(&jointWorkspace, rootTransform, &work, (const ModelBone*)file->jointData,
                                            file->jointCount, gModelJointAdjustments.entries, flags, blendMask);
                if (blendMask != 0) {
                    outFlags |= 1 << i;
                }
            }
        }
        if ((channel->eventStates[0] == 0 && channel->eventStates[1] == 0) || outFlags != 0) {
            slotCount = 1;
            if (channel->eventCountdown != 0) {
                slotCount = 2;
            }
            work.cachedMoves[0] = channel->cachedMoves[0];
            work.cachedMoves[1] = channel->cachedMoves[1];
            work.cachedMoves[2] = channel->cachedMoves[2];
            work.cachedMoves[3] = channel->cachedMoves[3];
            j = 0;
            while (j < slotCount) {
                work.cacheSlots[j] = channel->cacheSlots[j];
                work.frameTypes[j] = channel->frameTypes[j];
                work.frameLengths[j] = channel->frameLengths[j];
                work.framePhases[j] = channel->framePhases[j];
                work.frameData[j] = channel->frameData[j];
                j++;
            }
            work.eventCountdown = channel->eventCountdown;
            modelAnimUpdateChannels(file, &work, slotCount);
            if (slotCount < 2) {
                work.cacheSlots[1] = work.cacheSlots[0];
                work.frameTypes[1] = work.frameTypes[0];
                work.frameLengths[1] = work.frameLengths[0];
                work.framePhases[1] = work.framePhases[0];
                work.frameData[1] = work.frameData[0];
                work.frameStreamCursors[1] = work.frameStreamCursors[0];
                work.frameStreamStrides[1] = work.frameStreamStrides[0];
            }
            ctrlFlags = channel->moveControlFlags;
            if (ctrlFlags & 1) {
                outFlags |= 0x10;
            }
            if (ctrlFlags & 4) {
                outFlags |= 0x20;
            }
            modelAnimBuildJointMatrices(&jointWorkspace, rootTransform, &work, (const ModelBone*)file->jointData,
                                        file->jointCount, gModelJointAdjustments.entries, flags, outFlags);
        }
    }
}

void* ObjAnim_LoadCachedMove(int animId, int moveIndex, ObjAnimCachedMove* cache, ObjAnimDef* animDef) {
    void* out = NULL;
    animationLoad(&out, animId, moveIndex, cache, animDef);
    return out;
}

void modelAnimResetState(ObjModel* model, ObjAnimState* channel) {
    ModelFileHeader* file;
    ObjAnimMoveData* move;
    f32 f;

    channel->moveCacheSlot = 0;
    channel->eventStep = 0;
    channel->eventCountdown = 0;
    channel->eventState = 0;
    channel->prevEventState = 0;
    f = 0.0f;
    channel->frameStep = f;
    channel->framePhase = f;
    channel->frameLength = f;
    channel->frameType = 0;
    file = model->file;
    if (file->animationCount != 0) {
        if (file->flags & MODEL_FLAG_CACHED_ANIMATIONS) {
            modelLoadInitialMove(file, channel->moveCache[0]);
            modelLoadInitialMove(file, channel->moveCache[1]);
            modelLoadInitialMove(file, channel->blendMoveCache[0]);
            modelLoadInitialMove(file, channel->blendMoveCache[1]);
            channel->moveCacheSlot = 0;
            move = &channel->moveCache[channel->moveCacheSlot]->moveData;
        } else {
            move = file->moveData[channel->moveCacheSlot];
        }
        channel->moveFrameData = (ObjAnimFrameHeader*)move->frameCommands;
        channel->frameType = (s8)((u8)move->frameControl & 0xf0);
        channel->frameLength = (f32)channel->moveFrameData->frameCount;
        if (channel->frameType == 0) {
            channel->frameLength -= 1.0f;
        }
        channel->prevFrameType = channel->frameType;
        channel->prevMoveFrameData = channel->moveFrameData;
        channel->prevMoveCacheSlot = channel->moveCacheSlot;
        channel->prevFramePhase = channel->framePhase;
        channel->prevFrameLength = channel->frameLength;
        channel->savedFrameStep = channel->frameStep;
        channel->blendFrameData = channel->moveFrameData;
        channel->blendCacheSlot = channel->moveCacheSlot;
        channel->prevBlendFrameData = channel->moveFrameData;
        channel->prevBlendCacheSlot = channel->moveCacheSlot;
    }
}
int modelLoadAnimations(ModelFileHeader* file, int resourceId, u8* bufferCursor) {
    int modelAnimOffset;
    int modelId = resourceId;
    ModelAnimationOffsetScratch* offsetTable;
    int modelAnimBytes;
    int animationOffset;
    int groupSlot;
    int i;
    int animIdx;
    int bufferBytes;
    int animId;
    int amapOffset;
    int cacheIndex;
    ObjAnimMoveData* cacheEntry;
    int unusedSize;
    int animationBytes;
    ObjAnimMoveData* animation;
    ObjAnimMoveData* loadedAnimation;
    u8 newRefCount;

    bufferBytes = 0;
    offsetTable = (ModelAnimationOffsetScratch*)gModelAnimOffsetTable;
    fileLoadToBufferOffset(MLDF_FILEID_MODANIM_TAB, offsetTable->modelAnimationOffsets, (modelId & ~1) << 1,
                           sizeof(offsetTable->modelAnimationOffsets));
    modelAnimOffset = offsetTable->modelAnimationOffsets[modelId & 1];
    if (file->animationCount == 0) {
        return 0;
    }
    modelAnimBytes = (file->animationCount << 1) + 8;
    if (modelAnimBytes > (int)sizeof(((ModelResourceScratch*)0)->ids)) {
        debugPrintf(sModelAnimationBufferOverflowWarning, modelAnimBytes);
    }
    fileLoadToBufferOffset(MLDF_FILEID_AMAP_TAB, gModelAnimOffsetTable, (modelId & ~3) << 2,
                           sizeof(((ModelAnimationOffsetScratch*)0)->animationMapOffsets));
    file->animationDataFileOffset = gModelAnimOffsetTable[modelId & 3];
    amapOffset = gModelAnimOffsetTable[modelId & 3];
    modelId = gModelAnimOffsetTable[(modelId & 3) + 1] - amapOffset;
    if (file->flags & MODEL_FLAG_CACHED_ANIMATIONS) {
        file->animationHeaderBuffer = bufferCursor;
        while (modelAnimBytes & 7) {
            modelAnimBytes++;
        }
        bufferBytes = modelAnimBytes;
        bufferCursor += modelAnimBytes;
        fileLoadToBufferOffset(MLDF_FILEID_MODANIM_BIN, file->animationHeaderBuffer, modelAnimOffset, modelAnimBytes);
        fhSwapU16Array(file->animationHeaderBuffer, (u32)modelAnimBytes >> 1);
    } else {
        fileLoadToBufferOffset(MLDF_FILEID_MODANIM_BIN, gModelResourceBuffer, modelAnimOffset, modelAnimBytes);
        fhSwapU16Array(gModelResourceBuffer, (u32)modelAnimBytes >> 1);
        file->animationHeaderBuffer = (u8*)gModelResourceBuffer;
    }
    groupSlot = 0;
    file->animGroupBaseIndices[groupSlot++] = 0;
    i = 0;
    for (; i < (int)file->animationCount; i++) {
        if (file->cachedAnimIds[i] == OBJANIM_MISSING_MOVE_ID) {
            file->animGroupBaseIndices[groupSlot++] = (s16)(i + 1);
        }
    }
    if ((file->flags & MODEL_FLAG_CACHED_ANIMATIONS) == 0) {
        file->animationHeaderBuffer = NULL;
        file->moveData = (ObjAnimMoveData**)bufferCursor;
        bufferCursor += file->animationCount * (int)sizeof(ObjAnimMoveData*);
        bufferBytes += file->animationCount * (int)sizeof(ObjAnimMoveData*);
        while (bufferBytes & 7) {
            bufferCursor++;
            bufferBytes++;
        }
        file->animationDataSection = bufferCursor;
        fileLoadToBufferOffset(MLDF_FILEID_AMAP_BIN, file->animationDataSection, file->animationDataFileOffset,
                               modelId);
        animIdx = 0;
        do {
            animId = gModelResourceBuffer[animIdx];
            if (animId != OBJANIM_MISSING_MOVE_ID) {
                if ((getLoadedFileFlags(0) & LOADED_FILE_FLAG_PI_LOCKED) && file->modelId != 1 && file->modelId != 3) {
                    loadedAnimation = 0;
                } else {
                    if (ModelList_getHeader(gModelAnimCacheList, animId, &animation) == 0) {
                        animationOffset = gModelAnimDataOffsetTable[animId];
                        loadAndDecompressDataFile(MLDF_FILEID_ANIM_BIN_A, 0, animationOffset, 0, &animationBytes,
                                                  animId, 1);
                        animation = mmAlloc(animationBytes, 10, 0);
                        loadAndDecompressDataFile(MLDF_FILEID_ANIM_BIN_A, animation, animationOffset, animationBytes,
                                                  &unusedSize, animId, 0);
                        animation->refCount = 1;
                        modelInitModelList(gModelAnimCacheList, animId, &animation);
                    } else {
                        animation->refCount += 1;
                    }
                    loadedAnimation = animation;
                }
                file->moveData[animIdx] = loadedAnimation;
                if (file->moveData[animIdx] == 0) {
                    int relIdx;

                    relIdx = 0;
                    for (; relIdx < animIdx; relIdx++) {
                        cacheEntry = file->moveData[relIdx];
                        if (cacheEntry != 0) {
                            newRefCount = (cacheEntry->refCount -= 1);
                            if ((s8)newRefCount <= 0) {
                                model_findIdxInModelList(gModelAnimCacheList, &cacheEntry, &cacheIndex);
                                model_adjustModelList(gModelAnimCacheList, cacheIndex);
                                mm_free(cacheEntry);
                            }
                        }
                    }
                    file->moveData = NULL;
                    return 1;
                }
            } else {
                file->moveData[animIdx] = NULL;
            }
            animIdx++;
        } while (animIdx < (int)file->animationCount);
    } else {
        file->moveData = NULL;
    }
    return 0;
}
int modelGetAmapSize(int modelId, int amapFlag, int animCount) {
    int amapSize;
    int totalSize;
    int index;

    totalSize = 0;
    if (amapFlag != 0) {
        totalSize += animCount * 2 + 8;
        while (totalSize & 7) {
            totalSize++;
        }
    } else {
        totalSize += animCount * (int)sizeof(u8*);
        while (totalSize & 7) {
            totalSize++;
        }
        index = modelId & 3;
        fileLoadToBufferOffset(MLDF_FILEID_AMAP_TAB, gModelAnimOffsetTable, (modelId & ~3) << 2,
                               sizeof(((ModelAnimationOffsetScratch*)0)->animationMapOffsets));
        amapSize = gModelAnimOffsetTable[index + 1] - gModelAnimOffsetTable[index];
        totalSize += amapSize;
    }
    return totalSize;
}

/* Byte budgets for the contiguous per-instance allocation. The word at +8
 * is neither written nor read by the retail sizing/layout pair. */
typedef struct ModelInstanceSizes {
    int geometryBytes;
    int hitSphereBytes;
    u8 unused08[4];
    int moveCacheBytes;
    int stateBytes;
    int moveCacheSlotBytes;
    int jointMatrixBytes;
} ModelInstanceSizes;

STATIC_ASSERT(sizeof(ModelInstanceSizes) == 0x1C);
STATIC_ASSERT(offsetof(ModelInstanceSizes, geometryBytes) == 0x00);
STATIC_ASSERT(offsetof(ModelInstanceSizes, hitSphereBytes) == 0x04);
STATIC_ASSERT(offsetof(ModelInstanceSizes, moveCacheBytes) == 0x0C);
STATIC_ASSERT(offsetof(ModelInstanceSizes, stateBytes) == 0x10);
STATIC_ASSERT(offsetof(ModelInstanceSizes, moveCacheSlotBytes) == 0x14);
STATIC_ASSERT(offsetof(ModelInstanceSizes, jointMatrixBytes) == 0x18);

int modelLoad_calcSizes(ModelFileHeader* file, int flags, ModelInstanceSizes* sizes, int forceBlendChannels) {
    int total;
    int chunkBytes;

    if (file->animationCount != 0) {
        sizes->jointMatrixBytes =
            ((u32)file->jointCount + (u32)file->extraJointCount) * (2 * sizeof(ObjModelJointMatrix));
    } else {
        sizes->jointMatrixBytes = 2 * sizeof(ObjModelJointMatrix);
    }
    if (file->morphTargetCount != 0 || file->vertexAnimEntries != 0 ||
        (file->flags & MODEL_FLAG_DYNAMIC_VERTEX_BUFFERS) != 0) {
        sizes->geometryBytes = (u32)file->vertexCount * (2 * sizeof(Vec3s)) + 0x60;
    } else {
        sizes->geometryBytes = 0;
    }
    if (file->normalAnimEntries != 0) {
        int normalStride;
        if (file->flags24 & MODEL_FLAGS24_NBT_NORMALS) {
            normalStride = sizeof(ModelNormalTriplet);
        } else {
            normalStride = sizeof(ModelPackedNormal);
        }
        sizes->geometryBytes += file->normalCount * normalStride + 0x40;
    }
    {
        int hitSphereBytes = file->hitVolumeCount * sizeof(ObjModelHitSphere);
        sizes->hitSphereBytes = hitSphereBytes << 1;
    }
    sizes->moveCacheBytes = 0;
    if ((file->flags & MODEL_FLAG_CACHED_ANIMATIONS) != 0) {
        sizes->moveCacheSlotBytes = file->animationCacheSize;
        while ((sizes->moveCacheSlotBytes & 7) != 0) {
            sizes->moveCacheSlotBytes++;
        }
        sizes->moveCacheBytes = sizes->moveCacheSlotBytes << 2;
    }
    sizes->stateBytes = (int)sizeof(ObjAnimState);
    if ((flags & 0x80) != 0) {
        sizes->stateBytes = sizes->stateBytes << 1;
        sizes->moveCacheBytes = sizes->moveCacheBytes << 1;
    }
    if (file->morphTargetCount != 0 || forceBlendChannels != 0) {
        sizes->stateBytes = sizes->stateBytes + sizeof(ObjModelBlendChannel) * 3;
        total = sizes->moveCacheBytes + sizes->stateBytes + (int)sizeof(ObjModel);
        total = (sizes->jointMatrixBytes + sizes->hitSphereBytes + 8) + total;
    } else {
        total = sizes->stateBytes + (int)sizeof(ObjModel);
        total = (sizes->moveCacheBytes + sizes->jointMatrixBytes + sizes->hitSphereBytes + 8) + total;
    }
    total += sizes->geometryBytes;
    if (file->jointData != 0 && file->jointCount != 0 && file->jointCollisionRadii != 0) {
        total = ((u32)file->jointCount << 1) + (((u32)file->jointCount * 7) << 2) + (int)sizeof(ModelJointWork) + total;
    }
    if (file->vertexAnimEntries != 0) {
        chunkBytes = (u32)file->vertexAnimJob.chunkCount * sizeof(s32);
        total = chunkBytes + total;
        total += 4;
    }
    if (file->normalAnimEntries != 0) {
        chunkBytes = (u32)file->normalAnimJob.chunkCount * sizeof(u8*);
        total = chunkBytes + total;
        total += 8;
    }
    total += (u32)file->renderOpCount * (int)sizeof(ModelRenderOpTextureRefs);
    if ((flags & 0x8000) != 0) {
        total += (int)sizeof(GroundShadowQuad);
    }
    return (int)roundUpTo32(((total + 0x2f) & ~0xf) + 0x10);
}

static inline int modelGetJointMatrixCount(const ObjModel* model) {
    const ModelFileHeader* file = model->file;

    if (file->jointCount != 0) {
        return file->jointCount + file->extraJointCount;
    }
    return 1;
}

static inline void* modelGetBoneMtx(ObjModel* model, int idx) {
    int joint = idx;
    u8* base;

    if (joint >= modelGetJointMatrixCount(model)) {
        joint = 0;
    }
    base = model->jointMatrices[model->bufferFlags & 1];
    return base + joint * sizeof(ObjModelJointMatrix);
}

ObjModel* modelLoad_layoutBuffers(ModelFileHeader* file, int flags, int firstInstance, void* buffer) {
    int hitVolumeCount;
    ObjModel* model;
    ModelInstanceSizes sizes;
    u8* cursor;
    u8* bufferEnd;
    int normalStride;
    u8* destination;
    int renderOpIndex;
    ObjAnimState* state;
    ObjModelBlendChannel* blend;
    f32 zero;

    destination = buffer;
    if (file == NULL) {
        return NULL;
    }
    modelLoad_calcSizes(file, flags, &sizes, 0);
    model = (ObjModel*)destination;
    cursor = (u8*)roundUpTo32((size_t)destination + sizeof(ObjModel));
    ((ObjModel*)destination)->jointMatrices[0] = cursor;
    cursor += sizes.jointMatrixBytes >> 1;
    ((ObjModel*)destination)->jointMatrices[1] = cursor;
    cursor += sizes.jointMatrixBytes >> 1;
    ((ObjModel*)destination)->curMtxBuf = ((ObjModel*)destination)->jointMatrices[0];
    if (file->morphTargetCount != 0 || file->vertexAnimEntries != NULL ||
        (file->flags & MODEL_FLAG_DYNAMIC_VERTEX_BUFFERS)) {
        cursor = (u8*)roundUpTo32((size_t)cursor);
        model->vtxBuf[0] = cursor;
        cursor = (u8*)roundUpTo32((size_t)cursor + file->vertexCount * sizeof(Vec3s));
        model->vtxBuf[1] = cursor;
        bufferEnd = cursor + file->vertexCount * sizeof(Vec3s);
        memcpy(model->vtxBuf[0], file->vertices, file->vertexCount * sizeof(Vec3s));
        DCFlushRange(model->vtxBuf[0], file->vertexCount * sizeof(Vec3s));
        memcpy(model->vtxBuf[1], file->vertices, file->vertexCount * sizeof(Vec3s));
        DCFlushRange(model->vtxBuf[1], file->vertexCount * sizeof(Vec3s));
        cursor = (u8*)roundUpTo32((size_t)bufferEnd);
    } else {
        bufferEnd = file->vertices;
        ((ObjModel*)destination)->vtxBuf[1] = bufferEnd;
        model->vtxBuf[0] = bufferEnd;
    }
    if (file->normalAnimEntries != NULL) {
        if (file->flags24 & MODEL_FLAGS24_NBT_NORMALS) {
            normalStride = sizeof(ModelNormalTriplet);
        } else {
            normalStride = sizeof(ModelPackedNormal);
        }
        cursor = (u8*)roundUpTo32((size_t)cursor);
        model->normalBuf = cursor;
        bufferEnd = cursor + file->normalCount * normalStride;
        memcpy(model->normalBuf, file->normals, file->normalCount * normalStride);
        DCFlushRange(model->normalBuf, normalStride * file->normalCount);
        cursor = (u8*)roundUpTo32((size_t)bufferEnd);
    } else {
        model->normalBuf = file->normals;
    }
    cursor = (u8*)roundUpTo8((size_t)cursor);
    model->animStateA = (ObjAnimState*)cursor;
    cursor += sizeof(ObjAnimState);
    if (flags & 0x80) {
        model->animStateB = (ObjAnimState*)cursor;
        cursor += sizeof(ObjAnimState);
    }
    if (file->flags & MODEL_FLAG_CACHED_ANIMATIONS) {
        cursor = (u8*)roundUpTo8((size_t)cursor);
        state = model->animStateA;
        state->moveCache[0] = (ObjAnimCachedMove*)cursor;
        cursor += sizes.moveCacheSlotBytes;
        state->moveCache[1] = (ObjAnimCachedMove*)cursor;
        cursor += sizes.moveCacheSlotBytes;
        state->blendMoveCache[0] = (ObjAnimCachedMove*)cursor;
        cursor += sizes.moveCacheSlotBytes;
        state->blendMoveCache[1] = (ObjAnimCachedMove*)cursor;
        cursor += sizes.moveCacheSlotBytes;
        state = model->animStateB;
        if (state != NULL) {
            state->moveCache[0] = (ObjAnimCachedMove*)cursor;
            cursor += sizes.moveCacheSlotBytes;
            state->moveCache[1] = (ObjAnimCachedMove*)cursor;
            cursor += sizes.moveCacheSlotBytes;
            state->blendMoveCache[0] = (ObjAnimCachedMove*)cursor;
            cursor += sizes.moveCacheSlotBytes;
            state->blendMoveCache[1] = (ObjAnimCachedMove*)cursor;
            cursor += sizes.moveCacheSlotBytes;
        }
    }
    if (file->morphTargetCount != 0) {
        cursor = (u8*)roundUpTo8((size_t)cursor);
        model->blendChannels = (ObjModelBlendChannel*)cursor;
        cursor += sizeof(ObjModelBlendChannel) * 3;
        blend = model->blendChannels;
        blend->morphTargetA = -1;
        blend->morphTargetB = -1;
        zero = 0.0f;
        blend->weight = zero;
        blend->previousWeight = zero;
        blend->weightRate = zero;
        blend = model->blendChannels;
        blend[1].morphTargetA = -1;
        blend[1].morphTargetB = -1;
        blend[1].weight = zero;
        blend[1].previousWeight = zero;
        blend[1].weightRate = zero;
        blend = model->blendChannels;
        blend[2].morphTargetA = -1;
        blend[2].morphTargetB = -1;
        blend[2].weight = zero;
        blend[2].previousWeight = zero;
        blend[2].weightRate = zero;
    }
    if (sizes.hitSphereBytes > 0) {
        cursor = (u8*)roundUpTo4((size_t)cursor);
        model->hitVolumeSphereBuffers[0] = cursor;
        hitVolumeCount = file->hitVolumeCount;
        cursor += hitVolumeCount * sizeof(ObjModelHitSphere);
        model->hitVolumeSphereBuffers[1] = cursor;
        cursor += file->hitVolumeCount * sizeof(ObjModelHitSphere);
        model->activeHitVolumeSpheres = model->hitVolumeSphereBuffers[0];
    }
    if (file->jointData != NULL && file->jointCount != 0 && file->jointCollisionRadii != NULL &&
        file->jointCollisionLengthScales != NULL) {
        cursor = (u8*)roundUpTo8((size_t)cursor);
        model->skeletonJointData = (ModelJointWork*)cursor;
        cursor += sizeof(ModelJointWork);
        model->skeletonJointData->jointPositions = (Vec*)cursor;
        cursor += file->jointCount * sizeof(Vec);
        model->skeletonJointData->jointRadii = (f32*)cursor;
        cursor += file->jointCount * sizeof(f32);
        model->skeletonJointData->radiiSq = (f32*)cursor;
        cursor += file->jointCount * sizeof(f32);
        model->skeletonJointData->jointLengths = (f32*)cursor;
        cursor += file->jointCount * sizeof(f32);
        model->skeletonJointData->jointCullDistances = (f32*)cursor;
        cursor += file->jointCount * sizeof(f32);
        model->skeletonJointData->touchedJoints = cursor;
        cursor += file->jointCount;
    } else {
        model->skeletonJointData = NULL;
    }
    if (file->vertexAnimEntries != NULL) {
        cursor = (u8*)roundUpTo4((size_t)cursor);
        model->vertexAnimOffsets = (s32*)cursor;
        cursor += file->vertexAnimJob.chunkCount * sizeof(*model->vertexAnimOffsets);
    }
    if (file->normalAnimEntries != NULL) {
        cursor = (u8*)roundUpTo8((size_t)cursor);
        model->normalAnimOutputs = (u8**)cursor;
        cursor += file->normalAnimJob.chunkCount * sizeof(*model->normalAnimOutputs);
    }
    cursor = (u8*)roundUpTo8((size_t)cursor);
    model->textureRefs = (ModelRenderOpTextureRefs*)cursor;
    cursor += file->renderOpCount * sizeof(ModelRenderOpTextureRefs);
    renderOpIndex = 0;
    for (; renderOpIndex < (int)file->renderOpCount; renderOpIndex++) {
        model->textureRefs[renderOpIndex].swapSelector = 0;
    }
    if (flags & 0x8000) {
        cursor = (u8*)alignUp2((size_t)cursor);
        model->groundShadowQuad = (GroundShadowQuad*)cursor;
        model->groundShadowQuad->status = 0;
    }
    model->renderAttachment = NULL;
    model->file = file;
    model->vtxBufDirty = 0;
    return model;
}

static void modelChainUpdateNodesPassive(ObjModel* model, ModelFileHeader* file, ObjModelChain* chain,
                                         ObjModelChainEntry* entry) {
    Mtx tmp;
    Mtx mt;
    Vec target;
    Vec work;
    Vec out;
    Vec dir2;
    Vec dir1;
    Vec axis;
    int nextIdx;
    int i;
    int idx;
    MtxPtr m;
    f32 dot;

    idx = ((ModelBone*)file->jointData)[entry->desc->jointIndices[0]].parent;
    PSMTXCopy(modelGetBoneMtx(model, idx), tmp);
    m = modelGetBoneMtx(model, entry->desc->jointIndices[0]);
    for (i = 1; i < entry->nodeCount + 1; i++) {
        nextIdx = entry->desc->jointIndices[i];
        PSMTXMultVec(tmp, &entry->nodes[i - 1].localOffset, &out);
        target.x = entry->nodes[i].pos.x + entry->nodes[i].posDelta.x + gMapSavedPlayerOffsetX - playerMapOffsetX;
        target.y = entry->nodes[i].pos.y + entry->nodes[i].posDelta.y;
        target.z = entry->nodes[i].pos.z + entry->nodes[i].posDelta.z + gMapSavedPlayerOffsetZ - playerMapOffsetZ;
        work.x = entry->nodes[i - 1].localOffset.x;
        work.y = entry->nodes[i - 1].localOffset.y;
        work.z = entry->nodes[i - 1].localOffset.z;
        PSVECAdd(&work, &entry->nodes[i].localOffset, &work);
        PSMTXMultVec(tmp, &work, &work);
        PSVECSubtract(&target, &out, &dir1);
        PSVECNormalize(&dir1, &dir1);
        PSVECSubtract(&work, &out, &dir2);
        PSVECNormalize(&dir2, &dir2);
        dot = PSVECDotProduct(&dir2, &dir1);
        if (dot < 0.999f && dot > -0.999f) {
            if (dot < 1.0f && dot > -1.0f) {
                PSVECCrossProduct(&dir2, &dir1, &axis);
                if (dot < -1.0f) {
                    dot = -1.0f;
                } else {
                    f32 sub = 1.0f - dot;
                    dot = sub * chain->stiffness + dot;
                }
                PSMTXTranspose(tmp, mt);
                PSMTXMultVecSR(mt, &axis, &axis);
                PSMTXRotAxisRad(m, &axis, acosf(dot));
            } else {
                PSMTXIdentity(m);
            }
        }
        PSMTXConcat(tmp, m, m);
        m[0][3] = out.x;
        m[1][3] = out.y;
        m[2][3] = out.z;
        PSMTXCopy(m, tmp);
        work.x = entry->nodes[i].localOffset.x;
        work.y = entry->nodes[i].localOffset.y;
        work.z = entry->nodes[i].localOffset.z;
        PSMTXMultVec(m, &work, &work);
        PSMTXCopy(m, entry->nodes[i - 1].mtx);
        if (i < entry->nodeCount) {
            m = modelGetBoneMtx(model, nextIdx);
        }
    }
}
static void modelChainUpdateNodes(ObjModel* model, ModelFileHeader* file, ObjModelChain* chain,
                                  ObjModelChainEntry* entry, ObjModelChainUpdateCallback callback, int callbackArg) {
    Mtx tmp;
    Mtx mt;
    Vec target;
    Vec work;
    Vec out;
    Vec dir2;
    Vec dir1;
    Vec axis;
    int nextIdx;
    int i;
    int idx;
    MtxPtr m;
    f32 dot;

    idx = ((ModelBone*)file->jointData)[entry->desc->jointIndices[0]].parent;
    PSMTXCopy(modelGetBoneMtx(model, idx), tmp);
    m = modelGetBoneMtx(model, entry->desc->jointIndices[0]);
    for (i = 1; i < entry->nodeCount + 1; i++) {
        nextIdx = entry->desc->jointIndices[i];
        PSMTXMultVec(tmp, &entry->nodes[i - 1].localOffset, &out);
        target.x = entry->nodes[i].pos.x + entry->nodes[i].posDelta.x + gMapSavedPlayerOffsetX - playerMapOffsetX;
        target.y = entry->nodes[i].pos.y + entry->nodes[i].posDelta.y;
        target.z = entry->nodes[i].pos.z + entry->nodes[i].posDelta.z + gMapSavedPlayerOffsetZ - playerMapOffsetZ;
        work.x = entry->nodes[i - 1].localOffset.x;
        work.y = entry->nodes[i - 1].localOffset.y;
        work.z = entry->nodes[i - 1].localOffset.z;
        if (callback != NULL) {
            callback(file, model, (f32*)&work, callbackArg, i, chain->phase);
        }
        PSVECAdd(&work, &entry->nodes[i].localOffset, &work);
        PSMTXMultVec(tmp, &work, &work);
        PSVECSubtract(&target, &out, &dir1);
        PSVECNormalize(&dir1, &dir1);
        PSVECSubtract(&work, &out, &dir2);
        PSVECNormalize(&dir2, &dir2);
        dot = PSVECDotProduct(&dir2, &dir1);
        if (dot < 0.999f && dot > -0.999f) {
            PSVECCrossProduct(&dir2, &dir1, &axis);
            if (dot < -1.0f) {
                dot = -1.0f;
            } else {
                f32 sub = 1.0f - dot;
                dot = sub * chain->stiffness + dot;
            }
            PSMTXTranspose(tmp, mt);
            PSMTXMultVecSR(mt, &axis, &axis);
            PSMTXRotAxisRad(m, &axis, acosf(dot));
        } else {
            PSMTXIdentity(m);
        }
        PSMTXConcat(tmp, m, m);
        m[0][3] = out.x;
        m[1][3] = out.y;
        m[2][3] = out.z;
        PSMTXCopy(m, tmp);
        work.x = entry->nodes[i].localOffset.x;
        work.y = entry->nodes[i].localOffset.y;
        work.z = entry->nodes[i].localOffset.z;
        PSMTXMultVec(m, &work, &work);
        PSMTXCopy(m, entry->nodes[i - 1].mtx);
        if (i < entry->nodeCount) {
            m = modelGetBoneMtx(model, nextIdx);
        }
        entry->nodes[i].posDelta.x = work.x - (gMapSavedPlayerOffsetX + entry->nodes[i].pos.x - playerMapOffsetX);
        entry->nodes[i].posDelta.y = work.y - entry->nodes[i].pos.y;
        entry->nodes[i].posDelta.z = work.z - (gMapSavedPlayerOffsetZ + entry->nodes[i].pos.z - playerMapOffsetZ);
        entry->nodes[i].pos.x = work.x;
        entry->nodes[i].pos.y = work.y;
        entry->nodes[i].pos.z = work.z;
    }
}
static void modelChainApplyDampingAndJitter(ObjModel* model, ModelFileHeader* unused, ObjModelChain* chain,
                                            ObjModelChainEntry* entry) {
    Vec vec;
    int modelIndex;
    ModelFileHeader* hdr;
    u32 count;
    int total;
    ObjModelJointMatrix* jointMtx;
    f32 dot;
    f32 scaled;
    f32 amp;
    int i;

    modelIndex = 0;
    hdr = model->file;
    count = hdr->jointCount;
    if (count != 0) {
        total = count + hdr->extraJointCount;
    } else {
        total = 1;
    }
    if (modelIndex >= total) {
        modelIndex = 0;
    }
    jointMtx = &((ObjModelJointMatrix*)model->jointMatrices[model->bufferFlags & 1])[modelIndex];
    vec.x = jointMtx->row2[0];
    vec.y = jointMtx->row2[1];
    vec.z = jointMtx->row2[2];
    dot = PSVECDotProduct(&vec, &gModelJitterAxis);
    if (dot < 0.0f) {
        dot = 0.0f;
    }
    scaled = gModelChainJitterScale * (1.2f - dot);
    amp = 0.01f * randomGetRange((int)(75.0f * scaled), (int)(100.0f * scaled));
    i = 0;
    while (i < entry->nodeCount + 1) {
        ObjModelChainNode* node = &entry->nodes[i];
        node->posDelta.x = node->posDelta.x * chain->damping + gModelJitterAxis.x * amp;
        node->posDelta.y = gModelJitterAxis.y * amp + (node->posDelta.y * chain->damping + chain->gravityY);
        node->posDelta.z = node->posDelta.z * chain->damping + gModelJitterAxis.z * amp;
        i++;
    }
}

static void modelChainInitNodesFromJoints(ObjModel* model, ModelFileHeader* file, ObjModelChainEntry* entry) {
    int i;

    i = 0;
    for (; i < entry->nodeCount; i++) {
        int jointIdx = entry->desc->jointIndices[i];
        ObjModelChainNode* node = &entry->nodes[i];
        node->localOffset.x = ((ModelBone*)file->jointData)[jointIdx].head[0];
        node->localOffset.y = ((ModelBone*)file->jointData)[jointIdx].head[1];
        node->localOffset.z = ((ModelBone*)file->jointData)[jointIdx].head[2];

        node->pos.x = ((ObjModelJointMatrix*)modelGetBoneMtx(model, jointIdx))->translationX;
        node->pos.y = ((ObjModelJointMatrix*)modelGetBoneMtx(model, jointIdx))->translationY;
        node->pos.z = ((ObjModelJointMatrix*)modelGetBoneMtx(model, jointIdx))->translationZ;
    }
    {
        int lastJointIdx;
        ObjModelChainNode* lastNode = &entry->nodes[i];
        f32 zero = 0.0f;

        lastNode->localOffset.x = zero;
        lastNode->localOffset.y = zero;
        lastNode->localOffset.z = 100.0f;
        {
            s32* jointIdxArr = entry->desc->jointIndices;
            lastJointIdx = jointIdxArr[entry->nodeCount - 1];
        }
        PSMTXMultVec(modelGetBoneMtx(model, lastJointIdx), &lastNode->localOffset, &lastNode->pos);
    }
}

void ObjModelChain_Update(ObjModel* model, ModelFileHeader* file, ObjModelChain* chain,
                          ObjModelChainUpdateCallback callback) {
    int i;

    if (chain->enabled != 0) {
        i = 0;
        for (; i < chain->count; i++) {
            if (chain->firstUpdateDone == 0) {
                modelChainInitNodesFromJoints(model, file, &chain->entries[i]);
            }
            if (getHudHiddenFrameCount() == 0) {
                modelChainApplyDampingAndJitter(model, file, chain, &chain->entries[i]);
                modelChainUpdateNodes(model, file, chain, &chain->entries[i], callback, i);
            } else {
                modelChainUpdateNodesPassive(model, file, chain, &chain->entries[i]);
            }
        }
        chain->updatedThisFrame = 1;
        chain->firstUpdateDone = 1;
    }
}

void ObjModelChain_SetEnabled(ObjModelChain* chain, u8 enabled) {
    chain->enabled = enabled;
}
void ObjModelChain_SetOrigin(ObjModelChain* chain, f32 x, f32 y, f32 z) {
    chain->stiffness = x;
    chain->damping = y;
    chain->gravityY = z;
}
void ObjModelChain_ResetFirstUpdate(ObjModelChain* chain) {
    chain->firstUpdateDone = 0;
}

void ObjModelChain_AdvancePhase(ObjModelChain* chain) {
    chain->updatedThisFrame = 0;
    chain->phase += timeDelta;
    if (chain->phase > 1000.0f) {
        chain->phase -= 1000.0f;
    }
}

void ObjModelChain_Free(ObjModelChain* chain) {
    int i;
    for (i = 0; i < chain->count; i++) {
        mm_free(chain->entries[i].nodes);
    }
    mm_free(chain->entries);
    mm_free(chain);
}

ObjModelChain* ObjModelChain_Alloc(void* models, int count) {
    ObjModelChainDesc** desc;
    int off;
    ObjModelChain* state;
    int i;

    state = mmAlloc(sizeof(ObjModelChain), 0x1a, 0);
    state->count = count;
    state->firstUpdateDone = 0;
    state->updatedThisFrame = 0;
    state->entries = mmAlloc(count * sizeof(ObjModelChainEntry), 0x1a, 0);
    i = 0;
    desc = models;
    off = 0;
    for (; i < count; i++) {
        ((ObjModelChainEntry*)((u8*)state->entries + off))->desc = *desc;
        ((ObjModelChainEntry*)((u8*)state->entries + off))->nodeCount = (*desc)->nodeCount;
        ((ObjModelChainEntry*)((u8*)state->entries + off))->nodes = mmAlloc(
            (((ObjModelChainEntry*)((u8*)state->entries + off))->nodeCount + 1) * sizeof(ObjModelChainNode), 0x1a, 0);
        desc++;
        off += sizeof(ObjModelChainEntry);
    }
    state->stiffness = 0.12f;
    state->damping = 0.675f;
    state->gravityY = -0.15f;
    state->phase = 0.0f;
    state->enabled = 1;
    return state;
}

void Model_GetVertexPosition(ModelFileHeader* model, int vertexIndex, f32* out) {
    s16* vertex;

    vertex = (s16*)(model->vertices + vertexIndex * 6);
    {
        s16 vx = fhReadBES16(vertex);
        s16 vy = fhReadBES16(vertex + 1);
        s16 vz = fhReadBES16(vertex + 2);
        if ((model->flags & MODEL_FLAG_INTEGER_VERTEX_COORDS) != 0) {
            out[0] = vx;
            out[1] = vy;
            out[2] = vz;
        } else {
            out[0] = vx / 256.0f;
            out[1] = vy / 256.0f;
            out[2] = vz / 256.0f;
        }
    }
}

int loadModelAndAnimTabs(void) {
    int* p = getCurrentDataFile(MLDF_FILEID_MODELS_TAB_A);
    if (p == NULL) {
        return 0;
    }
    gModelTabEntryCount = 0;
    while (*p != -1) {
        p++;
        gModelTabEntryCount++;
    }
    gModelTabEntryCount--;
    gModelAnimDataOffsetTable = getCurrentDataFile(MLDF_FILEID_ANIM_TAB_A);
    if (gModelAnimDataOffsetTable == NULL) {
        return 0;
    }
    lbl_803DCB58 = 0;
    return 1;
}

/* Double-buffered DMA-cache vertex transform: stream vtxCount verts through a
   two-slot scratch cache (0x2000 apart, transform output at +0x1000), copying
   worker chunks in via copyToCache while the previous chunk is being processed,
   then writing transformed verts (6 bytes each) back to dstVtx. */
void modelBlendMorphTargets(u8* srcVtx, u8* dstVtx, u16 vtxCount, u16* targetA, u16* targetB, int blendScale) {
    u16 vtxPos;
    u16 chunk;
    u16 cacheBlocks;
    u16 nextChunk;
    u16 nextCacheBlocks;
    u16 bufIdx;
    u8* cache;
    u8* out;
    int curBuf;
    u8* in;
    int sync;

    cache = getCache();
    vtxPos = 0;
    if (vtxCount > gModelMorphChunkVertexLimit) {
        chunk = gModelMorphChunkVertexLimit;
    } else {
        chunk = vtxCount;
    }
    cacheBlocks = (u32)(chunk * 6 + 0x1f & 0xffe0) >> 5;
    copyToCache(cache, srcVtx, cacheBlocks);
    bufIdx = 0;
    sync = 0;
    while (vtxCount != 0) {
        vtxCount -= chunk;
        if (vtxCount != 0) {
            if (vtxCount > gModelMorphChunkVertexLimit) {
                nextChunk = gModelMorphChunkVertexLimit;
            } else {
                nextChunk = vtxCount;
            }
            nextCacheBlocks = (u32)(nextChunk * 6 + 0x1f & 0xffe0) >> 5;
            copyToCache(cache + (bufIdx ^ 1) * 0x2000, srcVtx + (vtxPos + gModelMorphChunkVertexLimit) * 6,
                        nextCacheBlocks);
            sync = 1;
        }
        cacheQueueWait(sync);
        curBuf = bufIdx;
        in = cache + curBuf * 0x2000;
        out = in + 0x1000;
        modelBlendMorphTargetChunk(in, out, chunk, &targetA, &targetB, blendScale, vtxPos);
        memcpyToCache(dstVtx + vtxPos * 6, out, cacheBlocks);
        vtxPos += chunk;
        sync = 1;
        bufIdx = curBuf ^ 1;
        chunk = nextChunk;
        cacheBlocks = nextCacheBlocks;
    }
    cacheQueueWait(0);
}

void model_multMtxs(ObjModel* model, f32* worldMtx) {
    ModelFileHeader* file = model->file;
    u32 i;
    for (i = 0; i < file->jointCount; i++) {
        MtxPtr jointMtx = modelGetBoneMtx(model, i);
        PSMTXConcat((MtxPtr)worldMtx, jointMtx, jointMtx);
    }
}
static inline void* modelJointMtxPtr(ObjModel* model, int joint) {
    void* mtx = model->jointMatrices[model->bufferFlags & 1] + joint * sizeof(ObjModelJointMatrix);
    return mtx;
}

void modelInitBoneMtxs(ObjModel* model, f32* outReordered) {
    ModelFileHeader* file = model->file;
    u32 i;
    Mtx skinMtx;

    for (i = 0; i < file->jointCount; i++) {
        int joint = i;
        u8 jointCount = model->file->jointCount;
        MtxPtr jointMtx;
        ModelBone* bone;

        if (joint >= (jointCount != 0 ? jointCount + model->file->extraJointCount : 1)) {
            joint = 0;
        }
        jointMtx = modelJointMtxPtr(model, joint);
        bone = &((ModelBone*)file->jointData)[i];
        PSMTXTrans(skinMtx, -bone->tail[0], -bone->tail[1], -bone->tail[2]);
        PSMTXConcat(jointMtx, skinMtx, skinMtx);
        PSMTXReorder(skinMtx, ((ROMtx*)outReordered)[i]);
    }
}

void modelInitBoneMtxs2(ObjModel* model, f32* worldMtx, f32* outReordered) {
    int boneByteOff;
    ROMtxPtr reorderCursor;
    ModelFileHeader* file;
    u32 i;
    MtxPtr jointMtx;
    ModelBone* bone;
    Mtx transMtx;

    file = model->file;
    if (file->jointCount == 0) {
        u32 cnt;
        int lim;
        int idx;

        idx = 0;
        cnt = file->jointCount;
        if (cnt != 0) {
            lim = cnt + file->extraJointCount;
        } else {
            lim = 1;
        }
        if (lim <= 0) {
            idx = 0;
        }
        jointMtx = (MtxPtr)(model->jointMatrices[model->bufferFlags & 1] + idx * 0x40);
        PSMTXConcat((MtxPtr)worldMtx, jointMtx, jointMtx);
    } else {
        i = 0;
        boneByteOff = 0;
        reorderCursor = (ROMtxPtr)outReordered;
        for (; i < file->jointCount; i++) {
            jointMtx = modelGetBoneMtx(model, i);
            bone = (ModelBone*)(file->jointData + boneByteOff);
            PSMTXTrans(transMtx, -bone->tail[0], -bone->tail[1], -bone->tail[2]);
            PSMTXConcat(jointMtx, transMtx, transMtx);
            PSMTXReorder(transMtx, reorderCursor);
            PSMTXConcat((MtxPtr)worldMtx, jointMtx, jointMtx);
            boneByteOff += 0x1c;
            reorderCursor += 4;
        }
    }
}

typedef struct ModelBlendChannelFlags {
    int values[3];
} ModelBlendChannelFlags;

const ModelBlendChannelFlags sModelBlendChannelActiveInit = {{0, 0, 0}};
const ModelBlendChannelFlags sModelBlendChannelRefreshInit = {{0, 0, 0}};

void ObjModel_ApplyBlendChannels(ObjModel* model) {
    ModelFileHeader* hdr;
    ObjModelBlendChannel* ch;
    int i;
    u16 emptyTarget;
    ModelBlendChannelFlags chanActive = sModelBlendChannelActiveInit;
    ModelBlendChannelFlags chanRefresh = sModelBlendChannelRefreshInit;
    u16* targetA;
    u16* targetB;
    u8* srcVtx;
    u8* dstVtx;
    int refreshBits;

    hdr = model->file;
    if (hdr->morphTargets == NULL) {
        return;
    }
    emptyTarget = fhSwap16((u16)(hdr->vertexCount + 1));
    for (i = 0; i < 3; i++) {
        ch = &model->blendChannels[i];
        if (ch->weight != ch->previousWeight) {
            ch->flags &= ~(BLENDCHAN_FLAG_DIRTY | BLENDCHAN_FLAG_REFRESH_NEXT);
            ch->flags |= BLENDCHAN_FLAG_DIRTY;
        }
        refreshBits = ch->flags & (BLENDCHAN_FLAG_DIRTY | BLENDCHAN_FLAG_REFRESH_NEXT);
        chanRefresh.values[i] = refreshBits;
        if (ch->morphTargetA != -1 || ch->morphTargetB != -1 || refreshBits != 0) {
            chanActive.values[i] = 1;
        }
        if (chanRefresh.values[i] & BLENDCHAN_FLAG_DIRTY) {
            ch->flags &= ~BLENDCHAN_FLAG_DIRTY;
            ch->flags |= BLENDCHAN_FLAG_REFRESH_NEXT;
        } else if (chanRefresh.values[i] & BLENDCHAN_FLAG_REFRESH_NEXT) {
            ch->flags &= ~BLENDCHAN_FLAG_REFRESH_NEXT;
        }
    }
    if (chanActive.values[0] == 0 && chanActive.values[1] == 0 && chanActive.values[2] == 0) {
        return;
    }
    if (chanActive.values[1]) {
        chanActive.values[0] = 0;
    }
    if (chanRefresh.values[2]) {
        chanRefresh.values[0] = 1;
        chanRefresh.values[1] = 1;
    }
    if ((chanActive.values[0] && chanRefresh.values[0]) || (chanActive.values[1] && chanRefresh.values[1])) {
        if (chanActive.values[2]) {
            chanRefresh.values[2] = 1;
        }
    }
    for (i = 0; i < 3; i++) {
        if (chanActive.values[i] && hdr->vertexAnimEntries) {
            chanRefresh.values[i] = 1;
        }
        ch = &model->blendChannels[i];
        if (ch->flags & BLENDCHAN_FLAG_RESET_WEIGHT) {
            ch->flags &= ~BLENDCHAN_FLAG_RESET_WEIGHT;
            ch->weight = 0.0f;
        }
        if (chanActive.values[i] && chanRefresh.values[i]) {
            f32 weight;
            f32 tw;
            f32 eased;

            if (ch->morphTargetA > -1) {
                targetA = hdr->morphTargets[ch->morphTargetA].stream;
            } else {
                targetA = (u16*)&emptyTarget;
            }
            if (ch->morphTargetB > -1) {
                targetB = hdr->morphTargets[ch->morphTargetB].stream;
            } else {
                targetB = (u16*)&emptyTarget;
            }
            if (i == 2) {
                if (chanActive.values[0] == 0 && chanActive.values[1] == 0) {
                    srcVtx = hdr->vertices;
                } else {
                    srcVtx = model->vtxBuf[(model->bufferFlags >> 1) & 1];
                }
            } else {
                srcVtx = hdr->vertices;
            }
            weight = ch->weight;
            if (weight > 1.0f) {
                ch->weight = 1.0f;
            } else if (weight < 0.0f) {
                if (ch->flags & BLENDCHAN_FLAG_ALLOW_NEGATIVE) {
                    if (weight < -1.0f) {
                        ch->weight = -1.0f;
                    }
                } else {
                    ch->weight = 0.0f;
                }
            }
            tw = ch->weight;
            if (tw >= 0.0f) {
                eased = 0.5f * tw + 1.5f * (tw * tw) - tw * (tw * tw);
            } else {
                tw *= -1.0f;
                eased = 0.5f * tw + 1.5f * (tw * tw) - tw * (tw * tw);
                eased *= -1.0f;
            }
            dstVtx = model->vtxBuf[(model->bufferFlags >> 1) & 1];
            modelBlendMorphTargets(srcVtx, dstVtx, hdr->vertexCount, targetA, targetB, (int)(65536.0f * eased));
            model->vtxBufDirty = 1;
        }
        if (ch->previousWeight != ch->weight) {
            ch->previousWeight = ch->weight;
        }
    }
}

void ObjModel_AdvanceBlendChannels(ObjModel* model, f32 dt) {
    int i;
    ObjModelBlendChannel* ch;
    if (model->file->morphTargets == NULL) {
        return;
    }
    for (i = 0; i < 3; i++) {
        ch = model->blendChannels + i;
        if (ch[0].morphTargetA == -1 && ch[0].morphTargetB == -1) {
            continue;
        }
        if (ch[0].flags & BLENDCHAN_FLAG_MANUAL) {
            continue;
        }
        ch[0].weight = ch[0].weightRate * dt + ch[0].weight;
        if (ch[0].weight >= 0.99f) {
            ch[0].weight = 0.99f;
            ch[0].weightRate = 0.001f;
            ch[0].flags &= ~BLENDCHAN_FLAG_DIRTY;
        } else if (ch[0].weight <= 0.002f) {
            ch[0].weight = 0.002f;
            ch[0].weightRate = 0.001f;
            ch[0].flags &= ~BLENDCHAN_FLAG_DIRTY;
        }
    }
}

int ObjModel_NeedsBlendChannelUpdate(ObjModel* model) {
    ObjModelBlendChannel* ch;

    if (model->file->morphTargets == NULL) {
        return 0;
    }
    ch = model->blendChannels;
    if (ch[0].weight != ch[0].previousWeight ||
        (ch[0].flags & (BLENDCHAN_FLAG_RESET_WEIGHT | BLENDCHAN_FLAG_DIRTY | BLENDCHAN_FLAG_REFRESH_NEXT))) {
        return 1;
    }
    if (ch[1].weight != ch[1].previousWeight ||
        (ch[1].flags & (BLENDCHAN_FLAG_RESET_WEIGHT | BLENDCHAN_FLAG_DIRTY | BLENDCHAN_FLAG_REFRESH_NEXT))) {
        return 1;
    }
    if (ch[2].weight != ch[2].previousWeight ||
        (ch[2].flags & (BLENDCHAN_FLAG_RESET_WEIGHT | BLENDCHAN_FLAG_DIRTY | BLENDCHAN_FLAG_REFRESH_NEXT))) {
        return 1;
    }
    return 0;
}

void ObjModel_SetBlendChannelWeight(ObjModel* model, int channel, f32 weight) {
    ObjModelBlendChannel* ch;

    if (channel > 2 || model->file->morphTargets == NULL) {
        return;
    }
    ch = model->blendChannels + channel;
    if (weight != ch->weight) {
        ch->weight = weight;
    }
    ch[0].flags |= BLENDCHAN_FLAG_DIRTY;
}

void ObjModel_SetBlendChannelTargets(ObjModel* model, int channel, int a, int b, f32 weightRate, int flags) {
    ObjModelBlendChannel* ch;
    u8* hdr;
    if (channel > 2 || ((ModelFileHeader*)(hdr = (u8*)model->file))->morphTargets == NULL) {
        return;
    }
    if (a < -1) {
        return;
    }
    if (b < -1) {
        return;
    }
    if (a >= ((ModelFileHeader*)hdr)->morphTargetCount || b >= ((ModelFileHeader*)hdr)->morphTargetCount) {
        return;
    }
    ch = model->blendChannels + channel;
    if (a == -1 && b == -1) {
        if (ch[0].morphTargetA != -1 || ch[0].morphTargetB != -1) {
            flags |= BLENDCHAN_FLAG_RESET_WEIGHT | BLENDCHAN_FLAG_DIRTY;
        } else {
            return;
        }
    }
    if (ch[0].morphTargetA == a && ch[0].morphTargetB == b) {
        return;
    }
    ch[0].morphTargetA = a;
    ch[0].morphTargetB = b;
    if (!(flags & BLENDCHAN_FLAG_KEEP_WEIGHT)) {
        ch[0].weight = 0.0f;
    }
    ch[0].previousWeight = -1.0f;
    ch[0].weightRate = weightRate;
    ch[0].flags = flags | BLENDCHAN_FLAG_DIRTY;
}

void ObjModel_ClearBlendChannels(ObjModel* model) {
    if (model->file->morphTargets != NULL) {
        ObjModel_SetBlendChannelTargets(model, 0, -1, -1, 0.0f,
                                        BLENDCHAN_FLAG_MANUAL | BLENDCHAN_FLAG_RESET_WEIGHT | BLENDCHAN_FLAG_DIRTY);
        ObjModel_SetBlendChannelTargets(model, 1, -1, -1, 0.0f,
                                        BLENDCHAN_FLAG_MANUAL | BLENDCHAN_FLAG_RESET_WEIGHT | BLENDCHAN_FLAG_DIRTY);
        ObjModel_SetBlendChannelTargets(model, 2, -1, -1, 0.0f,
                                        BLENDCHAN_FLAG_MANUAL | BLENDCHAN_FLAG_RESET_WEIGHT | BLENDCHAN_FLAG_DIRTY);
    }
}

void objUpdateHitSpheres(ObjModel* model, ModelFileHeader* file, GameObject* targetObj, u8* boneMtx,
                         GameObject* sourceObj) {
    int off[2];
    ObjModelHitSphere* prevSphere;
    int i;
    u8* mtx;
    ObjHitReactState* hitReact;
    u8* maskWords;
    Vec vec;
    f32 zero;
    f32 motionScale;
    u32 bufSel;
    int idx;
    int maskCount;
    u32 hitMask;
    u32 cnt;
    int lim;
    ObjModel* st;

    hitMask = 0;
    hitReact = sourceObj->anim.hitReactState;
    if (hitReact != NULL) {
        if (sourceObj->anim.modelInstance->hitReactStateCount != 0) {
            maskCount = (int)ObjHitReact_GetActiveEntryByteCount(hitReact) >> 2;
            if (maskCount > 0) {
                maskWords = (u8*)ObjHitReact_GetEntries(hitReact);
                idx = (int)(sourceObj->anim.currentMoveProgress * maskCount);
                if (idx >= maskCount) {
                    idx = maskCount - 1;
                }
                hitMask = fhReadBE32(maskWords + idx * sizeof(u32));
            }
        } else {
            hitMask = ((ObjHitsPriorityState*)hitReact)->objectHitMask;
        }
    }

    if (targetObj->anim.hitReactState != NULL) {
        ObjHitsPriorityState* priorityState = (ObjHitsPriorityState*)targetObj->anim.hitReactState;
        priorityState->resetHitboxMode -= 1;
        if ((s8)priorityState->resetHitboxMode < 0) {
            priorityState->resetHitboxMode = 0;
        }
        priorityState->skeletonHitMask = priorityState->objectHitMask;
        priorityState->objectHitMask = hitMask;
    }

    st = model;
    model->bufferFlags ^= OBJMODEL_BUFFER_FLAG_HITSPHERE_SELECT;
    bufSel = (model->bufferFlags >> 2) & 1;
    st->activeHitVolumeSpheres = st->hitVolumeSphereBuffers[bufSel];
    mtx = boneMtx;
    i = 0;
    off[0] = 0;
    off[1] = off[0];
    prevSphere = (ObjModelHitSphere*)st->hitVolumeSphereBuffers[bufSel ^ 1];
    for (; i < file->hitVolumeCount; i++) {
        if (boneMtx == NULL) {
            idx = ((ModelHitSphereDef*)(file->hitVolumes + off[0]))->jointIdx;
            cnt = model->file->jointCount;
            if (cnt != 0) {
                lim = cnt + model->file->extraJointCount;
            } else {
                lim = 1;
            }
            if (idx >= lim) {
                idx = 0;
            }
            mtx = model->jointMatrices[model->bufferFlags & 1] + idx * sizeof(ObjModelJointMatrix);
        }
        if (i == 0 && sourceObj != targetObj) {
            zero = 0.0f;
            vec.x = zero;
            vec.y = zero;
            vec.z = zero;
            PSMTXMultVec((MtxPtr)mtx, &vec, &vec);
            targetObj->anim.localPosX = vec.x + playerMapOffsetX;
            targetObj->anim.localPosY = vec.y;
            targetObj->anim.localPosZ = vec.z + playerMapOffsetZ;
            Obj_GetWorldPosition(targetObj, &targetObj->anim.worldPosX, &targetObj->anim.worldPosY,
                                 &targetObj->anim.worldPosZ);
        }
        vec.x = ((ModelHitSphereDef*)(file->hitVolumes + off[0]))->center[0];
        vec.y = ((ModelHitSphereDef*)(file->hitVolumes + off[0]))->center[1];
        vec.z = ((ModelHitSphereDef*)(file->hitVolumes + off[0]))->center[2];
        ((ObjModelHitSphere*)(st->activeHitVolumeSpheres + off[1]))->radius =
            ((ModelHitSphereDef*)(file->hitVolumes + off[0]))->radius * (motionScale = sourceObj->anim.rootMotionScale);
        PSMTXMultVec((MtxPtr)mtx, &vec, (Vec*)((ObjModelHitSphere*)(st->activeHitVolumeSpheres + off[1]))->pos);
        prevSphere->pos[0] = (gMapSavedPlayerOffsetX + prevSphere->pos[0]) - playerMapOffsetX;
        prevSphere->pos[2] = (gMapSavedPlayerOffsetZ + prevSphere->pos[2]) - playerMapOffsetZ;
        off[0] += sizeof(ModelHitSphereDef);
        off[1] += sizeof(ObjModelHitSphere);
        prevSphere++;
    }
}

void ObjModel_SampleJointTransform(ObjModel* model, int animState, int frameSource, f32 phase, f32 rootMotionScale,
                                   f32* outPos, s16* outRot) {
    ObjAnimState* state;
    ObjAnimFrameHeader* savedFrameData;
    s16 translationSamples[3];
    int frameStride;
    u8* animationData;

    if (model->file->animationCount == 0) {
        f32 z = 0.0f;
        outPos[0] = z;
        outPos[1] = z;
        outPos[2] = z;
        outRot[0] = 0;
        outRot[1] = 0;
        outRot[2] = 0;
    }
    if (animState != 0) {
        state = model->animStateB;
    } else {
        state = model->animStateA;
    }
    savedFrameData = state->moveFrameData;
    state->moveFrameData = state->frameData[frameSource];
    if (model->file->flags & MODEL_FLAG_CACHED_ANIMATIONS) {
        if (frameSource > 1) {
            ObjAnimCachedMove** cache = state->blendMoveCache;
            u16* cacheSlots = state->cacheSlots;
            animationData = (u8*)&cache[cacheSlots[frameSource]]->moveData;
        } else {
            ObjAnimCachedMove** cache = state->moveCache;
            u16* cacheSlots = state->cacheSlots;
            animationData = (u8*)&cache[cacheSlots[frameSource]]->moveData;
        }
    } else {
        u16* cacheSlots = state->cacheSlots;
        animationData = (u8*)model->file->moveData[cacheSlots[frameSource]];
    }
    state->framePhase = phase * state->frameLength;
    frameStride = state->moveFrameData->frameStride;
    {
        f32 framePhase = state->framePhase;
        int frameIndex = framePhase;
        f32 frameIndexF = frameIndex;
        if (frameIndexF != framePhase) {
            state->frameStreamStrides[0] = frameStride;
        } else {
            state->frameStreamStrides[0] = 0;
        }
        if (state->frameType != 0 && frameIndexF == state->frameLength - 1.0f) {
            state->frameStreamStrides[0] = (s16)(-frameStride * frameIndex);
        }
        state->frameStreamCursors[0] =
            animationData + fhReadBES16(&((ObjAnimMoveData*)animationData)->frameStreamOffset) + frameStride * frameIndex;
    }
    modelRenderInterpolateRootTransform(state, translationSamples, outRot);
    state->moveFrameData = savedFrameData;
    {
        f32 translationScale = 0.001953125f;
        outPos[0] = translationScale * translationSamples[0];
        outPos[1] = translationScale * translationSamples[1];
        outPos[2] = translationScale * translationSamples[2];
    }
    outPos[0] = outPos[0] + ((ModelBone*)model->file->jointData)->head[0];
    outPos[1] = outPos[1] + ((ModelBone*)model->file->jointData)->head[1];
    outPos[2] = outPos[2] + ((ModelBone*)model->file->jointData)->head[2];
    outPos[0] *= rootMotionScale;
    outPos[1] *= rootMotionScale;
    outPos[2] *= rootMotionScale;
}

void* animLoadFromTable(ModelFileHeader* file, int id, int idx, ObjAnimCachedMove* out) {
    int size;
    int flags;
    int out2;
    u8* buf;
    int stride;

    flags = 0;
    fileLoadToBufferOffset(MLDF_FILEID_PREANIM_TAB, &flags, id * sizeof(u32), 4);
    if (flags & 0x10000000) {
        loadAndDecompressDataFile(MLDF_FILEID_PREANIM_BIN, 0, flags, 0, &size, id, 1);
        buf = (u8*)&out->moveData;
        loadAndDecompressDataFile(MLDF_FILEID_PREANIM_BIN, buf, flags, size, &out2, id, 0);
        stride = ((file->jointCount - 1) & ~7) + 8;
        fileLoadToBufferOffset(MLDF_FILEID_AMAP_BIN, out->jointMatrixSlots,
                               file->animationDataFileOffset + idx * stride, stride);
    } else {
        flags = gModelAnimDataOffsetTable[id];
        loadAndDecompressDataFile(MLDF_FILEID_ANIM_BIN_A, 0, flags, 0, &size, id, 1);
        buf = (u8*)&out->moveData;
        loadAndDecompressDataFile(MLDF_FILEID_ANIM_BIN_A, buf, flags, size, &out2, id, 0);
        stride = ((file->jointCount - 1) & ~7) + 8;
        fileLoadToBufferOffset(MLDF_FILEID_AMAP_BIN, out->jointMatrixSlots,
                               file->animationDataFileOffset + idx * stride, stride);
    }
    return buf;
}
void* loadAnimation(ModelFileHeader* file, s16 animationId, int moveIndex, ObjAnimCachedMove* cachedMove) {
    int unusedSize;
    int animationBytes;
    ObjAnimMoveData* animation;
    int animationOffset;
    int cacheId;
    u32 modelId;

    if ((getLoadedFileFlags(0) & LOADED_FILE_FLAG_PI_LOCKED) != 0 && (modelId = file->modelId) != 1 && modelId != 3) {
        return 0;
    }
    modelSyncResourceTables();
    if (cachedMove == 0) {
        if (ModelList_getHeader(gModelAnimCacheList, (cacheId = animationId), &animation) == 0) {
            ObjAnimMoveData* newAnimation;
            animationOffset = gModelAnimDataOffsetTable[animationId];
            loadAndDecompressDataFile(MLDF_FILEID_ANIM_BIN_A, 0, animationOffset, 0, &animationBytes, cacheId, 1);
            animation = newAnimation = mmAlloc(animationBytes, 10, 0);
            loadAndDecompressDataFile(MLDF_FILEID_ANIM_BIN_A, newAnimation, animationOffset, animationBytes,
                                      &unusedSize, cacheId, 0);
            animation->refCount = 1;
            modelInitModelList(gModelAnimCacheList, animationId, &animation);
        } else {
            ObjAnimMoveData* cachedAnimation = animation;
            cachedAnimation->refCount += 1;
        }
        return animation;
    }
    return animLoadFromTable(file, animationId, (s16)moveIndex, cachedMove);
}

ModelCollisionTriangle* modelFileGetCollisionTriangle(ModelFileHeader* modelFile, int index) {
    return &modelFile->collisionTriangles[index];
}

CollisionPolygonGroup* modelFileGetCollisionBlock(ModelFileHeader* modelFile, int index) {
    return &modelFile->collisionBlocks[index];
}

ModelDisplayListEntry* modelFileGetDisplayList(ModelFileHeader* modelFile, int displayListIndex) {
    return (ModelDisplayListEntry*)((u8*)modelFile->displayLists + displayListIndex * 0x1c);
}

void ObjModel_CopyJointTranslation(u8* modelBytes, int jointIndex, f32* out) {
    ObjModel* model;
    u32 jointCount;
    u8* jointMtx;

    model = (ObjModel*)modelBytes;
    jointCount = model->file->jointCount;
    if (jointIndex >= (int)(jointCount != 0 ? jointCount + model->file->extraJointCount : 1)) {
        jointIndex = 0;
    }

    jointMtx = model->jointMatrices[model->bufferFlags & 1] + jointIndex * 0x40;
    out[0] = *(f32*)(jointMtx + 0xc);
    out[1] = *(f32*)(jointMtx + 0x1c);
    out[2] = *(f32*)(jointMtx + 0x2c);
}

Texture* ObjModel_GetTexture(ModelFileHeader* model, int textureIndex) {
    return textureIdxToPtr(model->textureEntries[textureIndex].reference);
}

s16* ObjModel_GetBaseVertexCoords(ModelFileHeader* modelFile, int vertexIndex) {
    return (s16*)(modelFile->vertices + vertexIndex * 6);
}

Shader* ObjModel_GetRenderOp(ModelFileHeader* model, int renderOpIndex) {
    return &model->renderOps[renderOpIndex];
}

extern u8* gModelCacheBuffersA[4];
u8* gModelCacheBuffersB[6];

u16 modelFileHeaderGetCullDistance(ModelFileHeader* modelFile) {
    return modelFile->cullDistance;
}

void ObjModel_ClearRenderAttachment(ObjModel* model) {
    if (model->renderAttachment != NULL) {
        mm_free(model->renderAttachment);
        model->renderAttachment = NULL;
    } else {
        model->renderCallback = NULL;
    }
}

void ObjModel_EnableDefaultRenderCallback(void* object, ObjModel* model, f32* mtx, int enabled, f32 scale) {
    if (model->renderAttachment == NULL) {
        model->renderCallback = objFrozenRenderCb;
    }
}

s16* ObjModel_GetCurrentVertexCoords(ObjModel* model, int vertexIndex) {
    return (s16*)(model->vtxBuf[(model->bufferFlags >> 1) & 1] + vertexIndex * 6);
}

void* ObjModel_GetPostRenderCallback(ObjModel* model) {
    return model->postRenderCallback;
}

void postRenderSetAlphaBlendState(void) {
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_NOOP);
    gxSetZMode_(1, GX_LEQUAL, 0);
    gxSetPeControl_ZCompLoc_(1);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
}

void ObjModel_SetPostRenderCallback(ObjModel* model, void* callback) {
    model->postRenderCallback = callback;
}

void* ObjModel_GetRenderCallback(ObjModel* model) {
    return model->renderCallback;
}

void ObjModel_SetRenderCallback(u8* model, void* callback) {
    ((ObjModel*)model)->renderCallback = callback;
}

void ObjModel_ToggleVertexBuffer(ObjModel* model) {
    model->bufferFlags ^= 2;
}

/* Per-bone delta-transform opcode bits: a set bit means the X/Y/Z
   component is present (as an s16) in the stream, else it is 0. */

void ObjModel_ToggleMatrixBuffer(ObjModel* model) {
    model->bufferFlags ^= 1;
}

ObjModelJointMatrix* ObjModel_GetJointMatrix(u8* modelBytes, int jointIndex) {
    ObjModel* model;
    u32 jointCount;

    model = (ObjModel*)modelBytes;
    jointCount = model->file->jointCount;
    if (jointIndex >= (int)(jointCount != 0 ? jointCount + model->file->extraJointCount : 1)) {
        jointIndex = 0;
    }

    return (ObjModelJointMatrix*)(model->jointMatrices[model->bufferFlags & 1] + jointIndex * 0x40);
}

ModelJointAdjustmentBuffer gModelJointAdjustments;
ModelRenderOpTextureRefs* ObjModel_GetRenderOpTextureRefs(ObjModel* model, int renderOpIndex) {
    return &model->textureRefs[renderOpIndex];
}

void ObjModel_LoadRenderOpTextures(u8* model, GameObject* object) {
    int i;
    u8* hdr = (u8*)((ObjModel*)model)->file;
    if (((ObjModel*)model)->bufferFlags & OBJMODEL_BUFFER_FLAG_TEXTURES_LOADED) {
        return;
    }
    ((ObjModel*)model)->bufferFlags |= OBJMODEL_BUFFER_FLAG_TEXTURES_LOADED;
    for (i = 0; i < ((ObjModel*)model)->file->renderOpCount; i++) {
        shaderInit((u8*)&((ModelFileHeader*)hdr)->renderOps[i], &((ObjModel*)model)->textureRefs[i], object,
                   ((ModelFileHeader*)hdr)->shaderFlags);
    }
}

extern s16 gModelRootRotX;
extern s16 gModelRootRotY;
extern s16 gModelRootRotZ;

static void modelBuildJointAdjustments(ObjAnimComponent* objAnim, ObjAnimState* channel, ModelFileHeader* file) {
    int poseOffset;
    ObjDef* modelDef;
    int bindingOffset;
    int i;
    u32 modelJoint;
    int poseOffsetA;
    int poseOffsetB;
    int wordCount;
    ObjJointPose* poseAdjustments;
    const s8* matrixSlotsA;
    const s8* matrixSlotsB;

    if (file->flags & MODEL_FLAG_CACHED_ANIMATIONS) {
        matrixSlotsA = (const s8*)channel->moveCache[channel->moveCacheSlot]->jointMatrixSlots;
        matrixSlotsB = (const s8*)channel->moveCache[channel->prevMoveCacheSlot]->jointMatrixSlots;
    } else {
        matrixSlotsA =
            (const s8*)file->animationDataSection + channel->moveCacheSlot * (((file->jointCount - 1) & ~7) + 8);
        matrixSlotsB =
            (const s8*)file->animationDataSection + channel->prevMoveCacheSlot * (((file->jointCount - 1) & ~7) + 8);
    }
    modelDef = objAnim->modelInstance;
    bindingOffset = 0;
    wordCount = 0;
    i = 0;
    poseOffset = 0;
    for (; i < modelDef->jointBindingCount; i++) {
        modelJoint =
            ((ObjJointBinding*)((u8*)modelDef->jointBindings + bindingOffset))->modelJoints[objAnim->bankIndex];
        if (modelJoint != OBJ_JOINT_BINDING_MISSING) {
            poseAdjustments = (ObjJointPose*)(objAnim->jointPoseData + poseOffset);
            poseOffsetA = matrixSlotsA[modelJoint] * (int)sizeof(ObjModelJointMatrix);
            poseOffsetB = matrixSlotsB[modelJoint] * (int)sizeof(ObjModelJointMatrix);
            APPEND_JOINT_ADJUSTMENT(rotation, 0)
            APPEND_JOINT_ADJUSTMENT(rotation, 1)
            APPEND_JOINT_ADJUSTMENT(rotation, 2)
            APPEND_JOINT_ADJUSTMENT(scale, 0)
            APPEND_JOINT_ADJUSTMENT(scale, 1)
            APPEND_JOINT_ADJUSTMENT(scale, 2)
            APPEND_JOINT_ADJUSTMENT(translation, 0)
            APPEND_JOINT_ADJUSTMENT(translation, 1)
            APPEND_JOINT_ADJUSTMENT(translation, 2)
        }
        bindingOffset += modelDef->modelCount + (int)sizeof(ObjJointBinding);
        poseOffset += sizeof(ObjJointPose);
    }
    gModelJointAdjustments.words[wordCount++] = MODEL_JOINT_ADJUSTMENT_END;
    gModelJointAdjustments.words[wordCount] = MODEL_JOINT_ADJUSTMENT_END;
}

void ObjModel_UpdateAnimMatrices(ObjModel* model, ModelFileHeader* blend, GameObject* obj, f32* dst) {
    ObjAnimState* ch;
    ObjAnimState* ch2;
    f32 pos[3];
    s16 rot[3];

    modelBuildJointAdjustments(&obj->anim, model->animStateA, blend);
    model->bufferFlags ^= 1;
    ch = model->animStateA;
    if (ch->moveControlFlags & 4) {
        ObjModel_SampleJointTransform(model, 0, 0, obj->anim.currentMoveProgress, obj->anim.rootMotionScale, pos, rot);
        gModelRootRotX = rot[0];
        gModelRootRotY = rot[1];
        gModelRootRotZ = rot[2];
    }
    if (model->file->flags & 8) {
        modelAnimEvalChannels(dst, model, (ObjAnimState*)model->animStateA, obj->anim.currentMoveProgress, 0x7f);
    } else if (((ObjAnimState*)model->animStateA)->moveControlFlags & OBJANIM_MOVE_CONTROL_REFRESH_SAVED_STEP) {
        ch2 = model->animStateB;
        modelAnimEvalSlotPair(dst, model, ch, obj->anim.currentMoveProgress, 0x7f, 0, 0, 2, 0x14, (s16)ch->eventState);
        modelAnimEvalSlotPair(dst, model, ch2, obj->anim.activeMoveProgress, 0x7f, 0, 0, 2, 0x18, (s16)ch2->eventState);
        modelAnimEvalSlotPair(dst, model, ch, obj->anim.currentMoveProgress, 0x7f, 0, 0, 0, 7,
                              (s16)ch2->eventCountdown);
        modelAnimEvalSlotPair(dst, model, ch, obj->anim.currentMoveProgress, 0x7f, 0, 1, 1, 1, (s16)ch->eventCountdown);
    } else {
        modelAnimEvalChannels(dst, model, (ObjAnimState*)model->animStateA, obj->anim.currentMoveProgress, 0x7f);
        ch2 = model->animStateB;
        if (ch2 != NULL && obj->anim.activeMove > -1) {
            modelBuildJointAdjustments(&obj->anim, model->animStateB, blend);
            modelAnimEvalChannels(dst, model, (ObjAnimState*)model->animStateB, obj->anim.activeMoveProgress, -1);
        }
    }
}
void ObjModel_RelocateAnimData(ModelFileHeader* file, ObjModel* model);

void ObjModel_ResolveRenderOpTextures(ModelFileHeader* file) {
    int j, k;
    Shader* op;
    for (j = 0; j < file->renderOpCount; j++) {
        op = &file->renderOps[j];
        for (k = 0; k < op->layerCount; k++) {
            ShaderLayer* e = &op->layers[k];
            if (e->textureIndex != -1) {
                e->textureReference = file->textureEntries[e->textureIndex].reference;
            } else {
                e->texture = NULL;
            }
        }
        if ((s32)op->auxTextureIndex != -1) {
            op->auxTextureReference = file->textureEntries[(s32)op->auxTextureIndex].reference;
        } else {
            op->auxTexture = NULL;
        }
        if (op->indTextureId != -1) {
            op->indTextureReference = file->textureEntries[op->indTextureId].reference;
        } else {
            op->indTexture = NULL;
        }
        if ((s32)op->unk1C != -1) {
            if ((s32)op->unk1C == -2) {
                op->unk1C = 0;
            } else {
                op->unk1C = 1;
            }
        } else {
            op->unk1C = 0;
        }
        if (op->textureId != -1) {
            op->textureReference = file->textureEntries[op->textureId].reference;
        } else {
            op->textureReference = 0;
        }
        if (!(file->shaderFlags & 0xc)) {
            op->reg1Texture = NULL;
        }
        if (!(file->shaderFlags & 0xe00)) {
            op->reg2Texture = NULL;
        }
    }
}

void ObjModel_RelocateAnimData(ModelFileHeader* file, ObjModel* model) {
    int i;
    u8* entry;

    file->vertexAnimJob.chunks = file->vertexAnimEntries;
    for (i = 0; i < file->vertexAnimJob.chunkCount; i++) {
        entry = (u8*)file->vertexAnimEntries + i * 0x74;
        model->vertexAnimOffsets[i] = *(s32*)(entry + 0x60);
        if (*(u8**)(entry + 0x64) < file->vertexWeightData) {
            *(u8**)(entry + 0x64) = file->vertexWeightData + *(u32*)(entry + 0x64);
        }
    }
    file->normalAnimJob.chunks = file->normalAnimEntries;
    for (i = 0; i < file->normalAnimJob.chunkCount; i++) {
        entry = (u8*)file->normalAnimEntries + i * 0x74;
        model->normalAnimOutputs[i] = model->normalBuf + *(s32*)(entry + 0x60);
        if (*(u8**)(entry + 0x64) < file->normalWeightData) {
            *(u8**)(entry + 0x64) = file->normalWeightData + *(u32*)(entry + 0x64);
        }
    }
}

void ObjModel_RelocateModelData(ModelFileHeader* file) {
    int i;
    u8* base = (u8*)file;
    if (file->hitVolumesOffset) {
        file->hitVolumes = base + file->hitVolumesOffset;
    }
    if (file->jointDataOffset) {
        file->jointData = base + file->jointDataOffset;
        if (file->jointCollisionRadiiOffset) {
            file->jointCollisionRadii = (f32*)(base + file->jointCollisionRadiiOffset);
        }
        if (file->jointCollisionLengthScalesOffset) {
            file->jointCollisionLengthScales = (f32*)(base + file->jointCollisionLengthScalesOffset);
        }
        if (file->jointFuzzScalesOffset) {
            file->jointFuzzScales = (ModelFuzzScaleDef*)(base + file->jointFuzzScalesOffset);
        }
    }
    if (file->extraJointDefsOffset) {
        file->extraJointDefs = (ModelExtraJointDef*)(base + file->extraJointDefsOffset);
    }
    if (file->textureEntriesOffset) {
        file->textureEntries = (ModelTextureEntry*)(base + file->textureEntriesOffset);
    }
    file->vertices = base + file->verticesOffset;
    if (file->normalsOffset) {
        file->normals = base + file->normalsOffset;
    }
    if (file->colorsOffset) {
        file->colors = base + file->colorsOffset;
    }
    if (file->texCoordsOffset) {
        file->texCoords = base + file->texCoordsOffset;
    }
    if (file->instrsOffset) {
        file->instrs = base + file->instrsOffset;
    }
    if (file->displayListsOffset) {
        file->displayLists = (ModelDisplayListEntry*)(base + file->displayListsOffset);
    }
    if (file->morphTargetsOffset) {
        file->morphTargets = (ModelMorphTargetRef*)(base + file->morphTargetsOffset);
    }
    if (file->vertexAnimEntriesOffset) {
        file->vertexAnimEntries = (ModelVtxAnimChunk*)(base + file->vertexAnimEntriesOffset);
    }
    if (file->vertexWeightDataOffset) {
        file->vertexWeightData = base + file->vertexWeightDataOffset;
    }
    if (file->normalAnimEntriesOffset) {
        file->normalAnimEntries = (ModelVtxAnimChunk*)(base + file->normalAnimEntriesOffset);
    }
    if (file->normalWeightDataOffset) {
        file->normalWeightData = base + file->normalWeightDataOffset;
    }
    if (file->renderOpsOffset) {
        file->renderOps = (Shader*)(base + file->renderOpsOffset);
    }
    for (i = 0; i < file->displayListCount + file->shadowDisplayListCount; i++) {
        ModelDisplayListEntry* displayList = (ModelDisplayListEntry*)((u8*)file->displayLists + i * 0x1c);
        displayList->dlist = base + displayList->dlistOffset;
    }
    for (i = 0; i < file->morphTargetCount; i++) {
        file->morphTargets[i].stream = (u16*)(base + file->morphTargets[i].offset);
    }
    if (file->collisionTrianglesOffset) {
        file->collisionTriangles = (ModelCollisionTriangle*)(base + file->collisionTrianglesOffset);
    }
    if (file->collisionBlocksOffset) {
        file->collisionBlocks = (CollisionPolygonGroup*)(base + file->collisionBlocksOffset);
    }
}

static u32 modelFileOffsetAt(u8* gc, int off, u32 pad) {
    u32 v = fhSwap32(*(u32*)(gc + off));
    if (v == 0) {
        return 0;
    }
    return v + pad;
}

static f32 modelFileF32At(u8* gc, int off) {
    u32 v = fhSwap32(*(u32*)(gc + off));
    f32 f;
    memcpy(&f, &v, 4);
    return f;
}

static void modelUnpackShaders(Shader* ops, u8* gc, u32 off, u32 count) {
    u32 i;
    int k;
    for (i = 0; i < count; i++) {
        u8* r = gc + off + i * 0x44;
        Shader* s = &ops[i];
        memcpy(s->pad00, r, sizeof(s->pad00));
        s->reg1Texture = (void*)(uintptr_t)fhSwap32(*(u32*)(r + 0x08));
        s->alpha = r[0x0c];
        memcpy(s->pad0D, r + 0x0d, sizeof(s->pad0D));
        s->reg2Texture = (void*)(uintptr_t)fhSwap32(*(u32*)(r + 0x14));
        s->textureReference = 0;
        s->textureId = (s32)fhSwap32(*(u32*)(r + 0x18));
        s->unk1C = fhSwap32(*(u32*)(r + 0x1c));
        s->reg2TexSlot = r[0x20];
        s->pad21 = r[0x21];
        s->reg2Alpha = r[0x22];
        s->pad23 = r[0x23];
        for (k = 0; k < 2; k++) {
            u8* lr = r + 0x24 + k * 8;
            s->layers[k].texture = NULL;
            s->layers[k].textureIndex = (s32)fhSwap32(*(u32*)lr);
            s->layers[k].typeBits = lr[4];
            s->layers[k].materialId = lr[5];
            s->layers[k].scrollMtx = lr[6];
            s->layers[k].unk7 = lr[7];
        }
        s->auxTexture = NULL;
        s->auxTextureIndex = fhSwap32(*(u32*)(r + 0x34));
        s->indTexture = NULL;
        s->indTextureId = (s32)fhSwap32(*(u32*)(r + 0x38));
        s->flags = fhSwap32(*(u32*)(r + 0x3c));
        s->vtxAttrFlags = r[0x40];
        s->layerCount = r[0x41];
        s->envMapParams = r[0x42];
        s->alphaOverride = r[0x43];
    }
}

static void modelUnpackAnimChunks(u8* gc, u32 off, u32 count) {
    u32 i;
    for (i = 0; i < count; i++) {
        u8* e = gc + off + i * 0x74;
        *(u32*)(e + 0x60) = fhSwap32(*(u32*)(e + 0x60));
        *(u32*)(e + 0x64) = fhSwap32(*(u32*)(e + 0x64));
        *(u32*)(e + 0x68) = 0;
        *(u16*)(e + 0x70) = fhSwap16(*(u16*)(e + 0x70));
    }
}

static void modelUnpackAnimJob(ModelVtxAnimJob* job, u8* gc, int off, u32 pad) {
    memcpy(job->unk00, gc + off, sizeof(job->unk00));
    job->chunkCount = fhReadBE16(gc + off + 0x02);
    memcpy(job->unk04, gc + off + 0x04, sizeof(job->unk04));
    job->quantShift = gc[off + 0x06];
    memcpy(job->unk07, gc + off + 0x07, sizeof(job->unk07));
    job->chunks = (ModelVtxAnimChunk*)(uintptr_t)modelFileOffsetAt(gc, off + 0x0c, pad);
}

static void modelUnpackFileData(u8* base, u8* gc, u32 pad, u32 texTabOff, u32 morphTabOff, u32 shaderTabOff) {
    ModelFileHeader* hdr = (ModelFileHeader*)base;
    u32 off;
    u32 n;
    u32 i;
    u8* p;

    memset(base, 0, pad);
    hdr->refCount = gc[0x00];
    hdr->unk01 = gc[0x01];
    hdr->flags = fhReadBE16(gc + 0x02);
    hdr->modelId = fhReadBE16(gc + 0x04);
    memcpy(hdr->unk06, gc + 0x06, sizeof(hdr->unk06));
    hdr->unk08 = (s32)fhSwap32(*(u32*)(gc + 0x08));
    hdr->dataSize = (s32)(fhSwap32(*(u32*)(gc + 0x0c)) + pad);
    memcpy(hdr->unk10, gc + 0x10, sizeof(hdr->unk10));
    hdr->jointCollisionRadii = (f32*)(uintptr_t)modelFileOffsetAt(gc, 0x18, pad);
    hdr->jointCollisionLengthScales = (f32*)(uintptr_t)modelFileOffsetAt(gc, 0x1c, pad);
    hdr->flags24 = gc[0x24];
    memcpy(hdr->unk25, gc + 0x25, sizeof(hdr->unk25));
    hdr->vertices = (u8*)(uintptr_t)(fhSwap32(*(u32*)(gc + 0x28)) + pad);
    hdr->normals = (u8*)(uintptr_t)modelFileOffsetAt(gc, 0x2c, pad);
    hdr->colors = (u8*)(uintptr_t)modelFileOffsetAt(gc, 0x30, pad);
    hdr->texCoords = (u8*)(uintptr_t)modelFileOffsetAt(gc, 0x34, pad);
    hdr->cullDistance = fhReadBE16(gc + 0xe0);
    hdr->shaderFlags = fhReadBE16(gc + 0xe2);
    hdr->vertexCount = fhReadBE16(gc + 0xe4);
    hdr->normalCount = fhReadBE16(gc + 0xe6);
    hdr->colorCount = fhReadBE16(gc + 0xe8);
    hdr->texCoordCount = fhReadBE16(gc + 0xea);
    hdr->animationCount = fhReadBE16(gc + 0xec);
    memcpy(hdr->unkEE, gc + 0xee, sizeof(hdr->unkEE));
    hdr->collisionBlockCount = fhReadBE16(gc + 0xf0);
    hdr->textureCount = gc[0xf2];
    hdr->jointCount = gc[0xf3];
    hdr->extraJointCount = gc[0xf4];
    hdr->displayListCount = gc[0xf5];
    hdr->shadowDisplayListCount = gc[0xf6];
    hdr->hitVolumeCount = gc[0xf7];
    hdr->renderOpCount = gc[0xf8];
    hdr->morphTargetCount = gc[0xf9];
    hdr->texMtxCount = gc[0xfa];

    off = fhSwap32(*(u32*)(gc + 0x20));
    if (off != 0) {
        ModelTextureEntry* entries = (ModelTextureEntry*)(base + texTabOff);
        for (i = 0; i < hdr->textureCount; i++) {
            entries[i].assetId = (s32)fhSwap32(*(u32*)(gc + off + i * 4));
        }
        hdr->textureEntries = (ModelTextureEntry*)(uintptr_t)texTabOff;
    }

    off = fhSwap32(*(u32*)(gc + 0x38));
    if (off != 0) {
        modelUnpackShaders((Shader*)(base + shaderTabOff), gc, off, hdr->renderOpCount);
        hdr->renderOps = (Shader*)(uintptr_t)shaderTabOff;
    }

    off = fhSwap32(*(u32*)(gc + 0x18));
    if (off != 0) {
        fhSwapU32Array(gc + off, hdr->jointCount);
    }

    off = fhSwap32(*(u32*)(gc + 0x1c));
    if (off != 0) {
        fhSwapU32Array(gc + off, hdr->jointCount);
    }

    off = fhSwap32(*(u32*)(gc + 0x3c));
    if (off != 0) {
        hdr->jointData = (u8*)(uintptr_t)(off + pad);
        p = gc + off;
        for (i = 0; i < hdr->jointCount; i++) {
            fhSwapU32Array(p + i * sizeof(ModelBone) + offsetof(ModelBone, head), 6);
        }
    }

    off = fhSwap32(*(u32*)(gc + 0x40));
    if (off != 0) {
        hdr->jointFuzzScales = (ModelFuzzScaleDef*)(uintptr_t)(off + pad);
        fhSwapU32Array(gc + off, (u32)hdr->jointCount * 4);
    }

    hdr->vertexFuzzScale.pivot[0] = modelFileF32At(gc, 0x44);
    hdr->vertexFuzzScale.pivot[1] = modelFileF32At(gc, 0x48);
    hdr->vertexFuzzScale.pivot[2] = modelFileF32At(gc, 0x4c);
    hdr->vertexFuzzScale.scaleDivisor = modelFileF32At(gc, 0x50);
    hdr->extraJointDefs = (ModelExtraJointDef*)(uintptr_t)modelFileOffsetAt(gc, 0x54, pad);

    off = fhSwap32(*(u32*)(gc + 0x58));
    if (off != 0) {
        hdr->hitVolumes = (u8*)(uintptr_t)(off + pad);
        for (i = 0; i < hdr->hitVolumeCount; i++) {
            p = gc + off + i * sizeof(ModelHitSphereDef);
            fhSwapU16Array(p, 2);
            fhSwapU32Array(p + 4, 4);
            *(u16*)(p + 0x14) = fhSwap16(*(u16*)(p + 0x14));
        }
    }

    off = fhSwap32(*(u32*)(gc + 0x60));
    hdr->collisionTriangles = (ModelCollisionTriangle*)(uintptr_t)modelFileOffsetAt(gc, 0x5c, pad);
    if (off != 0) {
        u32 triCount;
        u32 triOff;
        u32 fileSize = fhSwap32(*(u32*)(gc + 0x0c));
        hdr->collisionBlocks = (CollisionPolygonGroup*)(uintptr_t)(off + pad);
        for (i = 0; i < hdr->collisionBlockCount; i++) {
            p = gc + off + i * sizeof(CollisionPolygonGroup);
            fhSwapU16Array(p, 8);
            *(u32*)(p + 0x10) = fhSwap32(*(u32*)(p + 0x10));
        }
        p = gc + off + (u32)hdr->collisionBlockCount * sizeof(CollisionPolygonGroup);
        *(u16*)p = fhSwap16(*(u16*)p);
        triCount = *(u16*)p;
        triOff = fhSwap32(*(u32*)(gc + 0x5c));
        if (triOff != 0 && triOff < fileSize) {
            if (triOff + triCount * sizeof(ModelCollisionTriangle) > fileSize) {
                triCount = (fileSize - triOff) / sizeof(ModelCollisionTriangle);
            }
            fhSwapU16Array(gc + triOff, triCount * 4);
        }
    }

    for (i = 0; i < 8; i++) {
        hdr->animGroupBaseIndices[i] = fhReadBES16(gc + 0x70 + i * 2);
    }
    hdr->animationDataFileOffset = (s32)fhSwap32(*(u32*)(gc + 0x80));
    hdr->animationCacheSize = fhReadBES16(gc + 0x84);
    memcpy(hdr->unk86, gc + 0x86, sizeof(hdr->unk86));
    modelUnpackAnimJob(&hdr->vertexAnimJob, gc, 0x88, pad);
    memcpy(hdr->unk98, gc + 0x98, sizeof(hdr->unk98));
    off = fhSwap32(*(u32*)(gc + 0xa4));
    if (off != 0) {
        hdr->vertexAnimEntries = (ModelVtxAnimChunk*)(uintptr_t)(off + pad);
        modelUnpackAnimChunks(gc, off, hdr->vertexAnimJob.chunkCount);
    }
    hdr->vertexWeightData = (u8*)(uintptr_t)modelFileOffsetAt(gc, 0xa8, pad);
    modelUnpackAnimJob(&hdr->normalAnimJob, gc, 0xac, pad);
    memcpy(hdr->unkBC, gc + 0xbc, sizeof(hdr->unkBC));
    off = fhSwap32(*(u32*)(gc + 0xc8));
    if (off != 0) {
        hdr->normalAnimEntries = (ModelVtxAnimChunk*)(uintptr_t)(off + pad);
        modelUnpackAnimChunks(gc, off, hdr->normalAnimJob.chunkCount);
    }
    hdr->normalWeightData = (u8*)(uintptr_t)modelFileOffsetAt(gc, 0xcc, pad);

    off = fhSwap32(*(u32*)(gc + 0xd0));
    if (off != 0) {
        hdr->displayLists = (ModelDisplayListEntry*)(uintptr_t)(off + pad);
        n = (u32)hdr->displayListCount + hdr->shadowDisplayListCount;
        for (i = 0; i < n; i++) {
            u32 dOff;
            u16 dSize;
            p = gc + off + i * 0x1c;
            dOff = fhSwap32(*(u32*)p);
            dSize = fhReadBE16(p + 4);
            *(u32*)p = dOff + pad;
            *(u16*)(p + 8) = dSize;
        }
    }
    hdr->instrs = (u8*)(uintptr_t)modelFileOffsetAt(gc, 0xd4, pad);
    hdr->instrsBitLenWords = fhReadBE16(gc + 0xd8);
    memcpy(hdr->unkDA, gc + 0xda, sizeof(hdr->unkDA));

    off = fhSwap32(*(u32*)(gc + 0xdc));
    if (off != 0) {
        ModelMorphTargetRef* targets = (ModelMorphTargetRef*)(base + morphTabOff);
        for (i = 0; i < hdr->morphTargetCount; i++) {
            targets[i].offset = fhSwap32(*(u32*)(gc + off + i * 4)) + pad;
        }
        hdr->morphTargets = (ModelMorphTargetRef*)(uintptr_t)morphTabOff;
    }
}

ModelFileHeader* ObjModel_LoadModelData(int modelId) {
    int fileOffset, modelBytes, animationCount, animationCacheSize, useCachedAnimations;
    int animationStorageBytes;
    int totalSize;
    ModelFileHeader* file;
    u8* packed;
    u32 texTabOff;
    u32 morphTabOff;
    u32 shaderTabOff;
    u32 pad;
    if (getTableFileEntry(MLDF_FILEID_MODELS_TAB_A, modelId, &fileOffset) == 0) {
        return NULL;
    }
    loadModelsBin(fileOffset, &animationCount, &animationCacheSize, &useCachedAnimations, &modelBytes, modelId);
    animationCacheSize = (int)roundUpTo8(animationCacheSize);
    animationCacheSize += 0xb0;
    animationStorageBytes = modelGetAmapSize(modelId, useCachedAnimations, animationCount);
    packed = mmAlloc(modelBytes, 9, 0);
    loadAndDecompressDataFile(MLDF_FILEID_MODELS_BIN_A, packed, fileOffset, modelBytes, 0, modelId, 0);
    texTabOff = ALIGN_NEXT((u32)sizeof(ModelFileHeader), 16);
    morphTabOff = texTabOff + packed[0xf2] * (u32)sizeof(ModelTextureEntry);
    shaderTabOff = ALIGN_NEXT(morphTabOff + packed[0xf9] * (u32)sizeof(ModelMorphTargetRef), 16);
    pad = ALIGN_NEXT(shaderTabOff + packed[0xf8] * (u32)sizeof(Shader), 16);
    totalSize = pad + modelBytes + animationStorageBytes + 0x1f4;
    file = (ModelFileHeader*)roundUpTo16((size_t)mmAlloc(totalSize, 9, 0));
#if !defined(VERSION_GSAE01) && !defined(VERSION_GSAJ01)
    DCInvalidateRange(file, totalSize);
#endif
    memcpy((u8*)file + pad, packed, modelBytes);
    mm_free(packed);
    modelUnpackFileData((u8*)file, (u8*)file + pad, pad, texTabOff, morphTabOff, shaderTabOff);
    file->animationCacheSize = animationCacheSize;
    file->modelId = modelId;
    file->animationCount = animationCount;
    file->flags &= ~MODEL_FLAG_CACHED_ANIMATIONS;
    file->refCount = 1;
    if (file->animationCount == 0) {
        file->flags |= MODEL_FLAG_NO_ANIMATIONS;
    }
    if (useCachedAnimations != 0) {
        file->flags |= MODEL_FLAG_CACHED_ANIMATIONS;
    }
    return file;
}

void ObjModel_TouchModelCache(void) {
    u8 buf[8];
    gModelList->iter = gModelList->entries;
    while (gModelList->iter != gModelList->end) {
        s16* iter = gModelList->iter;
        if (*iter == -1) {
            memset(buf, 0, gModelList->dataSize);
        } else {
            memcpy(buf, iter + 1, gModelList->dataSize);
        }
        gModelList->iter += gModelList->strideShorts;
    }
}

void ObjModel_Release(ObjModel* model) {
    ModelFileHeader* file;
    int counters[2];
    if (model->bufferFlags & OBJMODEL_BUFFER_FLAG_TEXTURES_LOADED) {
        model->bufferFlags &= ~OBJMODEL_BUFFER_FLAG_TEXTURES_LOADED;
        counters[0] = 0;
        for (counters[1] = counters[0]; counters[0] < model->file->renderOpCount;
             counters[1] += sizeof(ModelRenderOpTextureRefs), counters[0]++) {
            ShaderDef_free((void**)&model->textureRefs[counters[0]]);
        }
    }
    file = model->file;
    if (model->renderAttachment != NULL) {
        mm_free(model->renderAttachment);
    }
    if (--file->refCount == 0) {
        model_adjustModelList(gModelList, file->modelId);
        counters[0] = 0;
        for (counters[1] = counters[0]; counters[0] < file->textureCount;
             counters[1] += sizeof(ModelTextureEntry), counters[0]++) {
            textureFree((
                Texture*)(textureIdxToPtr(((ModelTextureEntry*)((u8*)file->textureEntries + counters[1]))->reference)));
        }
        if (file->moveData != NULL && file->animationCount != 0) {
            counters[0] = 0;
            for (counters[1] = counters[0]; counters[0] < file->animationCount;
                 counters[1] += sizeof(ObjAnimMoveData*), counters[0]++) {
                int idx;
                ObjAnimMoveData* animation = *(ObjAnimMoveData**)((u8*)file->moveData + counters[1]);
                if (animation != NULL && (s8)--animation->refCount <= 0) {
                    model_findIdxInModelList(gModelAnimCacheList, &animation, &idx);
                    model_adjustModelList(gModelAnimCacheList, idx);
                    mm_free(animation);
                }
            }
        }
        mm_free(file);
    }
}

ObjModel* ObjModel_LoadAnimData(ModelFileHeader* file, int loadFlags, void* destination) {
    ObjModel* model;
    modelSyncResourceTables();
    model = modelLoad_layoutBuffers(file, loadFlags, file->refCount == 1, destination);
    modelAnimResetState(model, model->animStateA);
    if (model->animStateB != NULL) {
        modelAnimResetState(model, model->animStateB);
    }
    ObjModel_RelocateAnimData(file, model);
    file->unk08 = 0;
    DCStoreRange(file, file->dataSize);
    return model;
}

ModelFileHeader* ObjModel_Load(int id, int loadFlag, int* outSize) {
    ModelInstanceSizes sizes;
    int realId[1];
    ModelFileHeader* header;
    int i[1];
    ModelFileHeader* loaded[1];
    int textureOffset[1];
    void* textureRef;
    int requestedId;
    realId[0] = 0;
    i[0] = 0;
    requestedId = id;
    modelSyncResourceTables();
    if (requestedId < 0) {
        realId[0] = -requestedId;
    } else {
        fileLoadToBufferOffset(MLDF_FILEID_MODELIND_BIN, gModelResourceBuffer, requestedId * 2, 8);
        realId[0] = fhReadBES16(gModelResourceBuffer);
    }
    if (ModelList_getHeader(gModelList, realId[0], &header) == 0) {
        header = ObjModel_LoadModelData(realId[0]);
        ObjModel_RelocateModelData(header);
        loaded[0] = header;
        i[0] = 0;
        textureOffset[0] = i[0];
        for (; i[0] < loaded[0]->textureCount; i[0]++) {
            textureRef = textureLoad(
                -(((ModelTextureEntry*)((u8*)loaded[0]->textureEntries + textureOffset[0]))->assetId | 0x8000), 1);
            ((ModelTextureEntry*)((u8*)loaded[0]->textureEntries + textureOffset[0]))->loadResult = textureRef;
            textureOffset[0] += sizeof(ModelTextureEntry);
        }
        ObjModel_ResolveRenderOpTextures(header);
        modelLoadAnimations(header, realId[0], (u8*)header + header->dataSize);
        modelInitModelList(gModelList, realId[0], &header);
    } else {
        header->refCount++;
    }
    *outSize = modelLoad_calcSizes(header, loadFlag, &sizes, 0);
    return header;
}

void* loadModelInstance(int resourceId, int arg, void* buffer) {
    return NULL;
}

void ObjModel_InitResourceCaches(void) {
    ModelResourceScratch* scratch;
    int* p;
    gModelList = allocModelStruct(0x8c, (int)sizeof(u8*));
    gModelAnimCacheList = allocModelStruct(0xc4, (int)sizeof(u8*));
    scratch = mmAlloc(sizeof(*scratch), 0xa, 0);
    gModelResourceBuffer = scratch->ids;
    gModelAnimOffsetTable = scratch->offsets.animationMapOffsets;
    lbl_803DCB5C = (int*)scratch->offsets.opaque.tail;
    p = getCurrentDataFile(MLDF_FILEID_MODELS_TAB_A);
    if (p == NULL) {
        return;
    }
    gModelTabEntryCount = 0;
    while (*p != -1) {
        p++;
        gModelTabEntryCount++;
    }
    gModelTabEntryCount--;
    gModelAnimDataOffsetTable = getCurrentDataFile(MLDF_FILEID_ANIM_TAB_A);
    if (gModelAnimDataOffsetTable == NULL) {
        return;
    }
    lbl_803DCB58 = 0;
}

void ObjModel_InitScratchBuffers(void) {
    u8* c = getCache();
    gModelCacheBuffersA[0] = c;
    gModelCacheBuffersA[1] = c + 0x1000;
    gModelCacheBuffersA[2] = c + 0x2000;
    gModelCacheBuffersA[3] = c + 0x3000;
    c = getCache();
    gModelCacheBuffersB[0] = c;
    gModelCacheBuffersB[1] = c + 0x1000;
    gModelCacheBuffersB[2] = c + 0x1800;
    gModelCacheBuffersB[3] = c + 0x2000;
    gModelCacheBuffersB[4] = c + 0x3000;
    gModelCacheBuffersB[5] = c + 0x3800;
}

void ObjModel_InitRenderBuffers(void) {
    if ((PPCMfhid2() & 0x10000000) == 0) {
        void* cache = getCache();
        DCInvalidateRange(cache, 0x4000);
        LCEnable();
    }
    ObjModel_InitScratchBuffers();
    setGQR6_2(7, 4, 7, 4);
}

/* Integer address addition preserves MWCC's offset-before-buffer load order.
 * Keep the address wide enough for native pointers as well as the target. */
STATIC_ASSERT(sizeof(size_t) == sizeof(void*));

static inline void modelConsumeNormalChunk(u8* mtxs, u8* chunk, u32 i, u16* chunkBlocks, u8* chunkDst,
                                           void (*transform)(u8*, u8*, u8*, u8*, u8*, int)) {
    transform(mtxs + chunk[0x6c] * sizeof(ROMtx), mtxs + chunk[0x6d] * sizeof(ROMtx),
              gModelCacheBuffersA[(u8)((i & 1) * 2) + 1],
              (u8*)(chunk[0x72] + (size_t)gModelCacheBuffersA[(u8)((i & 1) * 2)]),
              (u8*)(chunk[0x72] + (size_t)gModelCacheBuffersA[(u8)((i & 1) * 2)]), *(u16*)(chunk + 0x70));
    memcpyToCache(chunkDst, gModelCacheBuffersA[(u8)((i & 1) * 2)], chunkBlocks[i & 1]);
}

void ObjModel_BlendNormalStream(u8* mtxs, ModelVtxAnimJob* job, u8* animData, u8** outs, int normalTriplets) {
    u16 chunkBlocks[2];
    u8* chunks = (u8*)job->chunks;

    setGQR7Packed(job->quantShift, 6, job->quantShift, 6);
    ObjModel_InitScratchBuffers();
    if (job->chunkCount != 0) {
        u8* chunk;
        int vtxBlocks;
        int weightBlocks;
        u32 i;
        u32 nextSlot;
        u8* lastChunk;

        chunk = chunks;
        vtxBlocks = (u32)((chunk[0x73] << 5) + 0x1f) >> 5;
        copyToCache(gModelCacheBuffersA[0], animData + *(s32*)(chunk + 0x60), vtxBlocks);
        chunkBlocks[0] = vtxBlocks;
        weightBlocks = (u32)(((chunk = chunks)[0x6f] << 5) + 0x1f) >> 5;
        copyToCache(gModelCacheBuffersA[1], *(u8**)(chunk + 0x64), weightBlocks);
        for (i = 0; i < (u32)(job->chunkCount - 1); i++) {
            int nextVtxBlocks;

            chunk = chunks + i * 0x74;
            nextVtxBlocks = (u32)((chunk[0xe7] << 5) + 0x1f) >> 5;
            nextSlot = (i + 1) & 1;
            copyToCache(gModelCacheBuffersA[(u8)(nextSlot * 2)], animData + *(s32*)(chunk + 0xd4), nextVtxBlocks);
            chunkBlocks[(i + 1) & 1] = nextVtxBlocks;
            {
                u8* nextChunk;
                int nextWeightBlocks = (u32)(((nextChunk = chunks + i * 0x74)[0xe3] << 5) + 0x1f) >> 5;
                copyToCache(gModelCacheBuffersA[(u8)((u8)(nextSlot * 2) + 1)], *(u8**)(nextChunk + 0xd8),
                            nextWeightBlocks);
            }
            cacheQueueWait(2);
            if ((u8)normalTriplets) {
                modelConsumeNormalChunk(mtxs, chunk, i, chunkBlocks, outs[i], ObjModel_TransformNormalTriplets);
            } else {
                modelConsumeNormalChunk(mtxs, chunk, i, chunkBlocks, outs[i], ObjModel_TransformVerticesLinear);
            }
        }
        lastChunk = chunks + i * 0x74;
        cacheQueueWait(0);
        if ((u8)normalTriplets) {
            modelConsumeNormalChunk(mtxs, lastChunk, i, chunkBlocks, outs[i], ObjModel_TransformNormalTriplets);
        } else {
            modelConsumeNormalChunk(mtxs, lastChunk, i, chunkBlocks, outs[i], ObjModel_TransformVerticesLinear);
        }
        cacheQueueWait(0);
    }
}

static inline u8* modelPrefetchNextVertexChunk(ModelVtxAnimJob* job, u32 i, u8* animData, u16* chunkBlocks,
                                               int* work) {
    u8* chunks;
    u32 nextBufferIndex;
    chunks = (u8*)job->chunks;
    *work = (u32)(((chunks + i * 0x74)[0xe7] << 5) + 0x1f) >> 5;
    nextBufferIndex = ((i + 1) & 1) * 2;
    copyToCache(gModelCacheBuffersA[(u8)(nextBufferIndex)], animData + *(s32*)(chunks + i * 0x74 + 0xd4), *work);
    chunkBlocks[(i + 1) & 1] = *work;
    {
        u8* nextChunk;
        int nextWeightBlocks = (u32)(((nextChunk = chunks + i * 0x74)[0xe3] << 5) + 0x1f) >> 5;
        copyToCache(gModelCacheBuffersA[(u8)((u8)(nextBufferIndex) + 1)], *(u8**)(nextChunk + 0xd8), nextWeightBlocks);
    }
    return chunks + i * 0x74;
}

static inline void modelConsumeVertexChunk(u8* mtxs, u8* chunk, u32 i, u16* chunkBlocks, u8* chunkDst, int* work) {
    *work = i & 1;
    ObjModel_TransformVerticesWithTranslation(
        mtxs + chunk[0x6c] * sizeof(ROMtx), mtxs + chunk[0x6d] * sizeof(ROMtx),
        gModelCacheBuffersA[(u8)((u32)*work * 2) + 1],
        (u8*)(chunk[0x72] + (size_t)gModelCacheBuffersA[(u8)((u32)*work * 2)]),
        (u8*)(chunk[0x72] + (size_t)gModelCacheBuffersA[(u8)((u32)*work * 2)]), *(u16*)(chunk + 0x70));
    memcpyToCache(chunkDst, gModelCacheBuffersA[(u8)((u32)*work * 2)], chunkBlocks[(u32)*work]);
}

void ObjModel_BlendVertexStream(u8* mtxs, ModelVtxAnimJob* job, u8* animData, s32* dstOffsets, u8* dstBase) {
    u16 chunkBlocks[2];
    u8* chunks = (u8*)job->chunks;

    setGQR7Packed(job->quantShift, 7, job->quantShift, 7);
    ObjModel_InitScratchBuffers();
    if (job->chunkCount != 0) {
        u8* chunk;
        int vtxBlocks;
        int weightBlocks;
        u32 i;
        int work;

        chunk = chunks;
        vtxBlocks = (u32)((chunk[0x73] << 5) + 0x1f) >> 5;
        copyToCache(gModelCacheBuffersA[0], animData + *(s32*)(chunk + 0x60), vtxBlocks);
        chunkBlocks[0] = vtxBlocks;
        weightBlocks = (u32)(((chunk = chunks)[0x6f] << 5) + 0x1f) >> 5;
        copyToCache(gModelCacheBuffersA[1], *(u8**)(chunk + 0x64), weightBlocks);
        for (i = 0; i < (u32)(job->chunkCount - 1); i++) {
            chunk = modelPrefetchNextVertexChunk(job, i, animData, chunkBlocks, &work);
            cacheQueueWait(2);
            modelConsumeVertexChunk(mtxs, chunk, i, chunkBlocks, dstBase + dstOffsets[i], &work);
        }
        chunk = chunks + i * 0x74;
        cacheQueueWait(0);
        modelConsumeVertexChunk(mtxs, chunk, i, chunkBlocks, dstBase + dstOffsets[i], &work);
        cacheQueueWait(0);
    }
}

void ObjModel_TransformVerticesWithTranslation(u8* matrixA, u8* matrixB, u8* weightPairs, u8* source,
                                               u8* destination, int count) {
    f32* ma = (f32*)matrixA;
    f32* mb = (f32*)matrixB;
    u8* w = weightPairs;
    s16* in = (s16*)source;
    s16* out = (s16*)destination;
    f32 scale = (f32)(1 << ((sGQR7Config >> 24) & 0x3f));
    f32 invScale = 1.0f / scale;
    f32 x, y, z, w0, w1, ox, oy, oz;
    int i;

    for (i = 0; i < count; i++) {
        w0 = __OSu8tof32(w) * (1.0f / 128.0f);
        w1 = __OSu8tof32(w + 1) * (1.0f / 128.0f);
        w += 2;
        x = (f32)fhReadBES16(&in[0]) * invScale;
        y = (f32)fhReadBES16(&in[1]) * invScale;
        z = (f32)fhReadBES16(&in[2]) * invScale;
        in += 3;
        ox = (ma[0] * x + ma[3] * y + ma[6] * z + ma[9]) * w0 + (mb[0] * x + mb[3] * y + mb[6] * z + mb[9]) * w1;
        oy = (ma[1] * x + ma[4] * y + ma[7] * z + ma[10]) * w0 + (mb[1] * x + mb[4] * y + mb[7] * z + mb[10]) * w1;
        oz = (ma[2] * x + ma[5] * y + ma[8] * z + ma[11]) * w0 + (mb[2] * x + mb[5] * y + mb[8] * z + mb[11]) * w1;
        out[0] = (s16)fhSwap16((u16)__OSf32tos16(ox * scale));
        out[1] = (s16)fhSwap16((u16)__OSf32tos16(oy * scale));
        out[2] = (s16)fhSwap16((u16)__OSf32tos16(oz * scale));
        out += 3;
    }
}

void ObjModel_TransformVerticesLinear(u8* matrixA, u8* matrixB, u8* weightPairs, u8* source, u8* destination,
                                      int count) {
    f32* ma = (f32*)matrixA;
    f32* mb = (f32*)matrixB;
    u8* w = weightPairs;
    s8* in = (s8*)source;
    s8* out = (s8*)destination;
    f32 scale = (f32)(1 << ((sGQR7Config >> 24) & 0x3f));
    f32 invScale = 1.0f / scale;
    f32 x, y, z, w0, w1, ox, oy, oz;
    int i;

    for (i = 0; i < count; i++) {
        w0 = __OSu8tof32(w) * (1.0f / 128.0f);
        w1 = __OSu8tof32(w + 1) * (1.0f / 128.0f);
        w += 2;
        x = __OSs8tof32(&in[0]) * invScale;
        y = __OSs8tof32(&in[1]) * invScale;
        z = __OSs8tof32(&in[2]) * invScale;
        in += 3;
        ox = (ma[0] * x + ma[3] * y + ma[6] * z) * w0 + (mb[0] * x + mb[3] * y + mb[6] * z) * w1;
        oy = (ma[1] * x + ma[4] * y + ma[7] * z) * w0 + (mb[1] * x + mb[4] * y + mb[7] * z) * w1;
        oz = (ma[2] * x + ma[5] * y + ma[8] * z) * w0 + (mb[2] * x + mb[5] * y + mb[8] * z) * w1;
        out[0] = __OSf32tos8(ox * scale);
        out[1] = __OSf32tos8(oy * scale);
        out[2] = __OSf32tos8(oz * scale);
        out += 3;
    }
}

void ObjModel_TransformNormalTriplets(u8* matrixA, u8* matrixB, u8* weightPairs, u8* source, u8* destination,
                                      int count) {
    f32* ma = (f32*)matrixA;
    f32* mb = (f32*)matrixB;
    u8* w = weightPairs;
    s8* in = (s8*)source;
    s8* out = (s8*)destination;
    f32 scale = (f32)(1 << ((sGQR7Config >> 24) & 0x3f));
    f32 invScale = 1.0f / scale;
    f32 x, y, z, w0, w1, ox, oy, oz;
    int i;
    int k;

    for (i = 0; i < count; i++) {
        w0 = __OSu8tof32(w) * (1.0f / 128.0f);
        w1 = __OSu8tof32(w + 1) * (1.0f / 128.0f);
        w += 2;
        for (k = 0; k < 3; k++) {
            x = __OSs8tof32(&in[0]) * invScale;
            y = __OSs8tof32(&in[1]) * invScale;
            z = __OSs8tof32(&in[2]) * invScale;
            in += 3;
            ox = (ma[0] * x + ma[3] * y + ma[6] * z) * w0 + (mb[0] * x + mb[3] * y + mb[6] * z) * w1;
            oy = (ma[1] * x + ma[4] * y + ma[7] * z) * w0 + (mb[1] * x + mb[4] * y + mb[7] * z) * w1;
            oz = (ma[2] * x + ma[5] * y + ma[8] * z) * w0 + (mb[2] * x + mb[5] * y + mb[8] * z) * w1;
            out[0] = __OSf32tos8(ox * scale);
            out[1] = __OSf32tos8(oy * scale);
            out[2] = __OSf32tos8(oz * scale);
            out += 3;
        }
    }
}

void setGQR6(u32 config) {
}

void setGQR7(u32 config) {
    sGQR7Config = config;
}
void setGQR7Packed(int loadScale, int loadType, int storeScale, int storeType) {
    setGQR7((((loadScale << 8) + loadType) << 16) | ((storeScale << 8) + storeType));
}

void setGQR6_2(int loadScale, int loadType, int storeScale, int storeType) {
    setGQR6((((loadScale << 8) + loadType) << 16) | ((storeScale << 8) + storeType));
}
void ObjModel_UnpackResourcePayload(u8* src, int srcSize, u8* dst, int dstSize) {
    ModelRenderInstrsState dstState;
    ModelRenderInstrsState srcState;
    u8* dstBits;
    u8* srcBits;
    int vertBits;
    u8* p;
    u8* end;
    int v;
    int t;

    memcpy(dst, src, *(u16*)(src + 2));
    srcBits = src + *(u16*)(dst + 2);
    dstBits = dst + *(u16*)(dst + 2);
    vertBits = dst[8] << 3;
    modelRenderInstrsState_init(&dstState, dstBits, (dstSize - *(u16*)(dst + 2)) << 3,
                                (dstSize - *(u16*)(dst + 2)) << 3);
    modelRenderInstrsState_init(&srcState, srcBits, (srcSize - *(u16*)(dst + 2)) << 3,
                                (srcSize - *(u16*)(dst + 2)) << 3);
    memset(dstBits, 0, dstSize - *(u16*)(dst + 2));
    p = dst + 0xa;
    end = dst + *(u16*)(dst + 2);
    while (p < end) {
        v = *(s16*)p;
        p += 2;
        t = v & 0xF;
        if (t != 0) {
            if (t < 0) {
                srcBits = (u8*)(uintptr_t)modelRenderCopyPackedSamples(&srcState, &dstState, dst[7], vertBits, t);
            } else {
                srcBits = modelRenderDecodeAdpcm(srcBits, dst[7], &dstState, vertBits, t);
            }
        }
    }
    *(u16*)dst &= ~0x20;
    if (*(u16*)(dst + 4) != 0) {
        u32 oldOff = *(u16*)(dst + 4);
        *(u16*)(dst + 4) = *(u16*)(dst + 2) + (vertBits >> 3) * (dst[7] + 2);
        *(u16*)(dst + 4) = (*(u16*)(dst + 4) + 7) & ~7;
        memcpy(dst + *(u16*)(dst + 4), src + *(u16*)(src + 4), srcSize - oldOff);
    }
}

int ObjModel_IsPackedResource(u8* resource) {
    return 0x0;
}

int ObjModel_GetUnpackedResourceSize(u8* resource, int baseSize) {
    return baseSize + resource[8] * resource[7];
}

Vec gModelJitterAxis = {1.0f, 0.0f, 0.0f};

char sModelAnimationBufferOverflowWarning[] = "Warning: Model animation buffer overflow!! size=%d\n";

u8* gModelCacheBuffersA[4];
