#include "global.h"
#include "battle_pike.h"
#include "battle_pyramid.h"
#include "battle_pyramid_bag.h"
#include "bg.h"
#include "debug.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "event_object_lock.h"
#include "event_scripts.h"
#include "fake_rtc.h"
#include "fieldmap.h"
#include "field_effect.h"
#include "field_player_avatar.h"
#include "field_specials.h"
#include "field_weather.h"
#include "field_screen_effect.h"
#include "frontier_pass.h"
#include "frontier_util.h"
#include "gpu_regs.h"
#include "international_string_util.h"
#include "item_menu.h"
#include "item_use.h"
#include "misc_menu.h"
#include "link.h"
#include "load_save.h"
#include "main.h"
#include "menu.h"
#include "new_game.h"
#include "option_menu.h"
#include "overworld.h"
#include "palette.h"
#include "party_menu.h"
#include "pokedex.h"
#include "pokenav.h"
#include "rtc.h"
#include "safari_zone.h"
#include "save.h"
#include "scanline_effect.h"
#include "script.h"
#include "sound.h"
#include "strings.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "trainer_card.h"
#include "window.h"
#include "union_room.h"
#include "dexnav.h"
#include "wild_encounter.h"
#include "constants/battle_frontier.h"
#include "constants/rgb.h"
#include "constants/songs.h"


// Menu actions
enum
{
    MENU_ACTION_POKEVIAL,
    MENU_ACTION_PC,
    MENU_ACTION_DEXNAV,
    MENU_ACTION_TIME_CHANGER,
    MENU_ACTION_INFINITE_REPEL_ON,
    MENU_ACTION_INFINITE_REPEL_OFF,
    MENU_ACTION_AUTO_RUN_ON,
    MENU_ACTION_AUTO_RUN_OFF,
    MENU_ACTION_FOLLOWERS_ON,
    MENU_ACTION_FOLLOWERS_OFF,
    MENU_ACTION_STAT_EDITOR,
    MENU_ACTION_POKEVIAL2,
    MENU_ACTION_BALL_CHANGER,
    MENU_ACTION_MISC,
    MENU_ACTION_CURRENT_VERSION
};

// IWRAM common
bool8 (*gMenuCallback2)(void);

// EWRAM
EWRAM_DATA static u8 sMiscMenuCursorPos = 0;
EWRAM_DATA static u8 sStartClockWindowId2 = 0;
EWRAM_DATA static u8 sNumMiscMenuActions = 0;
EWRAM_DATA static u8 sCurrentMiscMenuActions[9] = {0};
EWRAM_DATA static s8 sInitMiscMenuData[2] = {0};

static bool8 ShouldCallbackFadeToBlack(void);

// Menu action callbacks
static bool8 MiscMenuPCCallback(void);
static bool8 MiscMenuPlayerNameCallback(void);
static bool8 MiscMenuDexNavCallback(void);
static bool8 MiscMenuAutoRunCallback(void);
static bool8 MiscMenuFollowersCallback(void);
static bool8 MiscMenuTimeChangerCallback(void);
static bool8 MiscMenuPokeVialCallback(void);
static bool8 MiscMenuPokeVial2Callback(void);
static bool8 MiscMenuMiscCallback(void);
static bool8 MiscMenuCurrentVersionCallback(void);
static void HideMiscMenuWindowMisc(void);

// Menu callbacks
static bool8 HandleMiscMenuInput(void);

// Task callbacks
static void MiscMenuTask(u8 taskId);
static bool8 FieldCB_ReturnToFieldMiscMenu(void);

static const struct WindowTemplate sWindowTemplate_StartClock = {
    .bg = 0, 
    .tilemapLeft = 243, 
    .tilemapTop = 1, 
    .width = 10, // If you want to shorten the dates to Sat., Sun., etc., change this to 9
    .height = 6, 
    .paletteNum = 15,
    .baseBlock = 0x30
};

static const u8 gText_MenuPokeVial[] = _("POKé Vial");
static const u8 gText_MenuPokeVial2[] = _("NUZVAIL");
//static const u8 gText_MenuDexNav[] = _("DexNav");
static const u8 gText_TimeChanger[] = _("TIME");
static const u8 gText_AutoRunOn[] = _("{COLOR GREEN}{SHADOW LIGHT_GREEN}AUTO RUN");
static const u8 gText_AutoRunOff[] = _("{COLOR RED}{SHADOW LIGHT_RED}AUTO RUN");
static const u8 gText_MenuPC[] = _("PC");
static const u8 gText_MenuBallChanger[] = _("BALL CHANGER (W.I.P)");

