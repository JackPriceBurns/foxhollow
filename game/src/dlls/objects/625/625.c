/*
 * DLL 625 - a rideable hover-pad object in the
 * Drakor (DR) levels that follows a ROM spline/curve network.
 *
 * initMain seeds the pad onto its curve and selects a behaviour mode
 * from its placement subtype; updateMain advances the pad along the
 * active curve each step, applying a sinusoidal vertical bob, banking
 * the model toward its travel direction, and steering the object
 * toward the curve sample point. updateDirection polls the reverse game
 * bit and flips the commanded speed. advanceToNextSegment advances the
 * walker's node chain, picks the next path point in the network (masked
 * vs unmasked branch by walk direction) and rebuilds the staged hermite
 * endpoint and tangent sets for that segment. handlePathPointEvent
 * dispatches the per-node event ids: speed flips (bounce), state changes,
 * camera shake / view offset while the player is riding, and the game
 * bits that gate the ride. render emits the trailing particle spray on a
 * frame cadence.
 *
 * Curve/velocity state lives in the object's extra block
 * (DrakorHoverpadState, 0x17c bytes), whose flags / pathFlags members
 * carry the ride and path-event bits.
 */
#include "dlls/objects/625_DrakorHoverpad.h"
#include "main/gamebit_ids.h"
#include "dlls/objects/common/vehicle.h"
#include "dolphin/mtx/vec.h"
#include "MSL_C/PPCEABI/bare/H/math_api.h"
#include "main/curve.h"
#include "main/frame_timing.h"
#include "main/gamebits.h"
#include "sys/objects.h"
#include "main/object_render.h"
#include "main/objprint.h"
#include "main/objtype.h"
#include "main/vecmath.h"
#include "main/audio/sfx.h"
#include "main/dll/dll_0282_barrelgener.h"
#include "main/dll/rom_curve_interface.h"
#include "main/dll/rom_curve_def.h"
#include "game/objects/object.h"
#include "main/audio/sfx_trigger_ids.h"
#include "dlls/object_descriptor.h"
#include "dlls/objects/589_BossDrakor.h"
#include "main/camera_shake.h"
#include "main/obj_path.h"
#include "main/obj_query.h"
#include "main/objhits.h"
#include "main/pi_dolphin.h"
#include "dolphin/gx/GXFrameBuffer.h"

/* placement subtype id (desc[0]) selecting the pad behaviour mode */
#define DRAKORHOVERPAD_SUBTYPE_TRACKING 1812 /* tracks/yaws toward a nearby object */
#define DRAKORHOVERPAD_SUBTYPE_FREE     1048 /* free curve-follow, no tracking */
#define DRAKORHOVERPAD_HIT_VOLUME_SLOT  8

#define ABS_EXPR(value) ((value) >= 0.0f ? value : -value)

f32 gDrakorHoverpadMtx[16];

#define DRAKORHOVERPAD_SPEED_STEP 2.0f

#define DRAKORHOVERPAD_PAL50_SPEED_SCALE 0.7545f
f32 gDrakorHoverpadSteerMaxSpeed = 5.0f;
s16 gDrakorHoverpadRollScale = 3;
f32 gDrakorHoverpadCameraOffsetY = 5.0f;
f32 gDrakorHoverpadCameraOffsetZ = -40.0f;

void drakorhoverpad_resetPendingMotion(GameObject* obj) {
    DrakorHoverpadState* p = obj->extra;
    DrakorHoverpadPathFlags* g = &p->pathFlags;
    if (g->p6 != 0) {
        g->p6 = 0;
        p->commandSpeed = DRAKORHOVERPAD_SPEED_STEP;
    }
}

void drakorhoverpad_getLookTargetYaw(GameObject* obj, int sel, int* out) {
    switch (sel) {
    case 2:
        *out = obj->anim.rotX;
        break;
    case 3:
        *out = 0x1000;
        break;
    case 4:
        *out = 1;
        break;
    }
}

