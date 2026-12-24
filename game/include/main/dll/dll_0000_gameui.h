#ifndef MAIN_DLL_DLL_0000_GAMEUI_H_
#define MAIN_DLL_DLL_0000_GAMEUI_H_

#include "types.h"
#include "main/texture.h"

/* Shared struct layouts for the in-game GameUI / HUD / C-menu subsystem
 * exposed through DLL 0. Field offsets are recovered from the EN v1.0 asm. */

typedef struct ArwingMissionBriefing {
    u16 textMission; /* 0x00 text ID for mission briefing */
    u16 textGoBack;  /* 0x02 text ID for going back unnecessarily */
    u16 textDone;    /* 0x04 text ID for returning when done */
    s32 streamId08;  /* 0x08 */
    s32 streamId0C;  /* 0x0c */
    s32 streamId10;  /* 0x10 */
    u16 unk14;     /* 0x14 */
    u16 bit_id;    /* 0x16 */
    u8 thresh;     /* 0x18 */
    u16 bitCompletedArea;     /* 0x1a */
} ArwingMissionBriefing;   /* sizeof = 0x1c */

typedef struct {
    s16 id;       /* 0x00 */
    u16 x;        /* 0x02 */
    u16 y;        /* 0x04 */
    s16 ofs6;     /* 0x06 */
    u8 trailX;    /* 0x08 */
    u8 trailY;    /* 0x09 */
    u8 count;     /* 0x0a */
    s8 xOffset;   /* 0x0b */
    s8 navDown;   /* 0x0c item index below this one */
    s8 navUp;     /* 0x0d item index above this one */
    s8 navLeft;   /* 0x0e item index left of this one */
    s8 navRight;  /* 0x0f item index right of this one */
    f32 scale;    /* 0x10 */
    s32 textId14; /* 0x14 */
    s32 textId;   /* 0x18 */
    u8 hint;      /* 0x1c */
} GridEntry; /* sizeof = 0x20 */

typedef struct {
    u16 unk0;
    u16 gameTextId;
} HighScoreTitleIdEntry;

typedef struct {
    int streamId;
    u16 textId;
    u8 panelType;
    u8 npcDialogue;
    u16 box;
} HeadDisplayEntry;

typedef enum HeadDisplayId {
    HEADDISP_FLY1RING,
    HEADDISP_FLY3RINGS,
    HEADDISP_FLY5RINGS,
    HEADDISP_FLY10RINGS,
    HEADDISP_FLY7RINGS,
    HEADDISP_GOODFLYING,
    HEADDISP_NEWHIGHSCORE,
    HEADDISP_FORCEFIELDDOWN,
    HEADDISP_WELLDONE,
    HEADDISP_GOODJOBFOX,
    HEADDISP_MISSEDGOLDRING,
    HEADDISP_WATCHOUTMINES,
    HEADDISP_CAREFULFOX,
    HEADDISP_DANGERAHEAD,
    HEADDISP_KEEPGOING,
    HEADDISP_LOOKOUTFOX,
    HEADDISP_ENEMYAPPROACHING,
    HEADDISP_SHOOTBIGASTEROIDS,
    HEADDISP_USETHEBOMB,
    HEADDISP_GOTRINGS,
    HEADDISP_NOTGOTRINGS,
    HEADDISP_COUNT, //number of entries, not a valid entry
} HeadDisplayId;

typedef struct {
    s16 bitA;
    s16 bitB;
    u8 numFuel; //fuel cells needed
    u8 unk5;
    s16 gameTextId; //ID of place name
} NeededFuelCells;

STATIC_ASSERT(sizeof(NeededFuelCells) == 0x8);

typedef enum HudStatusSlot {
    HUD_STATUS_HEALTH,
    HUD_STATUS_TRICKY_FOOD,
    HUD_STATUS_MAGIC,
    HUD_STATUS_SCARABS,
    HUD_STATUS_BOMB_SPORES,
    HUD_STATUS_UNKNOWN_5,
    HUD_STATUS_UNKNOWN_6,
    HUD_STATUS_MAX_HEALTH,
    HUD_STATUS_MAX_MAGIC,
    HUD_STATUS_TRICKY_ENERGY,
    HUD_STATUS_FIREFLIES,
    HUD_STATUS_MOON_SEEDS,
    HUD_STATUS_FUEL_CELLS,
    HUD_STATUS_COUNT
} HudStatusSlot;