static const struct MenuAction sMiscMenuItems[] =
{
    [MENU_ACTION_POKEVIAL]              = {COMPOUND_STRING("Portable Healer"), {.u8_void = MiscMenuPokeVialCallback}},
    [MENU_ACTION_PC]                    = {COMPOUND_STRING("Portable PC"), {.u8_void = MiscMenuPCCallback}},
    [MENU_ACTION_AUTO_RUN_ON]           = {COMPOUND_STRING("{COLOR GREEN}{SHADOW LIGHT_GREEN}Auto Run"),  {.u8_void = MiscMenuAutoRunCallback}},
    [MENU_ACTION_AUTO_RUN_OFF]          = {COMPOUND_STRING("{COLOR RED}{SHADOW LIGHT_RED}Auto Run"),  {.u8_void = MiscMenuAutoRunCallback}},
    [MENU_ACTION_MISC]                  = {COMPOUND_STRING("Misc"), {.u8_void = MiscMenuMiscCallback}},
    [MENU_ACTION_CURRENT_VERSION]       = {COMPOUND_STRING("Current Version"), {.u8_void = MiscMenuCurrentVersionCallback}},
};

// Local functions
static void BuildMiscMenuActions(void);
static void AddMiscMenuAction(u8 action);
static void BuildNormalMiscMenu(void);
static void BuildSafariZoneMiscMenu(void);
static void BuildLinkModeMiscMenu(void);
static void BuildUnionRoomMiscMenu(void);
static void BuildBattlePikeMiscMenu(void);
static void BuildBattlePyramidMiscMenu(void);
static void BuildMultiPartnerRoomMiscMenu(void);
static bool32 PrintMiscMenuActions(s8 *pIndex, u32 count);
static bool32 InitMiscMenuStep(void);
static void CreateMiscMenuTask(TaskFunc followupFunc);
static void HideMiscMenuWindow(void);
static void HideMiscMenuWindowPC(void);
static void HideMiscMenuWindowAutoRun(void);
static void HideMiscMenuWindowFollowers(void);
static void HideMiscMenuWindowTimeChanger(void);
static void HideMiscMenuWindowInfiniteRepel(void);
static void HideMiscMenuWindowPokeVial(void);
static void HideMiscMenuWindowPokeVial2(void);
static void HideMiscMenuWindowNoWildMons(void);
static void ShowTimeWindow(void);
static void RemoveMiscMenuTimeWindow(void);

static void BuildMiscMenuActions(void)
{
    sNumMiscMenuActions = 0;

    if (IsOverworldLinkActive() == TRUE)
    {
        BuildLinkModeMiscMenu();
    }
    else if (InUnionRoom() == TRUE)
    {
        BuildUnionRoomMiscMenu();
    }
    else if (GetSafariZoneFlag() == TRUE)
    {
        BuildSafariZoneMiscMenu();
    }
    else if (InBattlePike())
    {
        BuildBattlePikeMiscMenu();
    }
    else if (InBattlePyramid())
    {
        BuildBattlePyramidMiscMenu();
    }
    else if (InMultiPartnerRoom())
    {
        BuildMultiPartnerRoomMiscMenu();
    }
    else
    {
        BuildNormalMiscMenu();
    }
}

static void AddMiscMenuAction(u8 action)
{
    AppendToMiscList(sCurrentMiscMenuActions, &sNumMiscMenuActions, action);
}

static void BuildNormalMiscMenu(void)
{
    AddMiscMenuAction(MENU_ACTION_POKEVIAL);
    AddMiscMenuAction(MENU_ACTION_PC);
    AddMiscMenuAction(MENU_ACTION_CURRENT_VERSION);
}

static void BuildSafariZoneMiscMenu(void)
{
   AddMiscMenuAction(MENU_ACTION_CURRENT_VERSION);
}

static void BuildLinkModeMiscMenu(void)
{
    AddMiscMenuAction(MENU_ACTION_CURRENT_VERSION);
}

static void BuildUnionRoomMiscMenu(void)
{
    AddMiscMenuAction(MENU_ACTION_CURRENT_VERSION);
}

static void BuildBattlePikeMiscMenu(void)
{
    AddMiscMenuAction(MENU_ACTION_CURRENT_VERSION);
}