void drakorhoverpad_handleRiderScale(GameObject* obj, f32 scale) {
    f32* mtx;
    MatrixTransform pos;
    mtx = (f32*)ObjPath_GetPointModelMtx(obj, 0);
    pos.x = 0.0f;
    pos.y = 10.0f;
    pos.z = 0.0f;
    pos.rotX = 0;
    pos.rotY = 0;
    pos.rotZ = 0;
    pos.scale = scale / obj->anim.modelInstance->rootMotionScaleBase;
    setMatrixFromObjectPos(gDrakorHoverpadMtx, &pos);
    mtx44_mult(gDrakorHoverpadMtx, mtx, gDrakorHoverpadMtx);
    objSetModelMatrixOverride(gDrakorHoverpadMtx);
}

void drakorhoverpad_resetToRomListPosition(void) {
}

int drakorhoverpad_getRacePosition(void) {
    return 0;
}

f32 drakorhoverpad_getNormalizedSpeed(GameObject* obj, f32* out) {
    *out = 5.0f;
    return 0.0f;
}

void drakorhoverpad_getPlayerAnim(GameObject* obj, f32* outFloat, int* outFlag) {
    *outFloat = 0.0f;
    *outFlag = 0;
}

void drakorhoverpad_setMountState(void) {
}

int drakorhoverpad_getMountState(void) {
    return 0;
}

void drakorhoverpad_getCameraPosition(GameObject* obj, f32* ox, f32* oy, f32* oz) {
    MatrixTransform pos;
    f32 mtx[16];
    GameObject* src = Obj_GetPlayerObject();
    if (src == NULL) {
        src = obj;
    }
    pos.x = src->anim.localPosX;
    pos.y = src->anim.localPosY;
    pos.z = src->anim.localPosZ;
    pos.rotX = src->anim.rotX;
    pos.rotY = src->anim.rotY;
    pos.rotZ = src->anim.rotZ;
    pos.scale = 1.0f;
    setMatrixFromObjectPos(mtx, &pos);
    Matrix_TransformPoint(mtx, 0.0f, gDrakorHoverpadCameraOffsetY, gDrakorHoverpadCameraOffsetZ, ox, oy, oz);
}

static void drakorhoverpad_initPathCurve(GameObject* obj, DrakorHoverpadState* p) {
    int curveArg = 0x2a;

    (*gRomCurveInterface)->initCurve(&p->curve, (void*)obj, 300.0f, &curveArg, -1);
    Curve_AdvanceAlongPath(&p->curve.curve, 0.01f);
}

static f32 drakorhoverpad_getHermiteTangentSin(RomCurveDef** nodePtr, int angle) {
    return DRAKORHOVERPAD_SPEED_STEP *
           ((f32)(u32)(*nodePtr)->tangentMag * mathSinf(3.1415927f * (f32)angle / 32768.0f));
}

static f32 drakorhoverpad_getHermiteTangentCos(RomCurveDef** nodePtr, int angle) {
    return DRAKORHOVERPAD_SPEED_STEP *
           ((f32)(u32)(*nodePtr)->tangentMag * mathCosf(3.1415927f * (f32)angle / 32768.0f));
}

int drakorhoverpad_getDismountSide(void) {
    return 1;
}

int drakorhoverpad_canDismount(GameObject* obj) {
    DrakorHoverpadState* p = obj->extra;
    return p->pathFlags.f04 == 0;
}

void drakorhoverpad_getRiderPosition(GameObject* obj, f32* ox, f32* oy, f32* oz) {
    *ox = obj->anim.localPosX;
    *oy = 10.0f + obj->anim.localPosY;
    *oz = obj->anim.localPosZ;
}

int drakorhoverpad_getMountSide(void) {
    return 1;
}

int drakorhoverpad_canMount(GameObject* obj) {
    DrakorHoverpadState* p = obj->extra;
    return p->pathFlags.f04;
}

int drakorhoverpad_pickMaskedNextPoint(RomCurveDef* pad, int exclude, int maxIndex) {
    int collected[4];
    int pt;
    int count;
    u32 bit;
    int i;

    count = 0;
    bit = 1;
    for (i = 0; i < 4; i++) {
        pt = pad->linkIds[i];
        if (pt > -1 && (pad->backwardLinkMask & bit) != 0 && pt != exclude) {
            collected[count++] = pt;
        }
        bit <<= 1;
    }
    if (count != 0) {
        if (maxIndex != -1 && maxIndex > count - 1) {
            maxIndex = count - 1;
        }
        if (maxIndex == -1) {
            maxIndex = randomGetRange(0, count - 1);
        }
        return collected[maxIndex];
    }
    return -1;
}

