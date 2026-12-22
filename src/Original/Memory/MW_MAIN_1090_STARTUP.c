#include "mechwarrior/campaign_startup.h"
#include "mechwarrior/campaign_state.h"
#include "mechwarrior/campaign_economy.h"
#include "mechwarrior/campaign_events.h"
#include "mechwarrior/campaign_handoff.h"
#include "mechwarrior/campaign_music.h"
#include "mechwarrior/campaign_service.h"
#include "mechwarrior/campaign_ui.h"
#include <string.h>

/* 1090:017D. The seven near pointers lead to DOS AH=09 strings at 018B.
 * The original stops at '$', including on the shared error paths. */
const char *const startupErrorMessages[7] = {
    "Unable to allocate memory for graphics overlay.\r\n$",
    "Could not load 'MW_EGA.EXE'.\r\n$",
    "Unable to allocate memory for draw buffer.\r\n$",
    "Unable to allocate memory for graphics data buffer.\r\n$",
    "Unable to allocate memory for phrase buffer.\r\n$",
    "Unable to load font files.\r\n$",
    "Unable to load MW_GPICS file.\r\n$"
};

/* The initial company and the clear at 081B:6880 share the same fields.
 * Stop before 1090:0B5D. An in-game restart keeps the memory tier and video
 * mode, while a new DOS child gets fresh values for both. */
