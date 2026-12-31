#include "mechwarrior/combat_startup.h"
#include "mechwarrior/combat_installation.h"
#include "mechwarrior/combat_sound.h"
#include "mechwarrior/combat_input.h"
#include "mechwarrior/combat_damage.h"
#include "mechwarrior/combat_cockpit.h"
#include <string.h>

uint16_t terminationFlag,combatInputScanCode,combatInputDirectionMask;
uint8_t aiUpdatesSuppressed,unidentifiedField22;
uint16_t combatInputButton1State,combatInputButton0State,combatInputReplayCancelLatched;
uint8_t heldDirectionKeyMasks[2];
BtechDirectionTable directionTable;
uint8_t runtimeDelayActive,joystickPairInstalled[2],joystickAxisCentres[4];
uint16_t runtimeDelayRemaining,joystickTimingLoopCount,joystickAxisReciprocals[4];
const char *combatInputReplayFilename;
uint16_t combatInputReplayMode;
uint16_t fireCycleStartMount,requestedTorsoAngle,previousAimButtonState;
uint16_t previousFireButtonState,fireCycleActive,requestedAimPitch,unidentifiedField24;

uint16_t combatTickCounter,playerTargetSlot,selectedWeaponMount,aimReticleScreenY;
int16_t heatAimJitterTiers[COMBAT_MECH_SLOTS];
uint8_t targetDamagePanelDirty[COMBAT_MECH_SLOTS],specialTargetDamagePanelDirty;
uint16_t radarRangeShift,viewScaleShift,requestedPlayerForwardStepScale,unidentifiedField21;
uint16_t playerSpecialTargetLandingLatch;
uint16_t playerMountFireFlags[COMBAT_WEAPON_MOUNTS];
uint8_t mountGroupMode,headingRadarSelected,playerImpactThisTick;
uint16_t combatDispatchState;
uint8_t firingIndicatorBank0Pending,firingIndicatorBank1Pending,sideCompletionFlags[2];
BtechPooledWorldObject *unitLastDrawParts[COMBAT_MECH_SLOTS];
BtechWorldObjectPrefix *selectedHitObject;
uint8_t criticalErrorHandlerInstalled,keyboardHandlersInstalled,mouseDriverInstalled;
uint8_t divideErrorHookMarkedActive,videoAdapter;
uint32_t savedDivideErrorVector;
uint16_t pitChannel0DivisorShadow;
uint16_t schedulerPeriod,schedulerCountdown,schedulerActiveSlots;
BtechTimerCallback schedulerCallbacks[COMBAT_SCHEDULER_SLOTS];
BtechSchedulerTiming schedulerTimings[COMBAT_SCHEDULER_SLOTS];
uint8_t keyboardCapsLockRequested,keyboardBiosIntercept,keyboardScanTranslations[COMBAT_KEYBOARD_SCAN_CODES];
uint16_t keyboardLastKey;
uint8_t keyboardUnshiftedCharacters[COMBAT_KEYBOARD_SCAN_CODES],keyboardShiftedCharacters[COMBAT_KEYBOARD_SCAN_CODES];
uint8_t keyboardCompatibilityReplacements[COMBAT_KEYBOARD_COMPATIBILITY_CODES];

/* 304E:42C2,431B,4374. The high-bit entries carry BIOS modifier masks.
 * Shift-Tab and Shift-keypad-* have zero character bytes. */