int drakorhoverpad_pickUnmaskedNextPoint(RomCurveDef* pad, int exclude, int maxIndex) {
    int collected[4];
    int pt;
    int count;
    u32 bit;
    int i;

    count = 0;
    bit = 1;
    for (i = 0; i < 4; i++) {
        pt = pad->linkIds[i];
        if (pt > -1 && (pad->backwardLinkMask & bit) == 0 && pt != exclude) {
            collected[count++] = pt;
        }
        bit <<= 1;
    }
    if (count != 0) {
        if (maxIndex != -1 && maxIndex > count - 1) {
            maxIndex = count - 1;
        }
        if (maxIndex == -1) {
            maxIndex = randomGetRange(0, count - 1);
        }
        return collected[maxIndex];
    }
    return -1;
}

int drakorhoverpad_advanceToNextSegment(RomCurveWalker* curve, int maxIndex) {
    void* cur;
    int result;

    if (curve == NULL) {
        return 1;
    }
    cur = curve->currentNode;
    if (cur == NULL || curve->nextNode == NULL) {
        return 1;
    }
    curve->previousNode = cur;
    curve->currentNode = curve->nextNode;
    memcpy(curve->hermX, curve->hermX2, 16);
    memcpy(curve->hermY, curve->hermY2, 16);
    memcpy(curve->hermZ, curve->hermZ2, 16);
    if (curve->curve.dir != 0) {
        result = drakorhoverpad_pickMaskedNextPoint((RomCurveDef*)curve->currentNode, -1, maxIndex);
    } else {
        result = drakorhoverpad_pickUnmaskedNextPoint((RomCurveDef*)curve->currentNode, -1, maxIndex);
    }
    if (result != -1) {
        curve->nextNode = (*gRomCurveInterface)->getById(result);
        if (curve->nextNode != NULL) {
            if (curve->curve.dir != 0) {
                curve->hermX2[0] = curve->currentNode->x;
                curve->hermX2[1] = curve->previousNode->x;
                curve->hermX2[2] =
                    drakorhoverpad_getHermiteTangentSin(&curve->currentNode, curve->currentNode->yaw << 8);
                curve->hermX2[3] =
                    drakorhoverpad_getHermiteTangentSin(&curve->previousNode, curve->previousNode->yaw << 8);
                curve->hermY2[0] = curve->currentNode->y;
                curve->hermY2[1] = curve->previousNode->y;
                curve->hermY2[2] =
                    drakorhoverpad_getHermiteTangentSin(&curve->currentNode, curve->currentNode->pitch << 8);
                curve->hermY2[3] =
                    drakorhoverpad_getHermiteTangentSin(&curve->previousNode, curve->previousNode->pitch << 8);
                curve->hermZ2[0] = curve->currentNode->z;
                curve->hermZ2[1] = curve->previousNode->z;
                curve->hermZ2[2] =
                    drakorhoverpad_getHermiteTangentCos(&curve->currentNode, curve->currentNode->yaw << 8);
                curve->hermZ2[3] =
                    drakorhoverpad_getHermiteTangentCos(&curve->previousNode, curve->previousNode->yaw << 8);
            } else {
                curve->hermX2[0] = curve->currentNode->x;
                curve->hermX2[1] = curve->nextNode->x;
                curve->hermX2[2] =
                    drakorhoverpad_getHermiteTangentSin(&curve->currentNode, curve->currentNode->yaw << 8);
                curve->hermX2[3] = drakorhoverpad_getHermiteTangentSin(&curve->nextNode, curve->nextNode->yaw << 8);
                curve->hermY2[0] = curve->currentNode->y;
                curve->hermY2[1] = curve->nextNode->y;
                curve->hermY2[2] =
                    drakorhoverpad_getHermiteTangentSin(&curve->currentNode, curve->currentNode->pitch << 8);
                curve->hermY2[3] = drakorhoverpad_getHermiteTangentSin(&curve->nextNode, curve->nextNode->pitch << 8);
                curve->hermZ2[0] = curve->currentNode->z;
                curve->hermZ2[1] = curve->nextNode->z;
                curve->hermZ2[2] =
                    drakorhoverpad_getHermiteTangentCos(&curve->currentNode, curve->currentNode->yaw << 8);
                curve->hermZ2[3] = drakorhoverpad_getHermiteTangentCos(&curve->nextNode, curve->nextNode->yaw << 8);
            }
            if (curve->curve.count != 0) {
                curvesSetupMoveNetworkCurve(&curve->curve);
            }
            if (curve->curve.dir != 0) {
                Curve_AdvanceAlongPath(&curve->curve, -1.0f);
            } else {
                Curve_AdvanceAlongPath(&curve->curve, 1.0f);
            }
            return 0;
        }
    } else {
        curve->nextNode = NULL;
    }
    return 1;
}