void MwResetCampaignCompany(void)
{
    unidentifiedField18 = 0;
    missionCategoryOrMemoryTier = 0;
    deploymentLandscapeIndex = 0;
    combatEnemyHeavyCount = 0;
    combatEnemyMediumCount = 0;
    combatEnemyLightCount = 0;
    combatPlanetSelector = 0;
    combatScenarioCode = 0;
    deploymentTerrainDetailLevel = 0;
    memset(rosterStatus, 0, sizeof(rosterStatus));
    memset(salvageEntries, 0, sizeof(salvageEntries));
    returnedDisabledEnemyCount = 0;
    combatTransitionResult = 0;
    acceptedContractActive = 0;

    currentPlanetIndex = 0;
    currentPlanetLandscapeIndex = 0;
    currentPlanetHouseIndex = 0;
    currentPlanetMarketTier = 0;
    currentPlanetFacilityDisplayFlag = 0;
    currentPlanetMapPositionX = 0;
    currentPlanetMapPositionY = 0;
    planetMarketPremiumPercent = 0;

    calendarSubmonthUnits = 0;
    calendarMonthIndex = 0;
    calendarYear = 0;
    marketRefreshUnits = 0;
    elapsedBillingMonths = 0;
    memset(commanderNameBytes, 0, sizeof(commanderNameBytes));
    memset(unidentifiedField19, 0, sizeof(unidentifiedField19));
    commanderAgeYears = 0;
    campaignFundsLow = 0;
    campaignFundsHigh = 0;
    memset(houseNetStandings, 0, sizeof(houseNetStandings));
    memset(houseFavorPoints, 0, sizeof(houseFavorPoints));
    memset(houseGrievancePoints, 0, sizeof(houseGrievancePoints));
    playerCombatCredit = 0;
    pilotIdentityStorage = (CampaignPilotIdentityStorage){0};
    pilotDepartureFlagTail = 0;
    memset(rosterPayTiers, 0, sizeof(rosterPayTiers));
    memset(rosterGunneryTiers, 0, sizeof(rosterGunneryTiers));
    memset(rosterPilotingTiers, 0, sizeof(rosterPilotingTiers));
    memset(rosterUnknownWords, 0, sizeof(rosterUnknownWords));
    memset(rosterMechAssignments, 0, sizeof(rosterMechAssignments));
    memset(rosterPortraitIds, 0, sizeof(rosterPortraitIds));
    dropShipMissedUpkeepPayments = 0;
    unpaidPilotWageMarker = 0;
    availableRecruitCount = 0;
    memset(availableRecruitIds, 0, sizeof(availableRecruitIds));

    ownedUnitCount = 0;
    memset(ownedUnitKinds, 0, sizeof(ownedUnitKinds));
    memset(ownedUnitDamage, 0, sizeof(ownedUnitDamage));
    memset(ownedAmmoQuantitiesByGroup, 0, sizeof(ownedAmmoQuantitiesByGroup));
    memset(marketAmmoQuantitiesByGroup, 0, sizeof(marketAmmoQuantitiesByGroup));
    memset(reserveAmmoQuantitiesByFamily, 0, sizeof(reserveAmmoQuantitiesByFamily));
    memset(ownedAmmoKindsByGroup, 0, sizeof(ownedAmmoKindsByGroup));
    memset(marketAmmoKindsByGroup, 0, sizeof(marketAmmoKindsByGroup));
    marketUnitCount = 0;
    memset(marketUnitKinds, 0, sizeof(marketUnitKinds));
    memset(marketUnitDamage, 0, sizeof(marketUnitDamage));

    missionOfferCount = 0;
    memset(missionDescriptionOffsets, 0, sizeof(missionDescriptionOffsets));
    memset(missionPlanetRecordIndices, 0, sizeof(missionPlanetRecordIndices));
    memset(missionTargetHouseIndices, 0, sizeof(missionTargetHouseIndices));
    memset(missionTypeCodes, 0, sizeof(missionTypeCodes));
    memset(missionEnemyHeavyCounts, 0, sizeof(missionEnemyHeavyCounts));
    memset(missionEnemyMediumCounts, 0, sizeof(missionEnemyMediumCounts));
    memset(missionEnemyLightCounts, 0, sizeof(missionEnemyLightCounts));
    memset(missionPaymentThousands, 0, sizeof(missionPaymentThousands));
    memset(missionSalvagePercentages, 0, sizeof(missionSalvagePercentages));
    memset(missionAdvancePercentages, 0, sizeof(missionAdvancePercentages));
    memset(missionPaymentCeilingsThousands, 0, sizeof(missionPaymentCeilingsThousands));
    memset(missionSalvagePercentageCeilings, 0, sizeof(missionSalvagePercentageCeilings));
    memset(missionAdvancePercentageCeilings, 0, sizeof(missionAdvancePercentageCeilings));

    contractNegotiationAttemptLimit = 0;
    requestedContractPaymentThousands = 0;
    requestedContractSalvagePercent = 0;
    requestedContractAdvancePercent = 0;
    requestContractPaymentEnabled = 0;
    requestContractSalvageEnabled = 0;
    requestContractAdvanceEnabled = 0;
    memset(unidentifiedField20, 0, sizeof(unidentifiedField20));
    acceptedContractPaymentThousands = 0;
    acceptedContractSalvagePercent = 0;
    acceptedContractAdvancePercent = 0;
    remainingContractPaymentThousands = 0;
    memset(houseMissionTypeLimits, 0, sizeof(houseMissionTypeLimits));

    audioOptionLabelIndex = 0;
    memset(missionScenarioCodes, 0, sizeof(missionScenarioCodes));
    memset(pilotGunneryTiers, 0, sizeof(pilotGunneryTiers));
    memset(pilotPilotingTiers, 0, sizeof(pilotPilotingTiers));
    memset(pilotExperienceCounts, 0, sizeof(pilotExperienceCounts));

    eventDirectoryIndex = 0;
    memset(eventSeenFlags, 0, sizeof(eventSeenFlags));
    memset(campaignEventPlanetSelectors, 0, sizeof(campaignEventPlanetSelectors));
    majorCampaignMissionRollThreshold = 0;
    acceptedContractTargetHouseIndex = 0;
    campaignTerrainDetailLevel = 0;
    dealerUnitPurchaseLimit = 0;
    unitsSoldSinceMarketRefresh = 0;
    playerSkillProgress = 0;
    darkWingBaseVictoryRecorded = 0;

    /* 688D..6910 reinstates these values after the byte clear. */
    calendarSubmonthUnits = 1;
    calendarMonthIndex = 3;
    calendarYear = 3024;
    commanderAgeYears = COMMANDER_INITIAL_AGE_YEARS;
    campaignFundsLow = (uint16_t)DECIMAL_MILLION;
    campaignFundsHigh = DECIMAL_MILLION >> NATIVE_WORD_BITS;
    pilotRosterCount = 1;
    for (uint16_t i = 0; i < CAMPAIGN_ROSTER_SLOTS; ++i)
        rosterMechAssignments[i] = CAMPAIGN_NO_MECH_ASSIGNMENT;
    for (uint16_t i = 0; i < CAMPAIGN_OWNED_UNIT_SLOTS; ++i)
    {
        ownedUnitKinds[i] = CAMPAIGN_VACANT_UNIT_KIND;
        marketUnitKinds[i] = CAMPAIGN_VACANT_UNIT_KIND;
    }
    memcpy(houseMissionTypeLimits, defaultHouseMissionTypeLimits, sizeof(houseMissionTypeLimits));
    memcpy(commanderNameBytes, campaignDefaultCommanderNameBytes, sizeof(commanderNameBytes));
    eventDirectoryIndex = 1;
    campaignTerrainDetailLevel = 2;
}

/* 081B:3BF7 uses these tables for market stock and the starting Jenner.
 * The three ammunition groups are parallel arrays. Unused groups retain
 * their previous values between rolls, including the forced Jenner roll. */