static void BuildBattlePyramidMiscMenu(void)
{
    AddMiscMenuAction(MENU_ACTION_CURRENT_VERSION);
}

static void BuildMultiPartnerRoomMiscMenu(void)
{
    AddMiscMenuAction(MENU_ACTION_CURRENT_VERSION);
}


static bool32 PrintMiscMenuActions(s8 *pIndex, u32 count)
{
    s8 index = *pIndex;

    do
    {
        if (sMiscMenuItems[sCurrentMiscMenuActions[index]].func.u8_void == MiscMenuPlayerNameCallback)
        {
            PrintPlayerNameOnWindow(GetMiscMenuWindowId(), sMiscMenuItems[sCurrentMiscMenuActions[index]].text, 8, (index << 4) + 9);
        }
        else
        {
            StringExpandPlaceholders(gStringVar4, sMiscMenuItems[sCurrentMiscMenuActions[index]].text);
            AddTextPrinterParameterized(GetMiscMenuWindowId(), FONT_NORMAL, gStringVar4, 8, (index << 4) + 9, TEXT_SKIP_DRAW, NULL);
        }

        index++;
        if (index >= sNumMiscMenuActions)
        {
            *pIndex = index;
            return TRUE;
        }

        count--;
    }
    while (count != 0);

    *pIndex = index;
    return FALSE;
}

static bool32 InitMiscMenuStep(void)
{
    s8 state = sInitMiscMenuData[0];

    switch (state)
    {
    case 0:
        sInitMiscMenuData[0]++;
        break;
    case 1:
        BuildMiscMenuActions();
        sInitMiscMenuData[0]++;
        break;
    case 2:
        LoadMessageBoxAndBorderGfx();
        DrawStdWindowFrame(AddMiscMenuWindow(sNumMiscMenuActions), FALSE);
        sInitMiscMenuData[1] = 0;
        sInitMiscMenuData[0]++;
        break;
    case 3:
        ShowTimeWindow();
        sInitMiscMenuData[0]++;
        break;
    case 4:
        if (PrintMiscMenuActions(&sInitMiscMenuData[1], 2))
            sInitMiscMenuData[0]++;
        break;
    case 5:
        sMiscMenuCursorPos = InitMenuNormal(GetMiscMenuWindowId(), FONT_NORMAL, 0, 9, 16, sNumMiscMenuActions, sMiscMenuCursorPos);
        CopyWindowToVram(GetMiscMenuWindowId(), COPYWIN_MAP);
        return TRUE;
    }

    return FALSE;
}

static void MiscMenuTask(u8 taskId)
{
    if (InitMiscMenuStep() == TRUE)
        SwitchTaskToFollowupFunc(taskId);
}

static void CreateMiscMenuTask(TaskFunc followupFunc)
{
    u8 taskId;

    sInitMiscMenuData[0] = 0;
    sInitMiscMenuData[1] = 0;
    taskId = CreateTask(MiscMenuTask, 0x50);
    SetTaskFuncWithFollowupFunc(taskId, MiscMenuTask, followupFunc);
}

static bool8 FieldCB_ReturnToFieldMiscMenu(void)
{
    if (InitMiscMenuStep() == FALSE)
    {
        return FALSE;
    }

    ReturnToFieldOpenMiscMenu();
    return TRUE;
}

void ShowReturnToFieldMiscMenu(void)
{
    sInitMiscMenuData[0] = 0;
    sInitMiscMenuData[1] = 0;
    gFieldCallback2 = FieldCB_ReturnToFieldMiscMenu;
}

void Task_ShowMiscMenu(u8 taskId)
{
    struct Task *task = &gTasks[taskId];

    switch(task->data[0])
    {
    case 0:
        if (InUnionRoom() == TRUE)
            SetUsingUnionRoomMiscMenu();

        gMenuCallback2 = HandleMiscMenuInput;
        task->data[0]++;
        break;
    case 1:
        if (gMenuCallback2() == TRUE)
            DestroyTask(taskId);
        break;
    }
}

void ShowMiscMenu(void)
{
    if (!IsOverworldLinkActive())
    {
        //FreezeObjectEvents();
        PlayerFreeze();
        StopPlayerAvatar();
    }
    CreateMiscMenuTask(Task_ShowMiscMenu);
    LockPlayerFieldControls();
}