int drakorhoverpad_updateDirection(GameObject* obj) {
    DrakorHoverpadState* p = obj->extra;
    DrakorHoverpadFlags* f = &p->flags;

    if (f->b40 == 0) {
        if (f->state > 3) {
            if (p->speed == 0.0f) {
                f->state = 0;
            }
        }
    }
    if (f->b01 != mainGetBit(GAMEBIT_DRBOT_HoverPadReverse)) {
        f->b01 ^= 1;
        p->commandSpeed = -p->commandSpeed;
        if (f->state == 3) {
            f->state = 0;
            p->commandSpeed = DRAKORHOVERPAD_SPEED_STEP;
        }
        if (f->state == 4) {
            f->state = 0;
            p->commandSpeed = -2.0f;
        }
        if (f->b40 != 0) {
            if (p->commandSpeed == 0.0f) {
                p->commandSpeed = (f->b01 != 0) ? -2.0f : DRAKORHOVERPAD_SPEED_STEP;
            }
        }
        Sfx_PlayFromObject(obj, SFXTRIG_id_309);
    }
    return 0;
}

static void drakorhoverpad_bounce(GameObject* obj, DrakorHoverpadState* p) {
    GameObject* player;
    f32 shakeMag;

    player = Obj_GetPlayerObject();
    p->speed = 0.8f * -p->speed;
    p->commandSpeed = 0.0f;
    if (player->anim.parent == (void*)obj) {
        CameraShake_Enable();
        if (p->speed >= 0.0f) {
            shakeMag = p->speed;
        } else {
            shakeMag = -p->speed;
        }
        CameraShake_SetOffset(shakeMag);
    }
}

