#ifndef MAIN_DLL_DLL_0018_BONEPARTICLEEFFECT_H_
#define MAIN_DLL_DLL_0018_BONEPARTICLEEFFECT_H_

#include "dlls/object_descriptor.h"
#include "main/dll/partfx_interface.h"
#include "main/dll/boneparticleeffect_interface.h"
#include "game/objects/object.h"

typedef struct BoneParticleEffectDllInterfaceCallbacks {
    void* slot02;
    void (*slot03)(void);
    void (*slot04)(void);
    void (*spawnAtBones)(GameObject* obj, int effectId, void* extraArg, u8 probability,
                         const PartFxSpawnParams* spawnParams);
    void (*slot06)(void);
    void (*update)(void* ctx, int renderParam, GameObject* obj);
    void (*slot08)(void);
    void* slot09;
} BoneParticleEffectDllInterfaceCallbacks;

RESOURCE_DESCRIPTOR_TYPE(BoneParticleEffectDllInterface, BoneParticleEffectDllInterfaceCallbacks);

STATIC_ASSERT(sizeof(BoneParticleEffectDllInterface) == 0x38);
STATIC_ASSERT(offsetof(BoneParticleEffectDllInterface, interface.spawnAtBones) == 0x24);
STATIC_ASSERT(offsetof(BoneParticleEffectDllInterface, interface.update) == 0x2C);

extern BoneParticleEffectDllInterface boneParticleEffect_funcs;

void boneParticleEffect_func08_nop(void);
void boneParticleEffect_func06_nop(void);
void boneParticleEffect_func04_nop(void);
void boneParticleEffect_func03_nop(void);
void boneParticleEffect_release(void);
void boneParticleEffect_update(void* ctx, int renderParam, GameObject* obj);
void boneParticleEffect_initialise(void);
void boneParticleEffect_spawnAtBones(GameObject* obj, int effectId, void* extraArg, u8 probability,
                                     const PartFxSpawnParams* spawnParams);

#endif /* MAIN_DLL_DLL_0018_BONEPARTICLEEFFECT_H_ */