typedef struct {
    u8 pad000[0x190];
    int times190[12]; /* 0x190 */
    Texture* hudTextures[0x66];
    s16 texIds358[0x28];       /* 0x358 */
    void* textures3A8[0x28];   /* 0x3a8 */
    u8 itemFlags[0x40];        /* 0x448 */
    u8 enabled[0x40];          /* 0x488 */
    u8 closeMode[0x40];        /* 0x4c8 */
    u8 auxiliaryBytes[0x40];   /* 0x508 */
    s16 textIds[0x40];         /* 0x548 */
    s16 auxiliaryValues[0x40]; /* 0x5c8 */
    int usedBits[0x40];        /* 0x648 */
    int activeBits[0x40];      /* 0x748 */
    int ownedBits[0x40];       /* 0x848 */
    s16 itemSlots[0x40];
    struct Texture* itemTextures[0x40]; /* 0x9c8 */
    f32 statusAnimation[HUD_STATUS_COUNT];
    f32 statusOpacity[HUD_STATUS_COUNT];
    int statusPrevious[HUD_STATUS_COUNT];
    u8 statusGameBitSet[HUD_STATUS_COUNT];
    u8 padB71[0xB74 - 0xB71];
    int statusValue[HUD_STATUS_COUNT];
    u8 padBA8[0xBB8 - 0xBA8];
    int visibleItemStates[7];          /* 0xbb8 */
    void* visibleItemTextures[7];      /* 0xbd4 */
    struct GameObject* ringIcons[3];   /* 0xbf0 */
    struct GameObject* ringModels[3];  /* 0xbfc */
    u8 padC08[0x18];                   /* 0xc08 */
    struct GameObject* anims[4];       /* 0xc20 */
    struct GameObject* menuObjects[2]; /* 0xc30 */
} CMenuHud;

STATIC_ASSERT(offsetof(CMenuHud, statusAnimation) == 0xAC8);
STATIC_ASSERT(offsetof(CMenuHud, statusOpacity) == 0xAFC);
STATIC_ASSERT(offsetof(CMenuHud, statusPrevious) == 0xB30);
STATIC_ASSERT(offsetof(CMenuHud, statusGameBitSet) == 0xB64);
STATIC_ASSERT(offsetof(CMenuHud, statusValue) == 0xB74);

extern u32 gGameUiHudAnimObjIds[6];

/* extern-cleanup: defining-file public prototypes */
void pauseMenuAnimateCarousel(void);
void pauseMenuInit(void);
void pauseMenuDoSave(void);
void pauseMenuRenderSlotShadow(void);
void GameUI_airMeterInitType0(int a, int b, int c);
void GameUI_airMeterRun(int value);
void GameUI_airMeterSetField24(f32 value);
void GameUI_airMeterSetShutdown(void);
void GameUI_airMeterShutdown(void);
void GameUI_finishNpcDialogue(void);
void GameUI_requestPlayerStatsSnapshot(void);
s16 GameUI_getSubpageGamebit(void);
void GameUI_func0E(u8 value);
void GameUI_showMinimapInfoText(s32 textId, s32 posY, s32 posX);
void GameUI_showItemInfoPopup(s16 itemGamebit, int displayDuration, int itemCount);
void GameUI_showItemInfoPopupByTexture(s16 textureId, int displayDuration, int itemCount);
void GameUI_gameTextShowNpcDialogue(s32 id, s32 unusedA, s32 unusedB, s32 disableInput);
void GameUI_hudDraw(int a, int b, int c);
void GameUI_initAirMeter(int a, int b);
void GameUI_initialise(void);
int GameUI_isAnyItemBeingUsed(void);
int GameUI_isItemBeingUsed(s32 id);
s32 GameUI_isOneOfItemsBeingUsed(s32* ids, int count);
void GameUI_release(void);
int GameUI_frameStart(void);
void GameUI_setInputOverride(int buttons, s16 stickX, s16 stickY);
void GameUI_setUnusedHudSetting(u8 value);
void GameUI_unselectAllItems(void);
void GameUI_frameEnd(void);
s32 CMenu_GetState(void);
void CMenu_SetShouldClose(int value);
void fearTestMeterSetRange(u8 start, u8 end, s16 position);

int cMenuGetSelectedItem(void);
void drawHudBox(s16 x, s16 y, s16 width, s16 height, u8 alpha, u8 flags);
u8 pauseMenuGetTokenConfirmFlag(void);
int registerNewScore(s8 tableId, int score, u8 kind, int mode);
void timeListPromptOpen(void);
void GameUI_releaseMenuResources(void);
void gameUiEndOverlayView(void);
void CMenu_SetFadeCounter(s16 value);
void showHelpText(s16 val);
u8 getWorldMapVoiceoverTimer(void);
void Pause_SetDisabled(u8 disabled);
void Pause_ResetMenuFrameCounter(void);
s32 isTalkingToNpc(void);
void setShowWorldMapHud(u8 visible);

void forceAButtonIcon(int icon);
void gameUiBeginOverlayView(f32 fov, f32 x, f32 y);

#endif /* MAIN_DLL_DLL_0000_GAMEUI_H_ */