int drakorhoverpad_handlePathPointEvent(GameObject* obj, u8 eventCode, u8 subCode, int* out) {
    DrakorHoverpadState* p = obj->extra;
    DrakorHoverpadFlags* f = &p->flags;
    DrakorHoverpadPathFlags* g = &p->pathFlags;
    GameObject* player;
    f32 absP;
    f32 cur;
    f32 half;

    half = 0.5f;
    player = Obj_GetPlayerObject();
    *out = -1;
    switch (eventCode) {
    case 1:
        drakorhoverpad_bounce(obj, p);
        break;
    case 3:
        if (f->b40 != 0) {
            break;
        }
        if (p->speed <= 0.0f) {
            break;
        }
        if (f->bit80 != 0) {
            break;
        }
        drakorhoverpad_bounce(obj, p);
        return 1;
    case 4:
        if (p->speed <= 0.0f) {
            break;
        }
        if (f->b40 != 0) {
            mainSetBits(GAMEBIT_DRBOT_HoverPadRelated0660, 1);
        } else if (mainGetBit(GAMEBIT_DRBOT_HoverPadRouteOpen) == 0) {
            mainSetBits(GAMEBIT_DRBOT_HoverPadHalted, 1);
            f->state = 1;
            p->commandSpeed = 0.0f;
        } else {
            p->targetSpeed += (p->commandSpeed < 0.0f) ? -2.0f : DRAKORHOVERPAD_SPEED_STEP;
        }
        break;
    case 9:
        if (p->speed >= 0.0f) {
            break;
        }
        if (mainGetBit(GAMEBIT_DRBOT_HoverPadRouteOpen) == 0) {
            f->state = 1;
            p->commandSpeed = 0.0f;
        } else {
            p->targetSpeed += (p->commandSpeed < 0.0f) ? -2.0f : DRAKORHOVERPAD_SPEED_STEP;
        }
        break;
    case 5:
        if (f->b40 != 0) {
            break;
        }
        f->state = 2;
        break;
    case 6:
        if (f->b40 != 0) {
            break;
        }
        p->targetSpeed += (p->commandSpeed < 0.0f) ? -3.0f : 3.0f;
        break;
    case 7:
        if (p->commandSpeed <= 0.0f) {
            f->state = 3;
            p->commandSpeed = 0.0f;
            Sfx_PlayFromObject(obj, SFXTRIG_id_30b);
        }
        break;
    case 17:
        if (p->commandSpeed >= 0.0f) {
            f->state = 4;
            p->commandSpeed = 0.0f;
            Sfx_PlayFromObject(obj, SFXTRIG_id_30b);
        }
        break;
    case 10:
        if (g->p1 == 0) {
            break;
        }
        if (mainGetBit(GAMEBIT_DRBOT_HoverPadRelated0689) != 0) {
            break;
        }
        mainSetBits(GAMEBIT_DRBOT_HoverPadRelated0689, 1);
        break;
    case 11:
        if (g->p1 == 0) {
            break;
        }
        if (player->anim.parent != (void*)obj) {
            break;
        }
        mainSetBits(GAMEBIT_DRBOT_HoverPadRidden068A, 1);
        break;
    case 12:
        if (g->p1 == 0) {
            break;
        }
        if (player->anim.parent != (void*)obj) {
            break;
        }
        mainSetBits(GAMEBIT_DRBOT_HoverPadRidden068B, 1);
        break;
    case 13:
        if (mainGetBit(GAMEBIT_DRBOT_HoverPadRidden068A) == 0) {
            break;
        }
        if (p->commandSpeed >= 0.0f) {
            drakorhoverpad_bounce(obj, p);
        }
        break;
    case 14:
        if (g->p1 == 0) {
            break;
        }
        if (p->commandSpeed <= 0.0f) {
            drakorhoverpad_bounce(obj, p);
        }
        break;
    case 15:
        if (f->b40 != 0) {
            break;
        }
        mainSetBits(GAMEBIT_DRBOT_HoverPadHalted, 1);
        break;
    case 16:
        absP = ABS_EXPR(p->commandSpeed);
        cur = p->commandSpeed;
        if (DRAKORHOVERPAD_SPEED_STEP == absP) {
            p->commandSpeed = cur * half;
        } else {
            p->commandSpeed = DRAKORHOVERPAD_SPEED_STEP * cur;
        }
        Sfx_PlayFromObject(obj, SFXTRIG_id_309);
        break;
    case 20:
        g->f10 = !g->f10;
        break;
    case 21:
        g->p6 = 1;
        p->commandSpeed = 0.0f;
        break;
    }
    switch (subCode) {
    case 8:
        if (mainGetBit(GAMEBIT_DRBOT_HoverPadLeverActivated) != 0) {
            *out = 1;
        } else {
            *out = 0;
        }
        break;
    case 2:
        mainSetBits(GAMEBIT_DRBOT_HoverPadRelated07BA, 1);
        break;
    case 18:
        *out = 0;
        break;
    case 19:
        *out = 1;
        break;
    }
    return 1;
}

int drakorhoverpad_getExtraSize(void) {
    return sizeof(DrakorHoverpadState);
}

int drakorhoverpad_getObjectTypeId(void) {
    return 0;
}

void drakorhoverpad_free(GameObject* obj) {
    objFreeObjectType(obj, DRAKORHOVERPAD_OBJGROUP);
    objFreeObjectType(obj, VEHICLE_OBJECT_GROUP);
}

void drakorhoverpad_render(GameObject* obj, int p2, int p3, int p4, int p5, char visible) {
    DrakorHoverpadState* p = obj->extra;
    if (visible) {
        objRenderModelAndHitVolumes(obj, p2, p3, p4, p5, 1.0f);
        p->frameCounter += framesThisStep;
        if (p->frameCounter == 0 || p->frameCounter > 10) {
            p->frameCounter = 0;
            p->particleEmitAX = obj->anim.localPosX + randomGetRange(-30, 30);
            p->particleEmitAY = obj->anim.localPosY;
            p->particleEmitAZ = obj->anim.localPosZ + randomGetRange(-30, 30);
            p->particleEmitBX = obj->anim.localPosX + randomGetRange(-120, 120);
            p->particleEmitBY = obj->anim.localPosY - 40.0f;
            p->particleEmitBZ = obj->anim.localPosZ + randomGetRange(-120, 120);
        }
    }
}

