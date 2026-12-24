#ifndef MAIN_CAMERA_OBJECT_H_
#define MAIN_CAMERA_OBJECT_H_

#include "game/objects/object_fwd.h"
#include "global.h"
#include "main/dll/DR/dr_types.h"
#include "main/objanim_internal.h"
#include "main/track_hit_results.h"

/* The shared transform prefix stops before camera-owned collision storage.
 * It is not an ObjAnimComponent: animation and model fields do not follow it. */
typedef struct CameraTransform {
    s16 rotX;
    s16 rotY;
    s16 rotZ;
    s16 flags;
    f32 rootMotionScale;
    union {
        struct {
            f32 localPosX;
            f32 localPosY;
            f32 localPosZ;
        };
        Vec3f localPos;
    };
    union {
        struct {
            f32 worldPosX;
            f32 worldPosY;
            f32 worldPosZ;
        };
        Vec3f worldPos;
    };
    u8 unknown24[0x0C];
    GameObject* parent;
} CameraTransform;

STATIC_ASSERT(sizeof(CameraTransform) == 0x34);
STATIC_ASSERT(offsetof(CameraTransform, localPos) == 0x0C);
STATIC_ASSERT(offsetof(CameraTransform, worldPos) == 0x18);
STATIC_ASSERT(offsetof(CameraTransform, parent) == 0x30);

/*
 * The camera controller and the camera-mode DLLs share this object. On the
 * original 32-bit target they described it with two separate structs whose
 * fields overlapped by offset. Keeping those structs separate on a native
 * host is unsafe: every pointer in ObjAnimComponent widens, while the manual
 * padding in the controller's copy does not.
 *
 */
typedef struct CameraObject {
    union {
        CameraTransform anim;
        struct {
            s16 yaw;
            s16 pitch;
            s16 roll;
            s16 transformFlags;
            f32 scale;
            f32 localX;
            f32 localY;
            f32 localZ;
            union {
                struct {
                    f32 worldX;
                    f32 worldY;
                    f32 worldZ;
                };
                f32 worldPosition[3];
            };
            u8 unknown24[0x0C];
            GameObject* localFrameObj;
            TrackHitResults collisionResults;
        };
        struct {
            u8 padToFocus[offsetof(ObjAnimComponent, targetObj)];
            /* Camera control uses the animation component; modes use its owning object. */
            union {
                ObjAnimComponent* focusObj;
                GameObject* focusObject;
            };
            u8 padToAnimEnd[sizeof(ObjAnimComponent) - (offsetof(ObjAnimComponent, targetObj) + sizeof(void*))];
        };
    };

    u16 objectFlags;
    u16 cameraObjectReserved;

    union {
        struct {
            f32 prevLocalX;
            f32 prevLocalY;
            f32 prevLocalZ;
        };
        Vec3f savedLocalPos;
    };
    f32 fovY;
    f32 prevWorldX;
    f32 prevWorldY;
    f32 prevWorldZ;
    f32 focusMoveAverage;
    f32 focusMoveHistory[5];
    f32 overrideWorldX;
    f32 overrideWorldY;
    f32 overrideWorldZ;
    u8 padE8[0xF4 - 0xE8];
    f32 blendProgress;
    f32 blendStep;
    u8 padFC[0x100 - 0xFC];
    s16 blendDeltaYaw;
    s16 blendDeltaPitch;
    s16 blendDeltaRoll;
    s16 blendStartYaw;
    s16 blendStartPitch;
    s16 blendStartRoll;
    f32 blendStartX;
    f32 blendStartY;
    f32 blendStartZ;
    f32 blendStartFovY;
    GameObject* overrideTarget;
    GameObject* targetReticleOverride;
    GameObject* currentTarget;
    GameObject* targetReticleFocus;
    f32 ceilingNormalY;
    f32 floorNormalY;
    f32 targetDistance;
    u8 targetKind;
    u8 blendCurveMode;
    u8 pad13A;
    s8 letterboxTargetOffset;
    s8 letterboxStep;
    u8 overrideWorldPosPending;
    u8 unk13E;
    u8 queuedBlendFlags;
    u8 frameFlags;
    u8 targetFlags;
    u8 cameraCollisionActive;
    BitFlags8 smoothingFlags;
    u8 cameraTailReserved[4];
    int unk148;
} CameraObject;

STATIC_ASSERT(offsetof(CameraObject, yaw) == 0x00);
STATIC_ASSERT(offsetof(CameraObject, localX) == 0x0C);
STATIC_ASSERT(offsetof(CameraObject, worldX) == 0x18);
STATIC_ASSERT(offsetof(CameraObject, worldPosition) == 0x18);
STATIC_ASSERT(offsetof(CameraObject, localFrameObj) == 0x30);
STATIC_ASSERT(offsetof(CameraObject, focusObj) == 0xA4);

STATIC_ASSERT(offsetof(CameraObject, collisionResults) == 0x34);
STATIC_ASSERT(offsetof(CameraObject, collisionResults.radii) == 0x74);
STATIC_ASSERT(offsetof(CameraObject, collisionResults.surfaceTypes) == 0x84);
STATIC_ASSERT(offsetof(CameraObject, collisionResults.queryTypes) == 0x88);
STATIC_ASSERT(offsetof(CameraObject, collisionResults.hitCount) == 0xA0);
STATIC_ASSERT(offsetof(CameraObject, collisionResults.hitMask) == 0xA2);
STATIC_ASSERT(offsetof(CameraObject, focusObject) == 0xA4);

/* These relationships, rather than legacy byte offsets, are the native ABI. */
STATIC_ASSERT(offsetof(CameraObject, anim.parent) == offsetof(CameraObject, localFrameObj));
STATIC_ASSERT(offsetof(ObjAnimComponent, targetObj) == offsetof(CameraObject, focusObj));
STATIC_ASSERT(offsetof(CameraObject, objectFlags) == sizeof(ObjAnimComponent));

#endif /* MAIN_CAMERA_OBJECT_H_ */
