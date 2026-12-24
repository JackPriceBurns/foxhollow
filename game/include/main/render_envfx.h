#ifndef MAIN_RENDER_ENVFX_H_
#define MAIN_RENDER_ENVFX_H_

#include "types.h"

int getEnvfxActImmediately(void* source, void* target, u16 index, int flags);
int getEnvfxAct(void* source, void* target, u16 index, int flags);

/* Map-owned state shared by environment-action DLLs. */
extern int gSky2EnvfxActIndices[2];
extern int gCloudActionEnvfxActIndices[2];

#endif /* MAIN_RENDER_ENVFX_H_ */