void drakorhoverpad_hitDetect(void) {
}

void drakorhoverpad_updateMain(GameObject* obj) {
    DrakorHoverpadState* p = obj->extra;
    RomCurveWalker* curve;
    DrakorHoverpadPlacement* placement = (DrakorHoverpadPlacement*)obj->anim.placementData;
    DrakorHoverpadFlags* f = &p->flags;
    DrakorHoverpadPathFlags* g = &p->pathFlags;
    int evOut;
    Vec diff;
    f32 curvePos[3];
    f32 phase;
    GameObject* nearest;
    int c;
    int clamped;
    f32 spd;

    Obj_GetPlayerObject();
    if (drakorhoverpad_updateDirection(obj) != 0) {
        return;
    }
    if (f->bit20 == 0) {
        f->bit20 = mainGetBit(ObjAnim_ReadPlacementS16(&obj->anim, &(placement->activateGameBit)));
        p->targetSpeed = 0.0f;
        if (f->bit20 != 0) {
            drakorhoverpad_initPathCurve(obj, p);
            obj->anim.localPosX = p->curve.curve.sample[0];
            obj->anim.localPosY = p->curve.curve.sample[1];
            obj->anim.localPosZ = p->curve.curve.sample[2];
            p->commandSpeed = 2.0f;
            Sfx_PlayFromObject(obj, SFXTRIG_id_308);
            Sfx_PlayFromObject(obj, SFXTRIG_id_30a);
        }
        return;
    }
    curve = &p->curve;
    if (g->f08 != 0) {
        int angle = (s16)getAngle(sqrtf(curve->curve.tangent[0] * curve->curve.tangent[0] +
                                        curve->curve.tangent[2] * curve->curve.tangent[2]),
                                  curve->curve.tangent[1]);
        f32 wobbleY;
        f32 limit;

        phase = 3.1415927f * (f32)angle / 32768.0f;
        wobbleY = -0.7f * mathCosf(phase);
        limit = 0.1f * (0.7f * mathSinf(phase));
        if (f->b40 != 0) {
            f32 absH = ABS_EXPR(p->commandSpeed);
            f32 absV = ABS_EXPR(p->speed);

            if (absV > absH + 2.0f) {
                limit += 2.0f;
            }
        }
        if (f->state != 0) {
            limit += 2.0f;
        }
        p->speed = p->targetSpeed + (p->speed + wobbleY);

        if (ABS_EXPR(p->speed) < limit) {
            p->speed = p->commandSpeed;
        } else {
            p->speed += p->speed > p->commandSpeed ? -limit : limit;
        }
        ObjHits_SetHitVolumeSlot(&obj->anim, DRAKORHOVERPAD_HIT_VOLUME_SLOT, 1, 0);
    } else {
        ObjHits_DisableObject(obj);
        p->speed = p->commandSpeed;
        gDrakorHoverpadSteerMaxSpeed = 2.0f * p->commandSpeed;
    }
    if (p->speed < 0.0f) {
        (*gRomCurveInterface)->setClosed(&p->curve, 1);
    } else {
        (*gRomCurveInterface)->setClosed(&p->curve, 0);
    }
    p->targetSpeed = 0.0f;
#if defined(VERSION_GSAP01) || defined(VERSION_GSAP01_rev1)
    if (gRenderModeObj != &GXEurgb60Hz480IntDf) {
        p->speed = p->speed * (DRAKORHOVERPAD_PAL50_SPEED_SCALE * timeDelta);
    }
#endif
    if (p->speed != 0.0f) {
        Curve_AdvanceAlongPath(&curve->curve, p->speed);
        c = curve->curve.dir;
        if ((c == 0 && curve->curve.idx != 0) || (c != 0 && curve->curve.idx == 0)) {
            if (drakorhoverpad_handlePathPointEvent(obj, (u8)((RomCurveDef*)curve->currentNode)->action,
                                                    (u8)((RomCurveDef*)curve->nextNode)->action, &evOut) != 0) {
                drakorhoverpad_advanceToNextSegment(curve, evOut);
            }
        }
    }
    curvePos[0] = curve->curve.sample[0];
    curvePos[1] = curve->curve.sample[1];
    curvePos[2] = curve->curve.sample[2];
    curvePos[1] = curvePos[1] + (1.0f + mathSinf(3.1415927f * (f32)(int)p->anglePhase / 32768.0f));
    p->anglePhase = (s16)(p->anglePhase + framesThisStep * 0x320);
    if (g->f10 != 0) {
        nearest = objGetNearestTypeTo(BOSSDRAKOR_OBJGROUP, obj, 0);
        if (nearest != NULL) {
            s16 yawDelta = Obj_GetYawDeltaToObject(obj, nearest, 0);
            yawDelta = (yawDelta < -0x200) ? -0x200 : ((yawDelta > 0x200) ? 0x200 : yawDelta);
            c = yawDelta;
            obj->anim.rotX += (s16)c;
            if (obj->anim.rotY != 0) {
                yawDelta = obj->anim.rotY;
                if (yawDelta < -0x100) {
                    yawDelta = -0x100;
                } else if (yawDelta > 0x100) {
                    yawDelta = 0x100;
                }
                obj->anim.rotY -= (s16)yawDelta;
            }
            obj->anim.rotZ = (s16)(c * gDrakorHoverpadRollScale);
        }
    } else {
        s16 yawDelta;

        phase = sqrtf(curve->curve.tangent[0] * curve->curve.tangent[0] +
                      curve->curve.tangent[2] * curve->curve.tangent[2]);
        yawDelta = (s16)(getAngle(curve->curve.tangent[0], curve->curve.tangent[2]) + 0x8000) - obj->anim.rotX;
        obj->anim.rotY = (s16)getAngle(curve->curve.tangent[1], phase);
        if (yawDelta < -0x800) {
            clamped = -0x800;
        } else if (yawDelta > 0x800) {
            clamped = 0x800;
        } else {
            clamped = yawDelta;
        }
        c = (s16)clamped;
        obj->anim.rotZ = (s16)(p->speed < 0.0f ? c : -c);
        obj->anim.rotX += (s16)(c < -0x100 ? -0x100 : c > 0x100 ? 0x100 : c);
        c = obj->anim.rotY;
        if (c < -0x64) {
            c = -0x64;
        } else if (c > 0x64) {
            c = 0x64;
        }
        obj->anim.rotY = c;
    }
    PSVECSubtract((Vec*)curvePos, (Vec*)&obj->anim.localPosX, &diff);
    spd = gDrakorHoverpadSteerMaxSpeed;
    Obj_SteerVelocityTowardVector(obj, (Vec3f*)&obj->anim.velocityX, &diff, spd, spd / 30.0f, 0.3f);
    PSVECAdd((Vec*)&obj->anim.localPosX, (Vec*)&obj->anim.velocityX, (Vec*)&obj->anim.localPosX);
}