static bool8 HandleMiscMenuInput(void)
{
    if (JOY_NEW(DPAD_UP))
    {
        PlaySE(SE_SELECT);
        sMiscMenuCursorPos = Menu_MoveCursor(-1);
    }

    if (JOY_NEW(DPAD_DOWN))
    {
        PlaySE(SE_SELECT);
        sMiscMenuCursorPos = Menu_MoveCursor(1);
    }

    if (JOY_NEW(A_BUTTON))
    {
        PlaySE(SE_SELECT);
        
        if (sCurrentMiscMenuActions[sMiscMenuCursorPos] == MENU_ACTION_DEXNAV && MapHasNoEncounterData())
        {
            HideMiscMenuNoWildMons();
            return TRUE;
        }
            
        gMenuCallback2 = sMiscMenuItems[sCurrentMiscMenuActions[sMiscMenuCursorPos]].func.u8_void;

        if (ShouldCallbackFadeToBlack())
        {
           FadeScreen(FADE_TO_BLACK, 0);
        }

        RemoveMiscMenuTimeWindow();
        ShowTimeWindow();
        return FALSE;
    }

    if (JOY_NEW(L_BUTTON | B_BUTTON | START_BUTTON))
    {
        HideMiscMenu();
        return TRUE;
    }

    return FALSE;
}

static bool8 ShouldCallbackFadeToBlack(void)
{
    if(gMenuCallback2 == MiscMenuAutoRunCallback)
        return FALSE;
    //if(gMenuCallback2 == MiscMenuFollowersCallback)
        //return FALSE;
    if(gMenuCallback2 == MiscMenuTimeChangerCallback)
        return FALSE;
    if(gMenuCallback2 == MiscMenuPokeVialCallback)
        return FALSE;
    if(gMenuCallback2 == MiscMenuPokeVial2Callback)
        return FALSE;
    if(gMenuCallback2 == MiscMenuPCCallback)
        return FALSE;
    if(gMenuCallback2 == MiscMenuCurrentVersionCallback)
        return FALSE;
    
    return TRUE;
}

extern const u8 EventScript_PCMiscMenu[];

static bool8 MiscMenuPCCallback(void)
{
    HideMiscMenuPC(); // Hide start menu
    return TRUE;
}

void HideMiscMenuPC(void)
{
    PlaySE(SE_SELECT);
    HideMiscMenuWindowPC();
}

static void HideMiscMenuWindowPC(void)
{
    ClearStdWindowAndFrame(GetMiscMenuWindowId(), TRUE);
    RemoveMiscMenuWindow();
    RemoveMiscMenuTimeWindow();
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    ScriptContext_SetupScript(EventScript_PCMiscMenu);
}


static bool8 MiscMenuPlayerNameCallback(void)
{
    if (!gPaletteFade.active)
    {
        PlayRainStoppingSoundEffect();
        CleanupOverworldWindowsAndTilemaps();

        if (IsOverworldLinkActive() || InUnionRoom())
            ShowPlayerTrainerCard(CB2_ReturnToFieldWithOpenMenu); // Display trainer card
        else if (FlagGet(FLAG_SYS_FRONTIER_PASS))
            ShowFrontierPass(CB2_ReturnToFieldWithOpenMenu); // Display frontier pass
        else
            ShowPlayerTrainerCard(CB2_ReturnToFieldWithOpenMenu); // Display trainer card

        return TRUE;
    }

    return FALSE;
}


extern const u8 EventScript_DisableAutoRun[];
extern const u8 EventScript_EnableAutoRun[];
static bool8 MiscMenuAutoRunCallback(void)
{
    HideMiscMenuAutoRun(); // Hide start menu
    return TRUE;
}

void HideMiscMenuAutoRun(void)
{
    PlaySE(SE_SELECT);
    HideMiscMenuWindowAutoRun();
}

static void HideMiscMenuWindowAutoRun(void)
{
    ClearStdWindowAndFrame(GetMiscMenuWindowId(), TRUE);
    RemoveMiscMenuWindow();
    RemoveMiscMenuTimeWindow();
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    PlaySE(SE_SELECT);
}

static bool8 MiscMenuTimeChangerCallback(void)
{
    HideMiscMenuTimeChanger(); // Hide start menu
    return TRUE;
}

void HideMiscMenuTimeChanger(void)
{
    PlaySE(SE_SELECT);
    HideMiscMenuWindowTimeChanger();
}