static void InitializeKeyboardTables(void)
{
    static const uint8_t unshifted[COMBAT_KEYBOARD_SCAN_CODES]=
        "\0\x1B" "1234567890-=\b\tqwertyuiop[]\r\x84" "asdfghjkl;'`"
        "\x82\\zxcvbnm,./\x81*\x88 \xC0";
    static const uint8_t shifted[COMBAT_KEYBOARD_SCAN_CODES]=
        "\0\x1B!@#$%^&*()_+\b\0QWERTYUIOP{}\r\x84" "ASDFGHJKL:\"~"
        "\x82|ZXCVBNM<>?\x81\0\x88 \xC0";
    static const uint8_t keypad[]="789-456+1230.";
    static const uint8_t replacements[COMBAT_KEYBOARD_COMPATIBILITY_CODES]={
        0x57,0x58,COMBAT_KEY_INSERT,COMBAT_KEY_SCROLL_LOCK,COMBAT_KEY_UP,COMBAT_KEY_HOME,
        COMBAT_KEY_LEFT,COMBAT_KEY_DOWN,COMBAT_KEY_RIGHT,0x53,COMBAT_KEY_ENTER
    };

    memcpy(keyboardUnshiftedCharacters,unshifted,sizeof(unshifted));
    memcpy(keyboardShiftedCharacters,shifted,sizeof(shifted));
    memcpy(keyboardShiftedCharacters+COMBAT_KEY_HOME,keypad,sizeof(keypad)-1);
    /* The alphabetic rows carry 06, brackets and backslash carry 02.
     * The two direction keypads encode the same nine directions. */
    memset(keyboardScanTranslations,0,sizeof(keyboardScanTranslations));
    memset(keyboardScanTranslations+COMBAT_KEY_Q,6,COMBAT_KEY_P-COMBAT_KEY_Q+1);
    memset(keyboardScanTranslations+COMBAT_KEY_A,6,COMBAT_KEY_L-COMBAT_KEY_A+1);
    memset(keyboardScanTranslations+COMBAT_KEY_Z,6,COMBAT_KEY_M-COMBAT_KEY_Z+1);
    keyboardScanTranslations[0x1A]=keyboardScanTranslations[0x1B]=2;
    keyboardScanTranslations[COMBAT_KEY_BACKSLASH]=2;
    static const uint8_t letterKeys[]={COMBAT_KEY_D,COMBAT_KEY_C,COMBAT_KEY_X,COMBAT_KEY_Z,
        COMBAT_KEY_A,COMBAT_KEY_Q,COMBAT_KEY_W,COMBAT_KEY_E,COMBAT_KEY_S};
    static const uint8_t keypadKeys[]={COMBAT_KEY_RIGHT,COMBAT_KEY_PAGE_DOWN,COMBAT_KEY_DOWN,COMBAT_KEY_END,
        COMBAT_KEY_LEFT,COMBAT_KEY_HOME,COMBAT_KEY_UP,COMBAT_KEY_PAGE_UP,COMBAT_KEY_KEYPAD_STOP};
    _Static_assert(sizeof(letterKeys)==sizeof(keypadKeys),"Parallel direction key tables");
    for (size_t i=0;i<sizeof(letterKeys);++i)
    {
        uint8_t direction=(uint8_t)((i+1)<<KEYBOARD_ATTRIBUTE_DIRECTION_SHIFT);
        keyboardScanTranslations[keypadKeys[i]]=direction;
        keyboardScanTranslations[letterKeys[i]]|=direction|(1<<KEYBOARD_ATTRIBUTE_GROUP_SHIFT);
    }
    directionTable=(BtechDirectionTable){.keys={
        .directions={0,8,10,2,6,4,5,1,9,0},
        .scans={0x59,0x5A,0x55,0x54,COMBAT_KEY_GRAVE,0x58,COMBAT_KEY_BACKSLASH,
            COMBAT_KEY_KEYPAD_MINUS,COMBAT_KEY_KEYPAD_PLUS,0x56,0x57}
    }};
    memcpy(keyboardCompatibilityReplacements,replacements,sizeof(replacements));
}

/* Writable CS slots on EXEC. 0810:CE9E saves INT 24h at CE9A, while
 * the later CFC4 saves it at CFC0. Both slots start clear. */
static void InitializePlatformState(void)
{
    savedCriticalErrorVector=savedSampleIrqVector=0;
    savedKeyboardVector=savedBiosTickVector=savedTimerVector=0;
    keyboardScanMask=keyboardExtendedScanMask=UINT8_MAX;

    /* 304E:2860,3FC4,4162..4166,41CA..426E. Keep the FF adapter sentinel
     * through errors before 22D8. Reinstalling 2540 leaves stale slots. */
    criticalErrorHandlerInstalled=0;
    videoAdapter=VIDEO_ADAPTER_UNSAVED;
    divideErrorHookMarkedActive=0;
    savedDivideErrorVector=0;
    memset(joystickPairInstalled,0,sizeof(joystickPairInstalled));
    memset(joystickAxisCentres,0,sizeof(joystickAxisCentres));
    memset(joystickAxisReciprocals,0,sizeof(joystickAxisReciprocals));
    joystickTimingLoopCount=0;
    mouseDriverInstalled=runtimeDelayActive=0;
    runtimeDelayRemaining=0;
    pitChannel0DivisorShadow=UINT16_MAX;
    schedulerPeriod=schedulerCountdown=schedulerActiveSlots=0;
    for (uint16_t slot=0;slot<COMBAT_SCHEDULER_SLOTS;++slot)
    {
        schedulerCallbacks[slot]=NULL;
        schedulerTimings[slot]=(BtechSchedulerTiming){0};
    }
    keyboardHandlersInstalled=keyboardCapsLockRequested=keyboardBiosIntercept=0;
    keyboardLastKey=0;
    heldDirectionKeyMasks[0]=heldDirectionKeyMasks[1]=0;
    InitializeKeyboardTables();
}