void drakorhoverpad_initMain(GameObject* obj, void* desc) {
    DrakorHoverpadState* p = obj->extra;
    DrakorHoverpadFlags* f = &p->flags;
    DrakorHoverpadPathFlags* g = &p->pathFlags;
    DrakorHoverpadPlacement* placement = (DrakorHoverpadPlacement*)desc;
    f32 initialSpeed;

    obj->anim.rotX = (s16)(placement->rotXByte << 8);
    p->unk118 = (f32)placement->unk1a;
    initialSpeed = 0.0f;
    p->speed = initialSpeed;
    f->bit20 = 0;
    f->b40 = 1;
    p->unk170 = 0;
    p->unk11C = initialSpeed;
    p->unk120 = initialSpeed;
    p->frameCounter = 0;
    switch (placement->base.objectId) {
    case DRAKORHOVERPAD_SUBTYPE_TRACKING:
        g->f10 = 1;
        g->f04 = 1;
        g->f08 = 0;
        break;
    case DRAKORHOVERPAD_SUBTYPE_FREE:
        g->f10 = 0;
        g->f04 = 0;
        g->f08 = 1;
        break;
    }
    objAddObjectType(obj, DRAKORHOVERPAD_OBJGROUP);
    objAddObjectType(obj, VEHICLE_OBJECT_GROUP);
}

void drakorhoverpad_release(void) {
}

