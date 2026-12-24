#ifndef MAIN_SHADER_MAP_H_
#define MAIN_SHADER_MAP_H_

#include "game/objects/object.h"
#include "main/map_block.h"
#include "main/map_texture_state.h"
#include "main/model_render_instrs.h"

void mapLoadForObject(int mapId, GameObject* obj);
void mapDebugRender(ModelRenderInstrsState* state);
int mapBlockIsInViewFrustum(int bx, int bz, struct MapBlockData* block);
void loadMapForCameraPos(float x, float y, float z);
MapTextureOverride* mapTextureOverrideGetEntry(int idx);

extern const f32 gMapBlockWorldSize;

#endif /* MAIN_SHADER_MAP_H_ */