static void InitializeStockTables(void)
{
    static const uint8_t weaponCounts[] = { 3,2,5,5,4,3,6,9,5,10 };
    static const uint8_t jumpJetGroups[] = { 0,3,3,2,3,3,0,0,0,0 };
    static const uint8_t ammoGroups[] = { 1,1,1,1,3,2,1,2,1,2 };
    static const uint8_t rangeStarts[] = {
        CAMPAIGN_UNIT_LOCUST, CAMPAIGN_UNIT_PHOENIX_HAWK, CAMPAIGN_UNIT_RIFLEMAN
    };
    static const uint8_t rangeMaxima[] = { 2,2,3 };
    /* 2F28 points into consecutive family and quantity pairs at 2F3C. */
    static const CampaignAmmoProfileEntry profiles[] = {
        {5,200}, {2,50}, {3,25}, {5,200},       /* Locust through Phoenix Hawk */
        {0,20}, {1,24}, {2,50},                 /* Shadow Hawk */
        {0,20}, {4,15},                         /* Wolverine */
        {0,20},                                 /* Rifleman */
        {4,15}, {5,200},                        /* Warhammer */
        {0,20},                                 /* Marauder */
        {4,30}, {5,200}                         /* BattleMaster */
    };
    memcpy(unitWeaponCounts, weaponCounts, sizeof(weaponCounts));
    memcpy(unitJumpJetGroupCounts, jumpJetGroups, sizeof(jumpJetGroups));
    memcpy(unitAmmoGroupCounts, ammoGroups, sizeof(ammoGroups));
    memcpy(generatedKindRangeStarts, rangeStarts, sizeof(rangeStarts));
    memcpy(generatedKindRangeMaxima, rangeMaxima, sizeof(rangeMaxima));
    memcpy(unitAmmoProfileEntries, profiles, sizeof(profiles));
    unsigned first = 0;
    for (unsigned kind = 0; kind < CAMPAIGN_MECH_KIND_COUNT; ++kind)
    {
        unitAmmoProfiles[kind] = &unitAmmoProfileEntries[first];
        first += unitAmmoGroupCounts[kind];
    }
    generatedDamageMaximumIndex = generatedUnitKind = 0;
    generatedMechDamage = (CampaignUnitDamage){0};
    memset(generatedAmmoKinds, 0, sizeof(generatedAmmoKinds));
    memset(generatedAmmoQuantities, 0, sizeof(generatedAmmoQuantities));
    generateStartingJenner = 0;
}

/* Restore the child image before 0800:0000, on both new and return EXEC.
 * The resident exchange is separate. Only 081B:144E decodes it on return. */
