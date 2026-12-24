#include <dolphin/types.h>

u16 dspMixerCycles[32] = {0x05be, 0x0b7c, 0x0b7c, 0x113a, 0x08b6, 0x116c, 0x116c, 0x1a22, 0x09a6, 0x134c, 0x134c,
                          0x1cf2, 0x0e97, 0x1d2e, 0x1d2e, 0x2bc5, 0x0b7c, 0x0d3a, 0x0b7c, 0x0d3a, 0x0b7c, 0x0d3a,
                          0x0b7c, 0x0d3a, 0x134c, 0x1637, 0x134c, 0x1637, 0x134c, 0x1637, 0x134c, 0x1637};
u32 gBombPlantSporeLightAttenuationFar = 0x42a00000;
u32 gBombPlantSporeLightAttenuationNear = 0x42480000;
u32 gCamClimbDefaultDistanceScale = 0x3f000000;
u32 gCamClimbDefaultEndMaxHeight = 0x42480000;
u32 gCamClimbDefaultEndMinHeight = 0xc2480000;
u32 gCamClimbDefaultHeightAdjustRate = 0x3d4ccccd;
u32 gCamClimbDegreesToBinaryAngle = 0x43360b61;
u32 gCamClimbDistanceSmoothRate = 0x3cf5c28f;
u32 gCamClimbHalfCircleBinaryAngle = 0x47000000;
u32 gCamClimbPi = 0x40490fdb;
u32 gCamClimbTraceOrbitRadius = 0x40a00000;
u32 gCamClimbTraceRadius = 0x40800000;
u32 gGameTextFadeLimit = 0x42f00000;
u32 gGameUiAngleDivisor = 0x47000000;
u32 gGameUiPi = 0x40490fdb;
u16 gItdPanDelayTable[128] = {
    0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0001, 0x0001,
    0x0001, 0x0001, 0x0001, 0x0001, 0x0001, 0x0002, 0x0002, 0x0002, 0x0002, 0x0002, 0x0003, 0x0003, 0x0003,
    0x0003, 0x0003, 0x0004, 0x0004, 0x0004, 0x0004, 0x0005, 0x0005, 0x0005, 0x0006, 0x0006, 0x0006, 0x0007,
    0x0007, 0x0007, 0x0008, 0x0008, 0x0008, 0x0009, 0x0009, 0x0009, 0x000a, 0x000a, 0x000a, 0x000b, 0x000b,
    0x000c, 0x000c, 0x000c, 0x000d, 0x000d, 0x000d, 0x000e, 0x000e, 0x000f, 0x000f, 0x000f, 0x0010, 0x0010,
    0x0011, 0x0011, 0x0011, 0x0012, 0x0012, 0x0013, 0x0013, 0x0013, 0x0014, 0x0014, 0x0014, 0x0015, 0x0015,
    0x0016, 0x0016, 0x0016, 0x0017, 0x0017, 0x0017, 0x0018, 0x0018, 0x0018, 0x0019, 0x0019, 0x0019, 0x001a,
    0x001a, 0x001a, 0x001b, 0x001b, 0x001b, 0x001c, 0x001c, 0x001c, 0x001c, 0x001d, 0x001d, 0x001d, 0x001d,
    0x001d, 0x001e, 0x001e, 0x001e, 0x001e, 0x001e, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f, 0x001f,
    0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020, 0x0020};