/* 304E:0050,084C,08AA,0E1C..0EBB. EXEC starts with grouping off.
 * The separate 0810:206D stage reset turns it on. */
void BtechInitializeFreshStartupOwners(void)
{
    InitializePlatformState();
    terminationFlag=0;
    memcpy(zoomLabel,"ZOOM X",sizeof(zoomLabel)); /* 0052 overlaps the initial movement read at 0051. */
    combatInputReplayMode=combatInputReplayCancelLatched=0;
    combatInputReplayFilename=NULL;
    combatDispatchState=COMBAT_SCREEN_COCKPIT;
    headingRadarSelected=0;
    radarRangeShift=10;
    viewScaleShift=7;
    selectedWeaponMount=0;
    mountGroupMode=0;
    firingIndicatorBank1Pending=firingIndicatorBank0Pending=0;
    unidentifiedField21=requestedPlayerForwardStepScale=0;
    aiUpdatesSuppressed=unidentifiedField22=0;

    /* DFCE clears these converted BSS fields separately from the tables. */
    fireCycleStartMount=requestedTorsoAngle=previousAimButtonState=0;
    for (uint16_t i=0;i<COMBAT_DECIMAL_FIELD_BYTES;++i) decimalFieldText[i]=0;
    for (uint16_t page=0;page<COMBAT_RADAR_CACHE_PAGES;++page)
    {
        radarMarkerCounts[page]=0;
        for (uint16_t marker=0;marker<COMBAT_RADAR_MARKERS;++marker)
            radarMarkerX[marker][page]=radarMarkerY[marker][page]=radarMarkerBackground[marker][page]=0;
    }
    radarPlayerObject=NULL;radarRectangle=NULL;
    radarCentreX=radarCentreY=radarCachePage=radarMapOriginX=radarMapOriginY=0;
    previousFireButtonState=fireCycleActive=requestedAimPitch=unidentifiedField24=0;
    combatInputScanCode=combatInputDirectionMask=combatInputButton1State=combatInputButton0State=0;
    selectedObjectCount=0;
    for (uint16_t object=0;object<COMBAT_SELECTED_WORLD_OBJECTS;++object) selectedWorldObjects[object]=NULL;
    for (uint16_t mount=0;mount<COMBAT_WEAPON_MOUNTS;++mount) playerMountFireFlags[mount]=0;
    for (uint16_t slot=0;slot<COMBAT_MECH_TEMPLATES;++slot) templateMaximumCombatScores[slot]=0;
    for (uint16_t observer=0;observer<COMBAT_MECH_SLOTS;++observer)
        for (uint16_t target=0;target<COMBAT_MECH_SLOTS;++target) unitVisibility[observer][target]=0;
    combatTickCounter=0;
    playerTargetSlot=0;
    aimReticleScreenY=0;
    playerSpecialTargetLandingLatch=0;
    playerImpactThisTick=0;
    for (uint16_t slot=0;slot<COMBAT_MECH_SLOTS;++slot) targetDamagePanelDirty[slot]=0;
    specialTargetDamagePanelDirty=0;
    for (uint16_t slot=0;slot<2;++slot)
        sideCompletionFlags[slot]=0;
    for (uint16_t slot=0;slot<COMBAT_MECH_SLOTS;++slot)
    {unitLastDrawParts[slot]=NULL;heatAimJitterTiers[slot]=0;heatSpeedPenalties[slot]=0;heatInhibitFlags[slot]=0;}
    selectedHitObject=NULL;
}