static void HideMiscMenuWindowTimeChanger(void)
{
    ClearStdWindowAndFrame(GetMiscMenuWindowId(), TRUE);
    RemoveMiscMenuWindow();
    RemoveMiscMenuTimeWindow();
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    PlaySE(SE_SELECT);
}

extern const u8 EventScript_DisableInfiniteRepel[];
extern const u8 EventScript_EnableInfiniteRepel[];
static bool8 MiscMenuInfiniteRepelCallback(void)
{
    HideMiscMenuInfiniteRepel(); // Hide start menu
    return TRUE;
}

void HideMiscMenuInfiniteRepel(void)
{
    PlaySE(SE_SELECT);
    HideMiscMenuWindowInfiniteRepel();
}

static void HideMiscMenuWindowInfiniteRepel(void)
{
    ClearStdWindowAndFrame(GetMiscMenuWindowId(), TRUE);
    RemoveMiscMenuWindow();
    RemoveMiscMenuTimeWindow();
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    /*if (FlagGet(FLAG_SYS_DEXNAV_GET))
    {
        PlaySE(SE_SELECT);
        if (FlagGet(OW_FLAG_NO_ENCOUNTER))
        {
            FlagClear(OW_FLAG_NO_ENCOUNTER);
            ScriptContext_SetupScript(EventScript_DisableInfiniteRepel);
        }
        else
        {
            FlagSet(OW_FLAG_NO_ENCOUNTER);
            ScriptContext_SetupScript(EventScript_EnableInfiniteRepel);
        }
    }*/
}

static bool8 MiscMenuPokeVialCallback(void)
{
    HideMiscMenuPokeVial(); // Hide start menu
    return TRUE;
}

void HideMiscMenuPokeVial(void)
{
    PlaySE(SE_SELECT);
    HideMiscMenuWindowPokeVial();
}

extern const u8 PokeVialHealScript[];

static void HideMiscMenuWindowPokeVial(void)
{
    ClearStdWindowAndFrame(GetMiscMenuWindowId(), TRUE);
    RemoveMiscMenuWindow();
    RemoveMiscMenuTimeWindow();
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    ScriptContext_SetupScript(PokeVialHealScript);
}

static bool8 MiscMenuPokeVial2Callback(void)
{
    HideMiscMenuPokeVial2(); // Hide start menu
    return TRUE;
}

void HideMiscMenuPokeVial2(void)
{
    PlaySE(SE_SELECT);
    HideMiscMenuWindowPokeVial2();
}

static void HideMiscMenuWindowPokeVial2(void)
{
    ClearStdWindowAndFrame(GetMiscMenuWindowId(), TRUE);
    RemoveMiscMenuWindow();
    RemoveMiscMenuTimeWindow();
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
}

extern const u8 EventScript_NoWildMonsFound[];

void HideMiscMenuNoWildMons(void)
{
    PlaySE(SE_SELECT);
    HideMiscMenuWindowNoWildMons();
}

static void HideMiscMenuWindowNoWildMons(void)
{
    ClearStdWindowAndFrame(GetMiscMenuWindowId(), TRUE);
    RemoveMiscMenuWindow();
    RemoveMiscMenuTimeWindow();
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    ScriptContext_SetupScript(EventScript_NoWildMonsFound);
}

static void HideMiscMenuWindowMisc(void)
{
    ClearStdWindowAndFrame(GetMiscMenuWindowId(), TRUE);
    RemoveMiscMenuWindow();
    RemoveMiscMenuTimeWindow();
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    // Add any additional script or actions for the Misc menu here
}

static bool8 MiscMenuMiscCallback(void)
{
    HideMiscMenuWindowMisc(); // Hide start menu
    return TRUE;
}

extern const u8 EventScript_CurrentVersion[];

static bool8 MiscMenuCurrentVersionCallback(void)
{
    HideMiscMenuCurrentVersion(); // Hide start menu
    return TRUE;
}

static void HideMiscMenuWindowCurrentVersion(void)
{
    ClearStdWindowAndFrame(GetMiscMenuWindowId(), TRUE);
    RemoveMiscMenuWindow();
    RemoveMiscMenuTimeWindow();
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
    ScriptContext_SetupScript(EventScript_CurrentVersion);
}

void HideMiscMenuCurrentVersion(void)
{
    PlaySE(SE_SELECT);
    HideMiscMenuWindowCurrentVersion();
}