u32 gLightmapDegToBamScale = 0x43360ccd;
u8 gLoadingScreenTextures[0x40000] __attribute__((aligned(32)));
u32 gMagicPlantBuzzStartDist = 0x42480000;
u32 gMagicPlantBuzzStopDist = 0x428c0000;
u32 gMagicPlantHitLightScale = 0x3c656042;
u32 gMagicPlantHitReactAnimStep = 0x3cf5c28f;
u32 gMagicPlantIdleAnimStep = 0x3ba3d70a;
u32 gMapBlockWorldSize = 0x44200000;
u8 gModelRootRotX[0x10] __attribute__((aligned(8)));
u8 gModelRootRotY[0x10] __attribute__((aligned(8)));
u8 gModelRootRotZ[0x10] __attribute__((aligned(8)));
u32 gModelVertexScale = 0x3b800000;
const f64 gPauseMenuGridCursorScale = 0.5;
u8 gPauseMenuPlayerMapCell[0x10] __attribute__((aligned(8)));
u32 gPauseMenuPodiumBaseY = 0xc0066666;
u32 gPauseMenuRingScale = 0x3a800000;
u32 gShaderDefaultTimeOfDay = 0x4727f800;
u32 gTexIndMtxScale = 0x3d800000;
u8 gTexLightmapFogColor[0x10] __attribute__((aligned(8)));
u8 gTexShaderFogColor[0x10] __attribute__((aligned(8)));
u32 gTitleScreenInitAlphaMax = 0x437f0000;
u32 gTitleScreenInitFadeFrames = 0x41f00000;
u32 gTrackPackedCoordScale = 0x3e000000;
u8 gVoxMapsSlotTimers[0x60] __attribute__((aligned(8)));
u32 gWcPushBlockAngleScale = 0x47000000;
u32 gWcPushBlockBobAmplitude = 0x40400000;
u32 gWcPushBlockBobAngleSpeed = 0x437a0000;
u32 gWcPushBlockControllerSearchRange = 0x47c35000;
u32 gWcPushBlockMaxSlideSpeed = 0x3fc00000;
u32 gWcPushBlockMinSlideSpeed = 0xbfc00000;
u32 gWcPushBlockPi = 0x40490fdb;
u32 gWcPushBlockSlideAccel = 0x3d4ccccd;
u32 gWcPushBlockSlideSfxMaxSpeed = 0x3fa00000;
u32 gWcPushBlockSlideSfxMaxVolume = 0x42fe0000;
u32 gWcPushBlockSlideSfxVolumeRange = 0x42fc0000;
u32 hudElementOpacity = 0x437f0000;
u32 lbl_803DE704 = 0x00000000;
u32 lbl_803DE708 = 0x3b800000;
u32 lbl_803DE70C = 0x3f000000;
u32 lbl_803DE710 = 0x40800000;
u32 lbl_803DEBB0 = 0xffffffff;
u32 lbl_803DEBCC = 0x00000000;
u32 lbl_803DEBDC = 0x3f800000;
u32 lbl_803DEBFC = 0x3f000000;
u32 lbl_803DEC28 = 0xc37a0000;
u32 lbl_803DEC40 = 0x3b800000;
u32 lbl_803DED38 = 0x3f000000;
u32 lbl_803DED40 = 0x3e000000;
u32 lbl_803DEDC0 = 0x42fe0000;
u32 lbl_803DEDD0 = 0x3d800000;
u32 lbl_803DEDE0 = 0x3c800000;
u32 lbl_803DEDF0 = 0x3f8ccccd;
u32 lbl_803DEDF4 = 0x3f99999a;
u32 lbl_803DEDFC = 0x3d000000;
u32 lbl_803DEE14 = 0x42ab0000;
u32 lbl_803DEE18 = 0x432a8000;
u32 lbl_803DEE1C = 0x437f8000;
u32 lbl_803E19A0 = 0x00000000;
u32 lbl_803E1CF0 = 0x00000000;
u32 lbl_803E1D00 = 0x00000000;
u32 lbl_803E1EC4 = 0x41200000;
u32 lbl_803E1F30 = 0x42a00000;
u32 lbl_803E1F34 = 0x43a00000;
u32 lbl_803E2010 = 0x3e99999a;
u32 lbl_803E204C = 0x3ca3d70a;
u32 lbl_803E209C = 0x43d9999a;
u32 lbl_803E20B8 = 0x43800000;
const f64 lbl_803E2128 = 0.00390625;
u32 lbl_803E3750 = 0x3c800000;
u32 lbl_803E3858 = 0x3f800000;
u32 lbl_803E385C = 0x00000000;
u32 lbl_803E3870 = 0x3f4ccccd;
u32 lbl_803E3874 = 0x42c80000;
u32 lbl_803E3878 = 0x40490fdb;
u32 lbl_803E387C = 0x47000000;
u32 lbl_803E3880 = 0x3b83126f;
u32 lbl_803E3890 = 0x3c23d70a;
u32 lbl_803E6CE0 = 0x3f800000;
u32 lbl_803E6D24 = 0x00000000;
u32 lbl_803E6D2C = 0x40000000;
u32 lbl_803E6D34 = 0x43960000;
u32 lbl_803E6D38 = 0x3f800000;
u32 lbl_803E6D54 = 0x3f800000;
u32 lbl_803E6D5C = 0x40000000;
u32 lbl_803E6D60 = 0x42820000;
u32 lbl_803E6D64 = 0x00000000;
u32 lbl_803E6D68 = 0x3e800000;
u32 lbl_803E6D78 = 0x3f000000;
u32 lbl_803E6F6C = 0x44bb8000;
u32 lbl_803E6F70 = 0x41500000;
u32 lbl_803E6F74 = 0x3d23d70a;
u32 lbl_803E6F78 = 0x41100000;
u32 lbl_803E6F7C = 0x3d4ccccd;
u32 lbl_803E6F80 = 0x3e4ccccd;
u32 lbl_803E6F84 = 0xbdcccccd;
u32 lbl_803E6F88 = 0x45f3c000;
u32 lbl_803E6F8C = 0x45ea6000;
u32 lbl_803E6F90 = 0x45fa0000;
u32 lbl_803E6F94 = 0x3de147ae;
u32 lbl_803E6F98 = 0x467ffc00;
u32 lbl_803E6F9C = 0x3d8f5c29;
u32 lbl_803E6FA0 = 0x45dac000;
u32 lbl_803E6FA4 = 0x3c23d70a;
u32 lbl_803E6FA8 = 0x453b8000;
u32 lbl_803E6FAC = 0x447a0000;
u32 lbl_803E6FB0 = 0x3f400000;
u32 lbl_803E6FB4 = 0x3fc00000;
u32 lbl_803E6FB8 = 0x3fcccccd;
u32 lbl_803E6FBC = 0x40000000;
u32 lbl_803E6FC4 = 0xc1700000;
u32 lbl_803E6FC8 = 0xc28c0000;
u32 lbl_803E6FCC = 0x42700000;
u32 lbl_803E6FD0 = 0x42dc0000;
u32 lbl_803E6FD4 = 0x3e19999a;
u32 lbl_803E6FD8 = 0x3ca3d70a;
u32 lbl_803E6FDC = 0x43340000;
u32 lbl_803E6FE0 = 0x42b40000;
u32 lbl_803E6FE4 = 0x44160000;
u32 lbl_803E6FE8 = 0x43af0000;
u32 lbl_803E6FEC = 0x443b8000;
u32 lbl_803E6FF0 = 0x43960000;
u32 lbl_803E6FF4 = 0x44400000;
u32 lbl_803E6FF8 = 0x420c0000;
u32 lbl_803E6FFC = 0x40800000;
u32 lbl_803E7000 = 0x437f0000;
u32 lbl_803E7C20 = 0x37c8dde4;
u32 lbl_803E7C24 = 0xa71f16c1;
u32 lbl_803E7C28 = 0x3f7fff58;
u32 lbl_803E7C2C = 0xaf9dd246;
u32 lbl_803E7C30 = 0x1e7bd924;
u32 lbl_803E7C34 = 0x37c90f99;
u32 lbl_803E7C38 = 0xa7254d5e;
u32 lbl_803E7C3C = 0x159f0fc2;
u32 lbl_803E7C40 = 0x3f800000;
u32 lbl_803E7C44 = 0xaf9de9c9;
u32 lbl_803E7C48 = 0x1e81d7ad;
u32 lbl_803E7C4C = 0x8ca72f37;
u32 lbl_803E7C50 = 0x37c90fda;
u32 lbl_803E7C54 = 0xa7255dd4;
u32 lbl_803E7C58 = 0x15a32d1e;
u32 lbl_803E7C5C = 0x83967acc;
u32 lbl_803E7C60 = 0xaf9de9e6;
u32 lbl_803E7C64 = 0x1e81e0ee;
u32 lbl_803E7C68 = 0x8caae2bd;
u32 lbl_803E7C6C = 0x00000767;
u32 lbl_803E7EA4 = 0x00000000;
u32 lbl_803E7EE0 = 0x3f800000;
u32 lbl_803E7F14 = 0x3e4ccccd;
u16 pbOffsets[12] = {0x000a, 0x000c, 0x0018, 0x000e, 0x0010, 0x001a, 0x0012, 0x0014, 0x0016, 0x0000, 0x0000, 0x0000};
u32 sInpMidiCtrlFullResetPreset[34] = {
    0x00000000, 0x0000007f, 0x0000407f, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00007f7f, 0x7f7f0000, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x40000000, 0x40000000};
u32 sInpMidiCtrlMaskedResetPreset[34] = {
    0xff00ffff, 0xffffffff, 0xffffff7f, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xff00ffff,
    0xffffffff, 0xffffff7f, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0x00000000, 0xff00ffff,
    0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff,
    0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 0x40ffffff, 0xffff0000};
u8 sSynthFadeUnit[0x10] __attribute__((aligned(8)));
u8 sp[0x10] __attribute__((aligned(8)));
u32 widescreenAspect = 0x3fe38e39;
