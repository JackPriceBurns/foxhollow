#ifndef MAIN_DLL_DUSTER_H_
#define MAIN_DLL_DUSTER_H_

#include "dlls/objects/201_Baddie.h"
#include "main/dll/wall_plane_state.h"
#include "game/objects/object.h"

void rachnopUpdateApproach(GameObject* obj, void* state);
void rachnopUpdateAttack(GameObject* obj, void* state);
void rachnopUpdateIdle(GameObject* obj, void* state);
void spittingEbaUpdateIdle(GameObject* obj, void* state);
void spittingEbaUpdateEngaged(GameObject* obj, void* state);

void rachnopInit(GameObject* unused, void* state);
void spittingEbaSpawnPollen(GameObject* obj, void* state);
void spittingEbaUpdateTimeOfDay(GameObject* obj, void* state);
void spittingEbaInit(GameObject* unused, void* state);
void wbInit(GameObject* unused, void* state);

void wallPlaneClampMoveTarget(float* outPos, WallPlaneState* plane, float lateral, float height);

extern u8 gDusterEbaMoveTable[];

#endif /* MAIN_DLL_DUSTER_H_ */