static void HideMiscMenuWindow(void)
{
    ClearStdWindowAndFrame(GetMiscMenuWindowId(), TRUE);
    RemoveMiscMenuWindow();
    RemoveMiscMenuTimeWindow();
    ScriptUnfreezeObjectEvents();
    UnlockPlayerFieldControls();
}

void HideMiscMenu(void)
{
    PlaySE(SE_SELECT);
    HideMiscMenuWindow();
}

static void RemoveMiscMenuTimeWindow(void)
{
    ClearStdWindowAndFrameToTransparent(sStartClockWindowId2, FALSE);
    RemoveWindow(sStartClockWindowId2);
}

void AppendToMiscList(u8 *list, u8 *pos, u8 newEntry)
{
    list[*pos] = newEntry;
    (*pos)++;
}

static bool8 MiscMenuDexNavCallback(void)
{
    CreateTask(Task_OpenDexNavFromStartMenu, 0);
    return TRUE;
}

// If you want to shorten the dates to Sat., Sun., etc., change this to 70
#define CLOCK_WINDOW_WIDTH2 75

static const u8 gText_ContinueMenuTime[] = _("Time:");
static const u8 gText_ContinueMenuLevelCap[] = _("Level Cap:");
static const u8 gText_ContinueMenuCurrentVersion[] = _("Version: 1.0");

static const u8 gText_AM[] = _("AM");
static const u8 gText_PM[] = _("PM");

#include "caps.h"

static void ShowTimeWindow(void)
{
    const u8 *suffix;
    u8* ptr;
    u8 convertedHours;
    RtcCalcLocalTime();
    s8 hours = gLocalTime.hours;
    s8 minutes = gLocalTime.minutes;

    u32 levelCap = GetCurrentLevelCap();

    // print window
    sStartClockWindowId2 = AddWindow(&sWindowTemplate_StartClock);
    PutWindowTilemap(sStartClockWindowId2);
    DrawStdWindowFrame(sStartClockWindowId2, FALSE);

    if (hours < 12)
    {
        if (hours == 0)
            convertedHours = 12;
        else
            convertedHours = hours;
        suffix = gText_AM;
    }
    else if (hours == 12)
    {
        convertedHours = 12;
        if (suffix == gText_AM);
            suffix = gText_PM;
    }
    else
    {
        convertedHours = hours - 12;
        suffix = gText_PM;
    }

    StringExpandPlaceholders(gStringVar4, gText_ContinueMenuTime); // prints "time" word, from version before weekday was added and leaving it here in case anyone would prefer to use it
    AddTextPrinterParameterized(sStartClockWindowId2, 1, gStringVar4, 0, 1, 0xFF, NULL); 

    ptr = ConvertIntToDecimalStringN(gStringVar4, convertedHours, STR_CONV_MODE_LEFT_ALIGN, 3);
    *ptr = 0xF0;

    ConvertIntToDecimalStringN(ptr + 1, minutes, STR_CONV_MODE_LEADING_ZEROS, 2);
    AddTextPrinterParameterized(sStartClockWindowId2, 1, gStringVar4, GetStringRightAlignXOffset(1, suffix, CLOCK_WINDOW_WIDTH2) - (CLOCK_WINDOW_WIDTH2 - GetStringRightAlignXOffset(1, gStringVar4, CLOCK_WINDOW_WIDTH2) + 3), 1, 0xFF, NULL); // print time

    AddTextPrinterParameterized(sStartClockWindowId2, 1, suffix, GetStringRightAlignXOffset(1, suffix, CLOCK_WINDOW_WIDTH2), 1, 0xFF, NULL); // print am/pm

    StringExpandPlaceholders(gStringVar4, gText_ContinueMenuLevelCap);
    AddTextPrinterParameterized(sStartClockWindowId2, 1, gStringVar4, 0, 16, 0xFF, NULL); 

    ConvertIntToDecimalStringN(gStringVar4, levelCap, STR_CONV_MODE_LEFT_ALIGN, 3);
    AddTextPrinterParameterized(sStartClockWindowId2, 1, gStringVar4, 55, 16, 0xFF, NULL); // print level cap

    StringExpandPlaceholders(gStringVar4, gText_ContinueMenuCurrentVersion);
    AddTextPrinterParameterized(sStartClockWindowId2, 1, gStringVar4, 0, 30, 0xFF, NULL); 

    CopyWindowToVram(sStartClockWindowId2, COPYWIN_GFX);
}