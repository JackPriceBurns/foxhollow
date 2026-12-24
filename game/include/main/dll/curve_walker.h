#ifndef MAIN_DLL_CURVE_WALKER_H_
#define MAIN_DLL_CURVE_WALKER_H_

#include "global.h"
#include "main/curve_types.h"

struct RomCurveDef;

/* Curve interpolation state and the three route nodes spanning its segments. */
typedef struct RomCurveWalker {
    Curve curve;
    struct RomCurveDef* previousNode;
    struct RomCurveDef* currentNode;
    struct RomCurveDef* nextNode;
    f32 hermX[4];  /* 0xA8: hermite endpoints+tangents, X */
    f32 hermX2[4]; /* 0xB8: previous-segment X set */
    f32 hermY[4];  /* 0xC8 */
    f32 hermY2[4]; /* 0xD8 */
    f32 hermZ[4];  /* 0xE8 */
    f32 hermZ2[4]; /* 0xF8 */
} RomCurveWalker;

STATIC_ASSERT(offsetof(RomCurveWalker, curve) == 0x00);
STATIC_ASSERT(offsetof(RomCurveWalker, previousNode) == 0x9C);
STATIC_ASSERT(offsetof(RomCurveWalker, currentNode) == 0xA0);
STATIC_ASSERT(offsetof(RomCurveWalker, nextNode) == 0xA4);
STATIC_ASSERT(offsetof(RomCurveWalker, hermX) == 0xA8);
STATIC_ASSERT(sizeof(RomCurveWalker) == 0x108);

#endif /* MAIN_DLL_CURVE_WALKER_H_ */