void MwInitializeCampaignStartup(void)
{
    static const uint16_t navigationKeys[] = {
        0, CAMPAIGN_KEY_UP, CAMPAIGN_KEY_UP, CAMPAIGN_KEY_RIGHT, CAMPAIGN_KEY_DOWN,
        CAMPAIGN_KEY_DOWN, CAMPAIGN_KEY_DOWN, CAMPAIGN_KEY_LEFT, CAMPAIGN_KEY_UP
    };
    /* 5CBA and 5CE2 are independent of the writable copies at 0A02 and 0483. */
    static const uint8_t missionLimits[] = {
        0,4,2,2,4,0,2,2, 4,0,4,3,0,2,2,0, 2,4,0,2,3,2,0,0,
        2,3,2,0,4,0,0,0, 4,0,3,4,0,0,0,1
    };
    /* 8FDA..8FF2. The selectors drawn at 181A are one-based. */
    static const uint8_t pool0[] = { 10,11,121,12,129,119,136,118 };
    static const uint8_t pool1[] = { 29,4,5 };
    static const uint8_t pool2[] = { 68,83,67,73 };
    static const uint8_t pool3[] = { 145,124,129 };
    static const uint8_t pool4[] = { 13,29,8,9 };
    static const uint8_t pool5[] = { 25,22,23 };

    /* 0F41:0014..003D precedes timer installation at 00B5. The actual
     * interrupt vector and the host clock survive child replacement. */
    timerClockLow = timerClockHigh = 0;
    for (unsigned slot = 0; slot < MUSIC_TIMER_CALLBACK_COUNT; ++slot)
        timerCallbackSlots[slot] = NULL;
    pitDivisorHigh = timerPhase = 0;
    campaignTimerInhibited = campaignTimerByte = 0;
    campaignTimerTicks = campaignTimerAlternatingPhase = campaignTimerPhaseTicks = 0;
    launcherExitCode = tandyGraphicsSelected = 0;
    launcherMemoryTier = savedVideoMode = 0;

    /* 1090:02AB..03E2. The initial button sample has both active-low bits set. */
    keyboardInterruptState = mouseInstalled = joystickInstalled = inputSinglePoll = 0;
    mouseMotionX = mouseMotionY = 0;
    joystickDirection = JOYSTICK_CENTRED;
    joystickButtonOnePressed = joystickButtonTwoPressed = 0;
    joystickPreviousButtons = UINT8_MAX;
    joystickXCount = joystickYCount = 0;
    joystickDeflection = JOYSTICK_DEFLECTION_NEAR;
    joystickRepeatActive = joystickRepeatDeadline = 0;
    memcpy(joystickNavigationKeys, navigationKeys, sizeof(navigationKeys));
    joystickCentreX = joystickCentreY = 0;
    joystickXLow = joystickXHigh = joystickYLow = joystickYHigh = 0;
    joystickXFarLow = joystickXFarHigh = joystickYFarLow = joystickYFarHigh = 0;
    joystickXDeflectionStep = joystickYDeflectionStep = 0;
    memset(campaignTextInputBuffer, 0, sizeof(campaignTextInputBuffer));
    textInputCursorX = textInputCursorY = textInputMaximumIndex = 0;
    textInputForeground = textInputBackground = textInputLastPhase = 0;
    textInputLength = 0;
    uiMenu = NULL;
    selectedUiRecordIndex = uiSelectionChangedCodeOffset = uiIdleCodeOffset = 0;
    panelOriginX = panelOriginY = panelWidth = panelHeight = 0;
    panelBorderPictureBase = panelBorderEnabled = 0;
    textPanelInsetX = textPanelInsetY = textPanelOriginX = textPanelOriginY = 0;
    textPanelWidthPixels = textPanelHeightPixels = 0;
    textPanelPreviousFont = textPanelFont = textPanelContinuationMode = textPanelYOverride = 0;

    /* 03F5/03F7 are the words before the BIOS tick mix. */
    randomStateWord0 = 0x0615;
    randomStateWord1 = 0x1988;
    memcpy(defaultHouseMissionTypeLimits, missionLimits, sizeof(missionLimits));
    memcpy(campaignDefaultCommanderNameBytes, "G. BRAVER", sizeof(campaignDefaultCommanderNameBytes));
    MwResetCampaignCompany();
    availableRecruitCount = 7; /* 051E is zero instead after the restart clear. */
    memcpy(eventPlanetChoicePool0, pool0, sizeof(pool0));
    memcpy(eventPlanetChoicePool1, pool1, sizeof(pool1));
    memcpy(eventPlanetChoicePool2, pool2, sizeof(pool2));
    memcpy(eventPlanetChoicePool3, pool3, sizeof(pool3));
    memcpy(eventPlanetChoicePool4, pool4, sizeof(pool4));
    memcpy(eventPlanetChoicePool5, pool5, sizeof(pool5));
    InitializeStockTables();

    /* 002E, 0161..016F, 0B62..0F76. Allocation and the first picture read
     * happen later. FFFF forces the first indexed picture cache miss. */
    graphicsOverlaySelector = campaignMusicBufferSelector = compressedPictureBufferSelector = 0;
    indexedPictureOutputSelector = generalPictureBankSelector = cockpitPictureBankSelector = 0;
    activePictureBankSelector = secondaryPictureBankSelector = 0;
    indexedPictureDirectoryLoaded = 0;
    indexedPictureCachedIndex = UINT16_MAX;
    indexedPictureStoredBytes = 0;
    memset(indexedPictureDirectory, 0, sizeof(indexedPictureDirectory));
    indexedPictureFileHandle = generalPictureFileHandle = selectedPictureFileHandle = 0;
    selectedPictureFilename = NULL;
    musicFileHandle = 0;
    pictureCompressedByteCount = pictureOutputSelector = 0;
    pictureReadHighNibbleNext = pictureWriteLowNibbleNext = 0;
    pictureReadByteOffset = pictureWriteByteOffset = 0;

    changeDiskPrompt = (MwChangeDiskPrompt){
        "PLEASE CHANGE DISK IN DRIVE ", 'A',
        ":\r    IF YOU ARE USING:\r      5 1/4\" USE DISK 2\r      3 1/2\" USE DISK 1"
    };
    insertDiskOnePrompt = (MwInsertDiskPrompt){ "PLEASE PUT DISK 1 IN DRIVE ", 'A', ":" };
    memcpy(combatExecutableFilename, "BTECH.EXE", sizeof(combatExecutableFilename));
    combatDiskPrompt = (MwCombatDiskPrompt){
        "PUT SIMULATOR DISK INTO DRIVE ", 'A',
        ":\r      IF YOU ARE USING:\r        5 1/4\" USE DISK 3\r        3 1/2\" USE DISK 2"
    };
}