void drakorhoverpad_initialise(void) {
}

OBJECT_INIT_ADAPTER(gDrakorHoverPadObjDescriptorInitAdapter, drakorhoverpad_initMain, obj, placement)
OBJECT_HIT_DETECT_ADAPTER(gDrakorHoverPadObjDescriptorHitDetectAdapter, drakorhoverpad_hitDetect)
OBJECT_RENDER_ADAPTER(gDrakorHoverPadObjDescriptorRenderAdapter, drakorhoverpad_render, obj, arg2, arg3, arg4, arg5, visible)
OBJECT_FREE_ADAPTER(gDrakorHoverPadObjDescriptorFreeAdapter, drakorhoverpad_free, obj)
OBJECT_TYPE_ID_ADAPTER(gDrakorHoverPadObjDescriptorTypeIdAdapter, drakorhoverpad_getObjectTypeId)
OBJECT_EXTRA_SIZE_ADAPTER(gDrakorHoverPadObjDescriptorExtraSizeAdapter, drakorhoverpad_getExtraSize)

VEHICLE_CAN_MOUNT_ADAPTER(gDrakorHoverPadObjDescriptorCanMountAdapter, drakorhoverpad_canMount, obj)
VEHICLE_MOUNT_SIDE_ADAPTER(gDrakorHoverPadObjDescriptorMountSideAdapter, drakorhoverpad_getMountSide)
VEHICLE_CAN_DISMOUNT_ADAPTER(gDrakorHoverPadObjDescriptorCanDismountAdapter, drakorhoverpad_canDismount, obj)
VEHICLE_DISMOUNT_SIDE_ADAPTER(gDrakorHoverPadObjDescriptorDismountSideAdapter, drakorhoverpad_getDismountSide)
VEHICLE_MOUNT_STATE_ADAPTER(gDrakorHoverPadObjDescriptorMountStateAdapter, drakorhoverpad_getMountState)
VEHICLE_SET_MOUNT_STATE_ADAPTER(gDrakorHoverPadObjDescriptorSetMountStateAdapter, drakorhoverpad_setMountState)
VEHICLE_RACE_POSITION_ADAPTER(gDrakorHoverPadObjDescriptorRacePositionAdapter, drakorhoverpad_getRacePosition)
VEHICLE_RESET_POSITION_ADAPTER(gDrakorHoverPadObjDescriptorResetPositionAdapter, drakorhoverpad_resetToRomListPosition)

RESOURCE_ACQUIRE_ADAPTER(gDrakorHoverPadObjDescriptorAcquire, drakorhoverpad_initialise)

VehicleDescriptor gDrakorHoverPadObjDescriptor = {
    {
        {
            0,
            0,
            0,
            OBJECT_DESCRIPTOR_FLAGS_24_SLOTS,
        },
        gDrakorHoverPadObjDescriptorAcquire,
        drakorhoverpad_release,
    },
    {
        0,
        gDrakorHoverPadObjDescriptorInitAdapter,
        drakorhoverpad_updateMain,
        gDrakorHoverPadObjDescriptorHitDetectAdapter,
        gDrakorHoverPadObjDescriptorRenderAdapter,
        gDrakorHoverPadObjDescriptorFreeAdapter,
        gDrakorHoverPadObjDescriptorTypeIdAdapter,
        gDrakorHoverPadObjDescriptorExtraSizeAdapter,
        gDrakorHoverPadObjDescriptorCanMountAdapter,
        gDrakorHoverPadObjDescriptorMountSideAdapter,
        drakorhoverpad_getRiderPosition,
        gDrakorHoverPadObjDescriptorCanDismountAdapter,
        gDrakorHoverPadObjDescriptorDismountSideAdapter,
        drakorhoverpad_getCameraPosition,
        gDrakorHoverPadObjDescriptorMountStateAdapter,
        gDrakorHoverPadObjDescriptorSetMountStateAdapter,
        drakorhoverpad_getPlayerAnim,
        drakorhoverpad_getNormalizedSpeed,
        gDrakorHoverPadObjDescriptorRacePositionAdapter,
        gDrakorHoverPadObjDescriptorResetPositionAdapter,
        drakorhoverpad_handleRiderScale,
        drakorhoverpad_getLookTargetYaw,
    },
};
