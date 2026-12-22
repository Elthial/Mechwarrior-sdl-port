#include "mechwarrior/campaign.h"
#include "mechwarrior/campaign_mechanics.h"
#include "mechwarrior/campaign_economy.h"
#include "mechwarrior/campaign_ui.h"
#include "mechwarrior/campaign_input.h"
#include "mechwarrior/campaign_service.h"
#include "mechwarrior/campaign_market.h"
#include "mechwarrior/original_data.h"
#include "mechwarrior/campaign_startup.h"
#include "mechwarrior/campaign_events.h"
#include "mechwarrior/campaign_state.h"
#include "mechwarrior/campaign_pilots.h"
#include "mechwarrior/campaign_contracts.h"
#include "mechwarrior/campaign_travel.h"
#include "mechwarrior/campaign_options.h"
#include "mechwarrior/campaign_handoff.h"
#include "MW_MAIN_1090_UI.h"

_Static_assert(sizeof(uint8_t) == 1, "Native BYTE width");
_Static_assert(sizeof(uint16_t) == 2, "Native WORD width");
uint8_t campaignTimerInhibited, campaignTimerByte;
char combatExecutableFilename[10];
MwCombatDiskPrompt combatDiskPrompt;
uint8_t deploymentResolvedWithoutCombat;
char darkWingVictoryText[0x185];
char afterActionCrewHeading[0x0D],afterActionMechHeading[0x0D];
char afterActionSalvageHeading[9],afterActionPaymentHeading[9];
char afterActionPercentSuffix[2],afterActionPilotStatusText[3][8];
uint16_t afterActionRosterRowOffset;
uint16_t campaignMechTonnages[CAMPAIGN_MECH_KIND_COUNT];
uint16_t settlementPayoutPercent;
uint16_t houseDeductionRollThresholds[CAMPAIGN_HOUSE_COUNT];
uint16_t houseReducedPayoutPercentages[CAMPAIGN_HOUSE_COUNT];
uint16_t missionDeploymentUnitsByScenario[DEPLOYMENT_SCENARIO_TIME_COUNT];
char deploymentUneventfulText[0x56];
char afterActionKuritaFailure[0x8D],afterActionLiaoFailure[0x73],afterActionGeneralFailure[0x91];
char afterActionKuritaSuccess[0x62],afterActionLiaoSuccess[0x6C],afterActionGeneralSuccess[0x44];
char settlementSupplyDeductionText[0xA8],settlementPerformanceDeductionText[0xAC];
char settlementTransportDeductionText[0x98],settlementNoPaymentText[0x95],darkWingAttackFailedText[0x49];
const char *afterActionFailureMessages[CAMPAIGN_HOUSE_COUNT]={afterActionKuritaFailure,
    afterActionGeneralFailure,afterActionGeneralFailure,afterActionLiaoFailure,afterActionGeneralFailure};
const char *afterActionSuccessMessages[CAMPAIGN_HOUSE_COUNT]={afterActionKuritaSuccess,
    afterActionGeneralSuccess,afterActionGeneralSuccess,afterActionLiaoSuccess,afterActionGeneralSuccess};
const char *settlementDeductionMessages[3]={settlementSupplyDeductionText,
    settlementPerformanceDeductionText,settlementTransportDeductionText};
uint16_t campaignTimerTicks;
uint8_t campaignTimerAlternatingPhase, campaignTimerPhaseTicks;
uint8_t mouseInstalled, joystickInstalled, inputSinglePoll;
uint16_t joystickDirection, joystickButtonOnePressed, joystickButtonTwoPressed;
uint8_t joystickPreviousButtons;
uint16_t joystickXCount, joystickYCount, joystickDeflection;
uint16_t mouseMotionX,mouseMotionY;
uint8_t joystickRepeatActive;
uint16_t joystickRepeatDeadline,joystickNavigationKeys[9];
uint16_t joystickCentreX,joystickCentreY;
uint16_t joystickXDeflectionStep,joystickYDeflectionStep;
uint16_t joystickXLow, joystickXHigh, joystickYLow, joystickYHigh;
uint16_t joystickXFarLow, joystickXFarHigh, joystickYFarLow, joystickYFarHigh;

/* Original UI tables occupy1083..1154 without an overlapping raw DS image.
 * Authored records/text still require native-image initialization. */
MwUiRecord planetHubRecords[HUB_UI_RECORD_COUNT];
MwUiRecord contractHubRecords[CONTRACT_HUB_UI_RECORD_COUNT];
MwUiRecord remotePlanetHubRecords[HUB_UI_RECORD_COUNT];
MwUiMenu *uiMenu;
uint16_t selectedUiRecordIndex;
uint16_t uiSelectionChangedCodeOffset, uiIdleCodeOffset;
/* FF link probes are read BEFORE sentinel rejection. No invented early guard. */
uint16_t panelOriginX, panelOriginY, panelWidth, panelHeight;
uint16_t panelBorderPictureBase;
uint16_t panelBorderEnabled;
uint8_t commanderNameBytes[0x000A];
uint16_t ownedAmmoKindsByGroup[CAMPAIGN_AMMO_GROUPS * CAMPAIGN_OWNED_UNIT_SLOTS];
uint16_t ownedAmmoQuantitiesByGroup[CAMPAIGN_AMMO_GROUPS * CAMPAIGN_OWNED_UNIT_SLOTS];
uint16_t textPanelInsetX, textPanelInsetY;
uint16_t textPanelOriginX, textPanelOriginY;
uint16_t textPanelWidthPixels, textPanelHeightPixels;
uint16_t textPanelPreviousFont, textPanelFont;
uint16_t textPanelContinuationMode, textPanelYOverride;
uint16_t notificationTextInsetX[4], notificationTextInsetY[4];
uint16_t notificationColumns[4], notificationRows[4];
uint16_t notificationTextOffsets[4];
uint8_t notificationTextStorage[NOTIFICATION_TEXT_END - NOTIFICATION_TEXT_START];
MwChangeDiskPrompt changeDiskPrompt;
MwInsertDiskPrompt insertDiskOnePrompt;

/* Original 1090:016D. The allocator/loader assigns this selector later. */
uint16_t compressedPictureBufferSelector;

/* Original 1090:03F5/03F7 executable initializers. Do not substitute libc rand
 * or randomize these before the native BIOS seed call. */
uint16_t randomStateWord0 = 0x0615;
uint16_t randomStateWord1 = 0x1988;

/* Original 1090:0F6D..0F76; decoder-private storage. BYTE phases remain BYTEs,
 * not bools: direct helpers treat every nonzero phase alike. One canonical
 * owner, not a second copy of a raw DS image or serialized host structure. */
uint16_t pictureCompressedByteCount;
uint16_t pictureOutputSelector;
uint8_t pictureReadHighNibbleNext;
uint16_t pictureReadByteOffset;
uint8_t pictureWriteLowNibbleNext;
uint16_t pictureWriteByteOffset;

/* Native allocated-buffer WORDs; backing buffers belong to the allocator. */
uint16_t indexedPictureOutputSelector, generalPictureBankSelector;
uint16_t cockpitPictureBankSelector, activePictureBankSelector;
uint16_t secondaryPictureBankSelector;
uint8_t indexedPictureDirectoryLoaded;
uint16_t indexedPictureCachedIndex, indexedPictureStoredBytes;
uint8_t indexedPictureDirectory[INDEXED_PICTURE_DIRECTORY_BYTES];
uint16_t indexedPictureFileHandle, generalPictureFileHandle;
uint16_t selectedPictureFileHandle;
const char indexedPictureFilename[] = "MW_PICS.BIN";
const char generalPictureFilename[] = "MW_GPICS.BIN";
const char cockpitPictureFilename[] = "MW_CPICS.BIN";
const char primaryPictureFilename[] = "MW_1PICS.BIN";
const char secondaryPictureFilename[] = "MW_2PICS.BIN";
const char tPictureFilename[] = "MW_TPICS.BIN";
const char alternatePictureFilename[] = "MW_APICS.BIN";
const char fPictureFilename[] = "MW_FPICS.BIN";
/* Native private filename pointer; identity is tested only against 0E2C.
 * Host pointer keeps that identity; never serialize this as a native WORD. */
const char *selectedPictureFilename;

/* 6570 and 6694 point into the same variable-length records at 67B6. */
uint16_t planetRecordOffsets[CAMPAIGN_PLANET_COUNT];
uint8_t planetRecordStorage[PLANET_RECORDS_END - PLANET_RECORDS_START];
const uint8_t *calendarMonthNames[CAMPAIGN_MONTH_COUNT];
uint16_t calendarMonthNameWidths[CAMPAIGN_MONTH_COUNT];
uint16_t calendarMonthIndex, calendarYear;
uint16_t calendarTextX, calendarTextY;
uint8_t calendarBackground, calendarForeground;
uint8_t numericLeadingDigitSeen, numericGroupingEnabled;
uint8_t numericDecimalDigits[DECIMAL_DIGIT_COUNT];
uint16_t numericRemainderHigh, numericRemainderLow;
uint8_t numericSuppressLeadingZeros, numericNegativeSign;
uint16_t numericFieldDigitCount, numericCursorX, numericCursorY;
uint8_t numericBackgroundColour, numericForegroundColour;

/* Current planet, Great House and market state use WORDs even where the planet
 * record stores a BYTE. */
uint16_t currentPlanetIndex, currentPlanetLandscapeIndex;
uint16_t currentPlanetHouseIndex, currentPlanetMarketTier;
uint16_t currentPlanetFacilityDisplayFlag;
uint16_t currentPlanetMapPositionX, currentPlanetMapPositionY;
uint16_t planetMarketPremiumPercent, contractNegotiationAttemptLimit;
uint8_t houseNegotiationAttemptBase[CAMPAIGN_HOUSE_COUNT];
uint16_t ammunitionBasePrices[AMMUNITION_PRICE_COUNT];
uint16_t ammunitionTransactionPrices[AMMUNITION_PRICE_COUNT];
/* Shared by kind/component, NOT by owned Mech slot. 3FFD clears all 00DC bytes,
 * including the two trailing slots per row not reached by normal repair work. */
CampaignRepairAttemptRow repairAttemptFailuresByKind[REPAIR_ATTEMPT_KIND_COUNT];
_Static_assert(sizeof(repairAttemptFailuresByKind) == 0x00DC, "Native reset extent");

/* Market and repair values are restored for each campaign child. */
CampaignUnitDamage ownedUnitDamage[CAMPAIGN_OWNED_UNIT_SLOTS];
CampaignUnitDamage marketUnitDamage[CAMPAIGN_MARKET_UNIT_SLOTS];
CampaignUnitDamage generatedMechDamage;
uint8_t unitWeaponCounts[CAMPAIGN_MECH_KIND_COUNT];
uint8_t unitPriceTierMultipliers[UNIT_PRICE_TIER_COUNT];
uint16_t unitBasePrices[CAMPAIGN_UNIT_KIND_COUNT];
uint16_t unitTransactionPriceLow, unitTransactionPriceHigh;
uint16_t selectedOwnedUnitKind, selectedMarketUnitKind;
uint16_t unitRepairQuoteLow, unitRepairQuoteHigh;
uint16_t repairQuoteMechKind;
CampaignUnitDamage *repairQuoteDamage;
uint16_t componentRepairPriceLow, componentRepairPriceHigh;
uint16_t repairPriceCategory;
CampaignUnitDamage *componentRepairDamage;
CampaignSystemRepairPriceRow systemRepairBasePrices[CAMPAIGN_SYSTEM_COUNT];
uint16_t *weaponRepairPricesByKind[CAMPAIGN_MECH_KIND_COUNT];
uint16_t weaponRepairPrices[REPAIR_WEAPON_PRICE_WORD_COUNT];
uint8_t bodyRepairBasePricesByKind[CAMPAIGN_MECH_KIND_COUNT];

CampaignPilotIdentityStorage pilotIdentityStorage;
uint8_t rosterStatus[CAMPAIGN_ROSTER_SLOTS];
uint16_t rosterPayTiers[CAMPAIGN_ROSTER_SLOTS];
uint16_t rosterGunneryTiers[CAMPAIGN_ROSTER_SLOTS];
uint16_t rosterPilotingTiers[CAMPAIGN_ROSTER_SLOTS];
uint16_t rosterUnknownWords[CAMPAIGN_ROSTER_SLOTS];
uint16_t rosterMechAssignments[CAMPAIGN_ROSTER_SLOTS];
uint16_t rosterPortraitIds[CAMPAIGN_ROSTER_SLOTS];
uint8_t pilotGunneryTiers[CAMPAIGN_PILOT_ID_COUNT];
uint8_t pilotPilotingTiers[CAMPAIGN_PILOT_ID_COUNT];
uint8_t pilotExperienceCounts[CAMPAIGN_PILOT_ID_COUNT];
uint16_t pilotDefinitionOffsets[CAMPAIGN_PILOT_ID_COUNT];
uint8_t pilotDefinitionStorage[PILOT_DEFINITIONS_END - PILOT_DEFINITIONS_START];

uint16_t travelSquareRootValues[TRAVEL_ROOT_TABLE_COUNT];
uint16_t travelDestinationMapPositionX, travelDestinationMapPositionY;
uint16_t travelMapDeltaX, travelMapDeltaY, travelDestinationTimeWeight;
uint16_t travelDestinationPlanetOffset, travelDistanceUnits;
uint16_t travelQuoteCbillsLow, travelQuoteCbillsHigh;
uint16_t travelMapSelection, travelDestinationPlanetIndex;
uint16_t travelMarkerX, travelMarkerY;
uint16_t travelSavedMarkerX, travelSavedMarkerY;
uint16_t travelJoystickLastTick, travelAnimationFrameStep;
uint8_t travelDropShipSelected;
uint16_t hiredTransportReverseTerminator;
uint16_t hiredTransportFrames[HIRED_TRANSPORT_FRAME_COUNT];
uint16_t dropShipTravelFrames[DROPSHIP_TRAVEL_FRAME_COUNT];
char travelDestinationName[TRAVEL_PLANET_NAME_CAPACITY];
uint16_t alphabeticPlanetRecordOffsets[TRAVEL_PLANET_DIRECTORY_COUNT];
uint16_t travelSelectedHouseByteOffset, travelHousePlanetStart;
uint16_t travelHousePlanetCount;
uint16_t travelSelectedHouseRow;
char travelHouseSearchNames[TRAVEL_HOUSE_COUNT][0x10];
MwPanelDescriptor travelHouseBrowserPanel, travelHousePlanetPanel;
MwServiceCaption travelHouseBrowserLabels[TRAVEL_HOUSE_BROWSER_LINE_COUNT];
MwServiceCaption travelHouseSearchCaption;
MwServiceCaption travelHousePlanetRows[TRAVEL_PLANET_ROWS_PER_HOUSE];
MwServiceCaption travelHousePlanetCancelLabel;
static MwUiRecord travelHouseBrowserRecords[TRAVEL_HOUSE_BROWSER_RECORD_COUNT];
static MwUiRecord travelHousePlanetRecords[TRAVEL_HOUSE_PLANET_RECORD_COUNT];
static MwUiRecord travelMapRecords[TRAVEL_MAP_MENU_RECORD_COUNT];
MwUiMenu travelHouseBrowserMenu={travelHouseBrowserRecords,TRAVEL_HOUSE_BROWSER_RECORD_COUNT,
    &planetRecordStorage[0x686D-PLANET_RECORDS_START]};
MwUiMenu travelHousePlanetMenu={travelHousePlanetRecords,TRAVEL_HOUSE_PLANET_RECORD_COUNT,
    NULL,&planetRecordOffsets[(0x65FA-0x6570)/sizeof(uint16_t)],8};
MwUiMenu travelMapMenu={travelMapRecords,TRAVEL_MAP_MENU_RECORD_COUNT,
    &planetRecordStorage[0x697E -PLANET_RECORDS_START]};
MwPanelDescriptor travelDestinationHeaderPanel;
MwPanelDescriptor travelCostPanel, travelConfirmPanel, travelBrowsePanel;
MwServiceCaption travelDestinationHeaderLabels[2];
MwServiceCaption travelCostLabel, travelConfirmLabel, travelBrowseLabel;
char travelPopulationSuffix[9];
char travelLandscapeLabels[TRAVEL_LANDSCAPE_LABEL_COUNT][9];
char travelInsufficientFundsText[0x29];
uint16_t reserveAmmoQuantitiesByFamily[CAMPAIGN_AMMO_FAMILY_COUNT];
uint16_t reserveAmmoFreightRates[CAMPAIGN_AMMO_FAMILY_COUNT];

/* Stock generator policy and scratch restored on each campaign entry. */
uint8_t generatedKindRangeMaxima[STOCK_KIND_RANGE_COUNT];
uint8_t generatedKindRangeStarts[STOCK_KIND_RANGE_COUNT];
uint16_t generatedDamageMaximumIndex, generatedUnitKind;
uint16_t generatedAmmoKinds[CAMPAIGN_AMMO_GROUPS];
uint16_t generatedAmmoQuantities[CAMPAIGN_AMMO_GROUPS];
uint8_t generateStartingJenner;
uint8_t unitAmmoGroupCounts[CAMPAIGN_MECH_KIND_COUNT];
CampaignAmmoProfileEntry *unitAmmoProfiles[CAMPAIGN_MECH_KIND_COUNT];
CampaignAmmoProfileEntry unitAmmoProfileEntries[AMMO_PROFILE_ENTRY_COUNT];
uint8_t unitJumpJetGroupCounts[CAMPAIGN_MECH_KIND_COUNT];
uint16_t dealerUnitPurchaseLimit, unitsSoldSinceMarketRefresh;
uint16_t marketUnitCount, marketUnitKinds[CAMPAIGN_MARKET_UNIT_SLOTS];
uint16_t marketAmmoKindsByGroup[CAMPAIGN_AMMO_GROUPS * CAMPAIGN_MARKET_UNIT_SLOTS];
uint16_t marketAmmoQuantitiesByGroup[CAMPAIGN_AMMO_GROUPS * CAMPAIGN_MARKET_UNIT_SLOTS];
uint16_t availableRecruitCount, availableRecruitIds[RECRUIT_OFFER_SLOTS];
uint16_t ownedUnitCount, ownedUnitKinds[CAMPAIGN_OWNED_UNIT_SLOTS];
uint16_t houseFavorPoints[CAMPAIGN_HOUSE_COUNT], houseGrievancePoints[CAMPAIGN_HOUSE_COUNT];
uint16_t playerCombatCredit, generatingMissionOfferSlot;
uint16_t missionForceBudget, missionPaymentBaseThousands;
uint8_t missionForceWeightByUnitKind[CAMPAIGN_MECH_KIND_COUNT];
uint16_t housePaymentRollBias[CAMPAIGN_HOUSE_COUNT];
int16_t housePaymentAdjustmentPercent[CAMPAIGN_HOUSE_COUNT];
uint16_t houseSalvageBasePercent[CAMPAIGN_HOUSE_COUNT], houseAdvanceBasePercent[CAMPAIGN_HOUSE_COUNT];
uint8_t houseMissionTypeLimits[CAMPAIGN_HOUSE_COUNT * MISSION_TARGET_COLUMNS];
uint8_t majorCampaignMissionRollThreshold;
uint16_t missionDescriptionOffsets[MISSION_OFFER_SLOTS], missionPlanetRecordIndices[MISSION_OFFER_SLOTS];
uint16_t missionTargetHouseIndices[MISSION_OFFER_SLOTS], missionTypeCodes[MISSION_OFFER_SLOTS];
uint16_t missionEnemyHeavyCounts[MISSION_OFFER_SLOTS], missionEnemyMediumCounts[MISSION_OFFER_SLOTS];
uint16_t missionEnemyLightCounts[MISSION_OFFER_SLOTS], missionPaymentThousands[MISSION_OFFER_SLOTS];
uint16_t missionSalvagePercentages[MISSION_OFFER_SLOTS], missionAdvancePercentages[MISSION_OFFER_SLOTS];
uint16_t missionPaymentCeilingsThousands[MISSION_OFFER_SLOTS], missionSalvagePercentageCeilings[MISSION_OFFER_SLOTS];
uint16_t missionAdvancePercentageCeilings[MISSION_OFFER_SLOTS], missionScenarioCodes[MISSION_OFFER_SLOTS];
uint16_t housePlanetRangeStarts[CAMPAIGN_HOUSE_COUNT], housePlanetRangeCounts[CAMPAIGN_HOUSE_COUNT];
uint8_t missionDescriptionMaximumIndicesByCategory[MISSION_CATEGORY_COUNT];
uint16_t missionDescriptionListOffsetsByCategory[MISSION_CATEGORY_COUNT];
uint16_t missionDescriptionListEntries[MISSION_DESCRIPTION_LIST_WORDS];
uint8_t missionDescriptionStorage[MISSION_DESCRIPTION_STORAGE_END - MISSION_DESCRIPTION_STORAGE_START];
uint16_t houseMissionPlanetTableOffsets[CAMPAIGN_HOUSE_COUNT];
MwHouseMissionPlanetPolicy houseMissionPlanetPolicies[CAMPAIGN_HOUSE_COUNT];
uint16_t calendarSubmonthUnits, missionOfferCount;
uint16_t marketRefreshUnits, elapsedBillingMonths;
uint16_t campaignFundsLow, campaignFundsHigh;
uint16_t dropShipMissedUpkeepPayments, unpaidPilotWageMarker;
uint16_t pilotWageAmounts[CAMPAIGN_ROSTER_SLOTS];
/* 0D49 can clear04BF+pilot42 =04E9, immediately after the identity union.
 * Do not extend that aligned union through04EA and duplicate pay-tier storage. */
uint8_t pilotDepartureFlagTail;
uint8_t notificationPending[CAMPAIGN_NOTIFICATION_COUNT];

/* Mech Complex data: one owner per object, no emulated DS or address registry. */
uint16_t unitInspectionContextCode;
uint16_t ownedUnitListSelectedRow;
uint16_t marketUnitListSelectedRow;
uint16_t mechServiceMenuSelectedRow;
MwPanelDescriptor ownedUnitListPanel;
MwOwnedUnitListRow ownedUnitListRows[0x000D];
uint16_t selectedOwnedUnitSlot;
uint16_t selectedOwnedUnitByteOffset;
uint16_t selectedMechAmmoFamilies[0x0003];
uint16_t selectedMechAmmoQuantities[0x0003];
uint8_t unitConditionSystemFieldCounts[0x000A];
uint8_t unitConditionScoreDivisors[0x000B];
uint8_t mechNonfunctionalTextBytes[0x000E];
uint8_t unitDisplayTonnages[0x000A];
uint8_t unitDisplaySpeedsKph[0x000A];
uint8_t unitDisplayJumpCapacitiesMetres[0x000A];
uint16_t unitDetailPictureXOffsets[0x000B];
uint16_t unitDetailPictureYOrigins[0x000B];
uint8_t repairWorkIncomplete;
MwPanelDescriptor mechStatusPanel;
MwPanelDescriptor dropShipStatusPanel;
/* Private backing arrays; shared access goes through the typed menus below. */
static MwUiRecord mechServiceUiRecords[0x0005];
static MwUiRecord dropShipServiceUiRecords[0x0002];
uint16_t ownedListRowUnitByteOffset;
uint16_t saleMarketSlotByteOffset;
uint16_t selectedMechRearmQuoteLow;
uint16_t selectedMechRearmQuoteHigh;
uint16_t mechServiceNextAnimationTick;
uint16_t mechServiceAnimationByteOffset;
uint16_t repairTitleLeadingSpacesByKind[0x000B];
uint16_t repairSystemRowIndex;
uint16_t repairMenuSelectedCategory;
MwPanelDescriptor componentRepairPanel;
MwComponentConditionTextRow repairSystemConditionRows[0x000A];
MwComponentConditionTextRow repairWeaponConditionRows[0x000B];
MwUiRecord componentRepairUiRecords[REPAIR_UI_RECORD_COUNT];
uint8_t unitHeatSinkCounts[0x000A];
uint8_t repairNoJumpJetsTextBytes[0x0005];
uint8_t repairJumpJetCountTemplateBytes[0x0009];
uint8_t repairSuccessRollLimitsByMarketTier[0x0004];
uint16_t unusedRepairTimeByDamageTier[0x0004];
uint16_t mechDiagramUnitKind;
uint16_t bodyDamageTierFillColours[0x0004];
MwMechBodyDiagramLayout mechBodyDiagramLayouts[0x0008];
MwUiRecord ownedUnitListUiRecords[0x000D];
MwServiceCaption ownedUnitListHeading, mechStatusLabels[6], dropShipStatusLabels[3];
MwServiceCaption repairTitle, repairFooter;
MwBodyConditionText repairBodyCondition;
char shopUnitNames[CAMPAIGN_UNIT_KIND_COUNT][0x0F];
char unitDisplayNames[CAMPAIGN_UNIT_KIND_COUNT][0x0D];
char ammoFamilyDisplayNames[CAMPAIGN_AMMO_FAMILY_COUNT][0x0D];
char campaignDamageTierLabels[4][0x0D];
char unassignedMechWarriorText[0x0B], ownedListDoneText[0x18];
char cannotAffordRepairText[0x37], noRepairWorkText[0x1A];
char repairCompleteText[0x20], repairIncompleteText[0x1E], repairFailedText[0x17];
char repairWeaponLabelStorage[CAMPAIGN_MECH_KIND_COUNT][CAMPAIGN_WEAPON_SLOTS+1][0x0F];
char *repairWeaponLabels[CAMPAIGN_MECH_KIND_COUNT][CAMPAIGN_WEAPON_SLOTS+2];
uint8_t *mechDiagramBodyDamage;
MwMechDiagramRectangle *mechDiagramRectangle;
MwMechBodyDiagramLayout *mechBodyDiagramLayoutsByKind[CAMPAIGN_MECH_KIND_COUNT];

MwUiMenu planetHubMenu = { planetHubRecords, HUB_UI_RECORD_COUNT, (const uint8_t *)&introSeventhLeftText.text[0x31] };
MwUiMenu contractHubMenu = { contractHubRecords, CONTRACT_HUB_UI_RECORD_COUNT, (const uint8_t *)&introSeventhRightText.text[0x0D] };
MwUiMenu remotePlanetHubMenu = { remotePlanetHubRecords, HUB_UI_RECORD_COUNT, (const uint8_t *)&introSeventhRightText.text[0x37] };
/* FF probes alias362D (record15 X high),3B45 (kind9 failure8), and3B8B
 * (sensor price for kind8 low). Keep typed aliases, not host-endian BYTE casts. */
MwUiMenu ownedUnitListMenu = { ownedUnitListUiRecords, 0x0D, NULL, &componentRepairUiRecords[15].x, 8 };
MwUiMenu mechServiceMenu = { mechServiceUiRecords, 5, &repairAttemptFailuresByKind[9].failedByDamageIndex[8] };
MwUiMenu dropShipServiceMenu = { dropShipServiceUiRecords, 2, NULL, &systemRepairBasePrices[REPAIR_SENSORS].basePriceByMechKind[CAMPAIGN_UNIT_MARAUDER], 0 };
MwUiMenu componentRepairMenu = { componentRepairUiRecords, REPAIR_UI_RECORD_COUNT, &marketCapacityNavigationProbe };

/* Rearm/dealer objects are ordinary C data, independent of their disk encoding. */
MwPanelDescriptor rearmConfirmationPanel, saleConfirmationPanel;
MwPanelDescriptor marketUnitListPanel, marketMechStatusPanel, marketDropShipStatusPanel;
MwPanelDescriptor marketComponentPanel, mechComplexPanel;
MwServiceCaption rearmConfirmationLabels[3], saleConfirmationLabels[3];
MwServiceCaption marketListHeading, marketMechStatusLabels[4], marketDropShipStatusLabels[3];
MwServiceCaption mechComplexLabels[5], marketComponentTitle;
MwMarketUnitListRow marketUnitListRows[0x0D];
MwComponentConditionTextRow marketSystemConditionRows[0x0A], marketWeaponConditionRows[0x0A];
MwServiceCaption marketComponentDone;
MwServiceCaption marketWeaponHeading;
uint16_t hubSelectedRecordIndex;
MwBodyConditionText marketBodyCondition;
static MwUiRecord rearmConfirmationRecords[2], saleConfirmationRecords[2], marketUnitListRecords[0x0D];
static MwUiRecord marketMechRecords[3], marketDropShipRecords[2], marketComponentRecords[1], mechComplexRecords[4];
/* FF navigation probes alias the canonical caption/diagram/root-table owners;
 * they are read before the dispatcher rejects the FF navigation link. */
MwUiMenu rearmConfirmationMenu={rearmConfirmationRecords,2,NULL,&mechBodyDiagramLayouts[7].bodyRegions[7].x,8};
MwUiMenu saleConfirmationMenu={saleConfirmationRecords,2,NULL,&mechBodyDiagramLayouts[6].bodyRegions[1].width,0};
MwUiMenu marketUnitListMenu={marketUnitListRecords,0x0D,(const uint8_t *)&repairWeaponLabelStorage[CAMPAIGN_UNIT_SHADOW_HAWK][4][2]}; /*380D, DONE label byte. */
MwUiMenu marketMechMenu={marketMechRecords,3,NULL,&travelSquareRootValues[0x02DA],8}; /*529B, high BYTE. */
MwUiMenu marketDropShipMenu={marketDropShipRecords,2,NULL,&travelSquareRootValues[0x02EF],8}; /*52C5, high BYTE. */
MwUiMenu marketComponentMenu={marketComponentRecords,1,(const uint8_t *)&travelHousePlanetRows[7].text[16]}; /*5601, eighth row. */
MwUiMenu mechComplexMenu={mechComplexRecords,4,NULL,&repairWeaponConditionRows[1].display.y,0};
char ammoBayFullText[0x12], noMarketMechsText[0x2E];
char dealerPurchaseLimitText[0x33], purchaseInsufficientFundsText[0x17], ownedMechCapacityText[0x37];
char marketListDoneText[DEALER_LIST_NAME_COLUMNS];
uint16_t selectedMarketUnitSlot, selectedMarketUnitByteOffset;
uint16_t selectedMarketAmmoFamilies[CAMPAIGN_AMMO_GROUPS], selectedMarketAmmoQuantities[CAMPAIGN_AMMO_GROUPS];
uint16_t marketSystemRowIndex, purchaseOwnedSlotByteOffset;
uint16_t mechComplexAnimationFrames[MECH_COMPLEX_ANIMATION_FRAMES];

uint16_t campaignMusicBufferSelector, graphicsOverlaySelector;
uint16_t launcherMemoryTier;
uint8_t launcherExitCode, tandyGraphicsSelected, savedVideoMode;
uint8_t keyboardInterruptState;
uint16_t musicFileHandle;
char introNarrationLines[10][0x50];
MwIntroPositionedText introFirstLeftText,introFirstRightText;
MwIntroPositionedText introSecondLeftText,introSecondRightText;
MwIntroPositionedText introThirdLeftText,introThirdRightText;
MwIntroPositionedText introFourthLeftText,introFourthRightText;
MwIntroPositionedText introFifthLeftText,introFifthRightText;
MwIntroPositionedText introSixthLeftText,introSixthRightText;
MwIntroPositionedText introSeventhLeftText,introSeventhRightText;
uint16_t copyProtectionSelection;
uint16_t copyProtectionPictureIndices[COPY_PROTECTION_MECH_COUNT];
char copyProtectionCallsigns[COPY_PROTECTION_QUESTION_COUNT][COPY_PROTECTION_TEXT_CAPACITY];
char copyProtectionAnswers[COPY_PROTECTION_QUESTION_COUNT][COPY_PROTECTION_TEXT_CAPACITY];
char copyProtectionPrompt[0x85],copyProtectionAcceptedText[0x33];
uint8_t campaignTextInputBuffer[0x29];
uint16_t textInputCursorX,textInputCursorY,textInputMaximumIndex;
uint8_t textInputForeground,textInputBackground,textInputLastPhase;
uint16_t textInputLength;
uint16_t campaignEventPlanetSelectors[6];
uint8_t eventPlanetChoicePool0[8],eventPlanetChoicePool1[3];
uint8_t eventPlanetChoicePool2[4],eventPlanetChoicePool3[3];
uint8_t eventPlanetChoicePool4[4],eventPlanetChoicePool5[3];

MwCampaignEvent campaignEventRecords[CAMPAIGN_EVENT_RECORD_COUNT];
MwEventCommand campaignEventCommands[CAMPAIGN_EVENT_COMMAND_COUNT];
MwCampaignEvent *eventListEntries[CAMPAIGN_EVENT_LIST_ENTRIES];
MwCampaignEvent **eventLists[CAMPAIGN_EVENT_LIST_COUNT];
MwCampaignEvent *fixedCampaignEvent;
MwEventCaption eventChoiceCaptions[CAMPAIGN_EVENT_CAPTION_COUNT];
uint16_t eventDirectoryIndex,campaignEventClass,currentEventId,dispatchedEventCount;
uint8_t eventSeenFlags[CAMPAIGN_EVENT_SEEN_FLAGS];
uint8_t eventConditionResult,eventCombineWithAnd;
uint16_t eventScheduledMonthScratch,eventExpirySubmonthScratch,eventScheduledYearScratch;
uint8_t planetArrivalEventsPending,darkWingBaseVictoryRecorded,campaignRestartPending;
uint8_t eventChoiceCount,eventTextRowCount;
MwCampaignEvent *eventChoiceBranches[3];
uint16_t eventChoiceSavedFontIndex;
MwUiRecord eventTwoChoiceRecords[2],eventThreeChoiceRecords[3];
/* FF-link probes alias existing planet text bytes, NOT new globals at6C0E/2A. */
MwUiMenu eventTwoChoiceMenu={eventTwoChoiceRecords,2,&planetRecordStorage[0x6C0E -PLANET_RECORDS_START],NULL,0};
MwUiMenu eventThreeChoiceMenu={eventThreeChoiceRecords,3,&planetRecordStorage[0x6C2A-PLANET_RECORDS_START],NULL,0};
MwEventClassHandler eventClassHandlers[7]={MwShowCampaignEventText,MwShowCampaignEventText,
    MwShowCampaignEventText,MwShowClassThreeEventPages,MwShowCampaignEventText,
    MwShowCampaignEventText,MwShowCampaignEventText};
const MwEventCommand *eventOperandCursor;

uint8_t unidentifiedField18,missionCategoryOrMemoryTier,deploymentLandscapeIndex;
uint8_t combatEnemyHeavyCount,combatEnemyMediumCount,combatEnemyLightCount;
uint8_t combatPlanetSelector,combatScenarioCode,deploymentTerrainDetailLevel;
CampaignSalvageEntry salvageEntries[4];
uint16_t returnedDisabledEnemyCount;
uint8_t combatTransitionResult,acceptedContractActive;
uint8_t unidentifiedField19[2];
uint16_t commanderAgeYears,houseNetStandings[CAMPAIGN_HOUSE_COUNT];
uint16_t requestedContractPaymentThousands,requestedContractSalvagePercent;
uint16_t requestedContractAdvancePercent,requestContractPaymentEnabled;
uint16_t requestContractSalvageEnabled,requestContractAdvanceEnabled;
uint8_t unidentifiedField20[6];
uint16_t acceptedContractPaymentThousands,acceptedContractSalvagePercent;
uint16_t acceptedContractAdvancePercent,remainingContractPaymentThousands;
uint8_t audioOptionLabelIndex,campaignTerrainDetailLevel;
uint16_t acceptedContractTargetHouseIndex,playerSkillProgress;
uint8_t defaultHouseMissionTypeLimits[0x28],campaignDefaultCommanderNameBytes[0x0A];
uint16_t companyMenuSelectedRow,barMenuSelectedRow,optionsMenuSelection;

/* Native UI directories become typed references. Persistent pilot tables
 * remain parallel arrays; these objects do not invent a packed pilot record. */
MwPanelDescriptor companyMenuPanel,commanderProfilePanel,crewLabelsPanel,barMenuPanel,recruitInterviewPanel;
MwServiceCaption companyMenuLabels[4],commanderProfileLabels[11],crewLabels[7],barMenuLabels[4],recruitInterviewLabels[3];
char commanderProfileName[0x0A],commanderReputationLabels[COMMANDER_REPUTATION_COUNT][0x10];
char houseAttitudeLabels[5][0x0A],pilotSkillLabels[4][0x0A];
const char *houseAttitudeText[9];
char pilotAssignmentCaptions[PILOT_ASSIGNMENT_CAPTION_COUNT][PILOT_ASSIGNMENT_CAPTION_BYTES];
uint8_t pilotAssignmentCaptionColours[PILOT_ASSIGNMENT_CAPTION_COUNT];
uint16_t crewScreenRightEdge,pilotCardRosterSlot,pilotCardTextX,displayedPilotId;
uint16_t pilotCardGunneryTier,pilotCardPilotingTier,pilotCardPortraitId,pilotCardQuotedWageTier,pilotCardOwnedUnitSlot,pilotCardColumnOrigins[PILOT_CARD_COUNT];
uint16_t assignmentSelectedPilotSlot,assignmentCandidateOwnedSlot,assignmentConflictingPilotSlot,assignmentConflictingOwnedSlot;
uint8_t assignmentConflictHighlighted;
uint16_t recruitOfferSlot,selectedRecruitPilotId;
char recruitStatLabels[0x17],noAvailableRecruitsText[0x21],fullFourPilotRosterText[0x33],fullThreePilotRosterText[0x35];
const MwPilotDefinitionPrefix *pilotDefinitions[CAMPAIGN_PILOT_ID_COUNT];
const char *pilotDialogue[CAMPAIGN_PILOT_ID_COUNT];
static MwUiRecord companyRecords[3],crewRecords[5],barRecords[3],recruitInterviewRecords[2];
/*0960 reads FF-link probes before rejecting the link. Options and restore
 * now own the mutable bytes also probed by Bar and recruitment. */
static const uint8_t companyNavigationPadding = 0; /* 3020 */
MwUiMenu companyMenu={companyRecords,3,&companyNavigationPadding};
MwUiMenu crewMenu={crewRecords,5,&rearmConfirmationRecords[1].textRecord};
MwUiMenu barMenu={barRecords,3,NULL};
MwUiMenu recruitInterviewMenu={recruitInterviewRecords,2,NULL,&saveListRows[4].display.x,0};

MwPanelDescriptor contractOfficePanel,contractActionsPanel;
MwServiceCaption contractOfficeLabels[2],contractActionLabels[3];
static MwUiRecord contractOfficeRecords[2],contractActionRecords[6];
/* 0960 probes 5661 and 5807 when following FF from these menus. */
MwUiMenu contractOfficeMenu={contractOfficeRecords,2,NULL,&travelHousePlanetRows[12].display.y,0};
MwUiMenu contractActionsMenu={contractActionRecords,6,(const uint8_t *)&travelHousePlanetCancelLabel.text[5]};
uint16_t negotiatingMissionOfferSlot,negotiatingMissionOfferByteOffset;
uint8_t contractRequestEditorInitialized,contractRequestTextColour;
uint16_t contractRequestTermByteOffset,contractNegotiationAttempts;
uint8_t negotiationRequestsSatisfied;
uint16_t contractDateYearXOffsets[CAMPAIGN_MONTH_COUNT];
uint16_t requestedTermX[3],requestedTermY[3],requestedTermDigits[3];
char contractNarrative[0x013C],houseContractNames[CAMPAIGN_HOUSE_COUNT][8];
char submitContractCaption[6],acceptContractCaption[6];
const uint8_t *contractOfficePlanetGroups[CAMPAIGN_HOUSE_COUNT];
uint16_t houseExtraEnemyRollThresholds[CAMPAIGN_HOUSE_COUNT];
char noContractsText[0x2B],negotiationTerminatedText[0x47];
char contractAcceptedText[0x1B],houseContractRefusalText[0x5F];
uint16_t acceptedContractAdvanceCbillsLow,acceptedContractAdvanceCbillsHigh;
uint8_t deploymentRefusalCount,deploymentPenaltySuppressed;
char commanderNeedsMechText[0x37],assignedMechUnreadyText[0x3A],contractCancelledText[0x4F];

/* Native reserve-ammunition shop state and shared caption/menu owners. */
uint16_t reserveAmmoShopSelectedRow,reserveAmmoPreviewSelection;
uint8_t reserveAmmoSelling,reserveAmmoMechColours[11];
char reserveAmmoBuyLabel[5],reserveAmmoSellLabel[5];
MwServiceCaption reserveAmmoShopHeading,reserveAmmoFamilyLabels[6],reserveAmmoDoneLabel;
MwReserveAmmoQuantityRow reserveAmmoQuantityRows[6];
MwPanelDescriptor reserveAmmoShopPanel,reserveAmmoCompatibilityPanels[6];
MwServiceCaption reserveAmmoCompatibilityHeadings[6];
uint16_t reserveAmmoCompatibleMechs[6][6];
MwUiRecord reserveAmmoShopRecords[RESERVE_AMMO_MENU_ROWS];
/* Native FF-neighbour probe is 1090:505A, the existing travel table WORD. */
MwUiMenu reserveAmmoShopMenu={reserveAmmoShopRecords,RESERVE_AMMO_MENU_ROWS,NULL,&travelSquareRootValues[0x1BA],0};

static void InitializeIntroUi(void)
{
    static const char narration[][0x50] = {
        "BETWEEN THE FALL OF THE ANCIENT STAR",
        "LEAGUE AND THE RISE OF THE HEIRS OF",
        "STEINER-DAVION THERE LIVED AN AGE",
        "OF WAR UNLIKE ANY BEFORE OR SINCE.",
        "FIVE GREAT HOUSES STRUGGLED FIERCELY",
        "FOR SOLE POSSESSION OF THE INNER SPHERE",
        "OF MAN. ACROSS THIS TROUBLED STARSCAPE",
        "MARCHED MIGHTY MACHINES OF WAR LIKE",
        "TITANS THROUGH A GREAT STORM OF FIRE.",
        "IT WAS AN AGE OF HIGH ADVENTURE..."
    };
    memcpy(introNarrationLines, narration, sizeof(narration));
    introFirstLeftText = (MwIntroPositionedText){ 7, 47,
        "COMBAT SIMULATOR\r\r  PAUL BOWMAN" };
    introFirstRightText = (MwIntroPositionedText){ 204, 53,
        "ROLE-PLAYING SYSTEM\r\r    PETER FOKOS" };
    introSecondLeftText = (MwIntroPositionedText){ 10, 45,
        "   DESIGN\r\r JOHN SKEEL\r\rTERRY ISHIDA" };
    introSecondRightText = (MwIntroPositionedText){ 244, 63,
        "  DESIGN\r\rPAUL BOWMAN\r\rDAMON SLYE" };
    introThirdLeftText = (MwIntroPositionedText){ 0, 45,
        "      ART\r\rPETER\r MITCHELL-DAYTON\r\rCAITLIN\r MITCHELL-DAYTON\r\r  STEVE SNYDER" };
    introThirdRightText = (MwIntroPositionedText){ 240, 45,
        "    ART\r\rRON WINNICK\r\rCHUCK AUSTEN\r\rKOBI MILLER" };
    introFourthLeftText = (MwIntroPositionedText){ 3, 49,
        "   3D ART\r\r CYRUS KANGA" };
    introFourthRightText = (MwIntroPositionedText){ 231, 77,
        "    3D ART\r\rMARK BRENNEMAN" };
    introFifthLeftText = (MwIntroPositionedText){ 8, 44,
        "     MUSIC\r\rRUSSELL LIEBLICH\r\r MICHAEL LATHAM\r\r   GARY BOREN" };
    introFifthRightText = (MwIntroPositionedText){ 231, 71,
        "    SOUNDS\r\rBRYCE MORSELLO" };
    introSixthLeftText = (MwIntroPositionedText){ 3, 50,
        "   PRODUCER\r\rJOHN A.S. SKEEL" };
    introSixthRightText = (MwIntroPositionedText){ 210, 50,
        "ASSOCIATE PRODUCER\r\r  STEVE ACKRICH" };
    introSeventhLeftText = (MwIntroPositionedText){ 0, 55,
        "BATTLETECH AND\r\rMECHWARRIOR ARE\r\rREGISTERED TRADEMARKS\r\rOF FASA CORPORATION\r\r"
        "AND ARE USED UNDER\r\rEXCLUSIVE LICENSE." };
    introSeventhRightText = (MwIntroPositionedText){ 22, 179,
        "  SIMULATION SOFTWARE COPYRIGHT 1989 DYNAMIX\r\rROLE-PLAYING SOFTWARE "
        "COPYRIGHT 1989 ACTIVISION" };

    /* 0F8F and 163A use three consecutive entries per picture. */
    copyProtectionSelection = 0;
    static const uint16_t pictures[] = { 22, 24, 25, 26, 28, 29, 30, 31 };
    memcpy(copyProtectionPictureIndices, pictures, sizeof(pictures));
    static const char callsigns[][COPY_PROTECTION_TEXT_CAPACITY] = {
        "WHISKEY DELTA TANGO",
        "XRAY ZULU CHARLIE",
        "FOXTROT ECHO DELTA",
        "FOXTROT OSCAR XRAY",
        "SIERRA ECHO XRAY",
        "JULIET ALPHA SIERRA",
        "PAPA FOXTROT",
        "ECHO GOLF ALPHA",
        "VICTOR VICTOR",
        "LIMA GOLF",
        "ROMEO ALPHA ZULU",
        "FOXTROT ALPHA DELTA",
        "CHARLIE CHARLIE",
        "HOTEL OSCAR TANGO",
        "FOXTROT ALPHA ROMEO",
        "TANGO INDIA NOVEMBER",
        "PAPA BRAVO",
        "WHISKEY ALPHA ROMEO",
        "BRAVO ALPHA DELTA",
        "MIKE ALPHA SIERRA",
        "ZULU ALPHA ROMEO",
        "CHARLIE ALPHA TANGO",
        "HOTEL OSCAR TANGO",
        "BRAVO ALPHA BRAVO"
    };
    memcpy(copyProtectionCallsigns, callsigns, sizeof(callsigns));
    static const char answers[][COPY_PROTECTION_TEXT_CAPACITY] = {
        "NIGHT STALKER",
        "FUTURE GUARD",
        "RED DAWN",
        "DUCK SOUP",
        "DRAGON TAIL",
        "YELLOW BIRD",
        "TIN MAN",
        "BLACK WITCH",
        "RED ARROW",
        "SLASHER",
        "GLORY BOY",
        "BAD DREAM",
        "BLACK JACK",
        "RED LANCE",
        "SAKHARA",
        "GRAVE WALKER",
        "MAD DOG",
        "SILVER HAWK",
        "RENEGADE",
        "SMALL ROOM",
        "BLACK BARON",
        "SNOW FIRE",
        "SCREAMING EAGLE",
        "GRIM JIM"
    };
    memcpy(copyProtectionAnswers, answers, sizeof(answers));
    memcpy(copyProtectionPrompt,
        "IN THE INITIATION SEQUENCE FOR\r\rTHIS MECH, THE FOLLOWING CODE\r\rCHECK "
        "REQUIRES WHAT AUTHORIZATION?\r\r\rCODE CHECK:\r\rAUTHORIZATION CODE:", sizeof(copyProtectionPrompt));
    memcpy(copyProtectionAcceptedText,
        "AUTHORIZATION CONFIRMED!\r\rGLAD TO HAVE YOU ABOARD.", sizeof(copyProtectionAcceptedText));
}

static void InitializeSettlementUi(void)
{
    /* 1491, 166A and 1786 already have shared C pointer directories.
     * Restore the messages without touching the resident exchange. */
    memcpy(afterActionCrewHeading, "CREW STATUS:", sizeof(afterActionCrewHeading));
    memcpy(afterActionMechHeading, "MECH STATUS:", sizeof(afterActionMechHeading));
    memcpy(afterActionSalvageHeading, "SALVAGE:", sizeof(afterActionSalvageHeading));
    memcpy(afterActionPaymentHeading, "PAYMENT:", sizeof(afterActionPaymentHeading));
    memcpy(afterActionPercentSuffix, "%", sizeof(afterActionPercentSuffix));
    static const char status[][8] = { "OK", "KILLED", "MISSING" };
    memcpy(afterActionPilotStatusText, status, sizeof(status));
    memcpy(deploymentUneventfulText,
        "\r\rA VERY BORING AND UNEVENTFUL TOUR OF\rGARRISON DUTY LEAVES YOU RICHER AND\r"
        "UNSCATHED.", sizeof(deploymentUneventfulText));
    memcpy(afterActionKuritaFailure,
        "\rYOUR PITIFUL FAILURE IN THIS SIMPLE\rASSIGNMENT SHOWS YOUR LACK OF ABILITY\r"
        "AND IS WITHOUT HONOR. A TRUE WARRIOR\rWOULD ASK PERMISSION TO DIE.", sizeof(afterActionKuritaFailure));
    memcpy(afterActionLiaoFailure,
        "\rIS THIS HOW YOU WOULD BRING GLORY TO\rHOUSE LIAO? INSOLENT DOG! SUCH A\r"
        "FAILURE SHOULD BE PUNISHED WITH YOUR\rDEATH!", sizeof(afterActionLiaoFailure));
    memcpy(afterActionGeneralFailure,
        "\rWE ARE MOST DISPLEASED WITH YOUR\rINABILITY TO ACHIEVE EVEN SIMPLE\rMILITARY "
        "GOALS. IT WILL BE DIFFICULT\rTO TRUST YOU WITH FUTURE\rRESPONSIBILITY.", sizeof(afterActionGeneralFailure));
    memcpy(afterActionKuritaSuccess,
        "\r\rA MOST EXCELLENT VICTORY! SO WELL DID\rYOU FIGHT ONE WOULD HARDLY BELIEVE "
        "YOU\rTO BE MERCENARIES.", sizeof(afterActionKuritaSuccess));
    memcpy(afterActionLiaoSuccess,
        "\r\rYOUR SUCCESS IN THIS ASSIGNMENT HAS\rBROUGHT HONOR TO THE MOST HIGH AND\r"
        "UNIVERSAL PARAGON CHANCELLOR LIAO.", sizeof(afterActionLiaoSuccess));
    memcpy(afterActionGeneralSuccess,
        "\r\rWELL DONE! YOUR SUCCESS IN THIS\rASSIGNMENT WILL NOT GO UNNOTICED.", sizeof(afterActionGeneralSuccess));
    memcpy(settlementSupplyDeductionText,
        "\rTHE MILITARY LIASON OFFICER INFORMS YOU:\rYOU HAVE EXCEEDED YOUR SUPPLY "
        "ALLOTMENT\rON THIS ASSIGNMENT. IT WILL BE NECESSARY\rTO DEDUCT THESE EXTRA "
        "CHARGES FROM YOUR\rFEE.", sizeof(settlementSupplyDeductionText));
    memcpy(settlementPerformanceDeductionText,
        "\rTHE MILITARY LIASON OFFICER INFORMS YOU:\rOVERALL, THIS MISSION HAS BEEN A\r"
        "DISAPPOINTMENT AND IT IS NECESSARY TO CUT\rOUR LOSSES. REGRETTABLY, WE MUST "
        "REDUCE\rYOUR PAYMENTS.", sizeof(settlementPerformanceDeductionText));
    memcpy(settlementTransportDeductionText,
        "\rYOU WERE ABANDONED IN THE FIELD BY THE\rHOUSE TRANSPORTS. TRANSPORTAION "
        "COSTS TO\rGET OUT OF THE SYSTEM HAVE EATEN INTO\rYOUR PROFITS ON THIS ASSIGNMENT.", sizeof(settlementTransportDeductionText));
    memcpy(settlementNoPaymentText,
        "\rDESPITE APPARENT SUCCESS, IN OUR OPINION\rYOUR PERFORMANCE ON THIS "
        "ASSIGNMENT\rCONSTITUTES A BREACH OF CONTRACT!\rYOU WILL RECEIVE NO FURTHER "
        "PAYMENT!", sizeof(settlementNoPaymentText));
    memcpy(darkWingAttackFailedText,
        "\r\rTHE DARKWING CRUSH YOUR ATTACK. IN THE\rCONFUSION YOU MANAGE AN ESCAPE.", sizeof(darkWingAttackFailedText));
    memcpy(darkWingVictoryText,
        "AS OILY SMOKE BEGINS TO RISE FROM THE LAST\rDARKWING MECH, THE INFANTRY "
        "FLEES. INSIDE THE\rABANDONDED BUNKER A HIGH SECURITY VAULT BREAKS\rUNDER "
        "CONCENTRATED LASER FIRE. BEYOND THE RUINED\rDOOR THE SACRED CHALICE OF HERNE "
        "SPARKLES WITH\rREFLECTED LIGHT.\rBACK ON ANDER' S MOON, THE CHALICE AND DATA "
        "DISK\rON OPERATION INROAD CLEAR THE VANDENBURG NAME\rAND THE FAMILY TITLE AND "
        "HONOR IS RESTORED.\0", sizeof(darkWingVictoryText));
}

static void InitializeHubUi(void)
{
    hubSelectedRecordIndex = 0;
    numericLeadingDigitSeen = numericGroupingEnabled = 0;
    memset(numericDecimalDigits, 0, sizeof(numericDecimalDigits));
    numericRemainderHigh = numericRemainderLow = 0;
    numericSuppressLeadingZeros = numericNegativeSign = 0;
    numericFieldDigitCount = numericCursorX = numericCursorY = 0;
    numericBackgroundColour = numericForegroundColour = 0;

    /* 5ED3 holds near offsets into four consecutive notification strings. */
    static const uint16_t insetX[] = { 12, 12, 12, 12 };
    memcpy(notificationTextInsetX, insetX, sizeof(insetX));
    static const uint16_t insetY[] = { 8, 8, 8, 8 };
    memcpy(notificationTextInsetY, insetY, sizeof(insetY));
    static const uint16_t columns[] = { 27, 28, 33, 33 };
    memcpy(notificationColumns, columns, sizeof(columns));
    static const uint16_t rows[] = { 5, 7, 6, 6 };
    memcpy(notificationRows, rows, sizeof(rows));
    static const uint16_t offsets[] = { 0x5EDB, 0x5F23, 0x5F91, 0x5FF7 };
    memcpy(notificationTextOffsets, offsets, sizeof(offsets));
    static const uint8_t messages[] =
        "FOR THE SECOND MONTH IN\rA ROW YOU COULD NOT PAY\rYOUR CREW SO THEY LEFT." "\0"
        "FOR THE SECOND MONTH IN\rA ROW YOU COULD NOT PAY\rYOUR DROP SHIP EXPENSES\rSO "
        "THE CREW LEFT WITH\rYOUR DROP SHIP." "\0"
        "YOU DON'T HAVE ENOUGH MONEY\rTO PAY YOUR CREW THIS MONTH,\rBUT THEY AGREE TO "
        "HANG ON\rFOR ANOTHER MONTH." "\0"
        "YOU DON'T HAVE ENOUGH MONEY\rTO PAY YOUR DROP SHIP CREW\rTHIS MONTH, BUT THEY "
        "AGREE TO\rHANG ON FOR ANOTHER MONTH.";
    _Static_assert(sizeof(messages) == sizeof(notificationTextStorage), "Notification offsets");
    memcpy(notificationTextStorage, messages, sizeof(messages));

    /* 1090:1083 */
    planetHubMenu.records[0] = (MwUiRecord){ 1, 0, 65, 65, CAMPAIGN_CONTINUE_COMPANY_MENU, 1, NULL, NULL, 5, 1, 0xFF, 3 };
    planetHubMenu.records[1] = (MwUiRecord){ 1, 0, 65, 115, CAMPAIGN_CONTINUE_MECH_COMPLEX, 1, NULL, NULL, 0, 2, 0xFF, 4 };
    planetHubMenu.records[2] = (MwUiRecord){ 1, 0, 65, 165, CAMPAIGN_CONTINUE_CONTRACT_OFFICE, 1, NULL, NULL, 1, 3, 0xFF, 5 };
    planetHubMenu.records[3] = (MwUiRecord){ 1, 0, 230, 65, CAMPAIGN_CONTINUE_OPEN_TRAVEL_SCREEN, 2, NULL, NULL, 2, 4, 0, 0xFF };
    planetHubMenu.records[4] = (MwUiRecord){ 1, 0, 230, 115, CAMPAIGN_CONTINUE_BAR, 2, NULL, NULL, 3, 5, 1, 0xFF };
    planetHubMenu.records[5] = (MwUiRecord){ 1, 0, 230, 165, CAMPAIGN_CONTINUE_OPTIONS, 2, NULL, NULL, 4, 0, 2, 0xFF };

    /* 1090:10D7 */
    contractHubMenu.records[0] = (MwUiRecord){ 1, 0, 65, 65, CAMPAIGN_CONTINUE_COMPANY_MENU, 1, NULL, NULL, 2, 1, 0xFF, 0xFF };
    contractHubMenu.records[1] = (MwUiRecord){ 1, 0, 65, 115, CAMPAIGN_CONTINUE_MECH_COMPLEX, 1, NULL, NULL, 0, 2, 0xFF, 0xFF };
    contractHubMenu.records[2] = (MwUiRecord){ 1, 0, 65, 165, CAMPAIGN_CONTINUE_ATTEMPT_DEPLOYMENT, 1, NULL, NULL, 1, 0, 0xFF, 0xFF };

    /* 1090:1101 */
    remotePlanetHubMenu.records[0] = (MwUiRecord){ 1, 0, 65, 65, CAMPAIGN_CONTINUE_COMPANY_MENU, 1, NULL, NULL, 5, 1, 0xFF, 3 };
    remotePlanetHubMenu.records[1] = (MwUiRecord){ 1, 0, 65, 115, CAMPAIGN_CONTINUE_MECH_COMPLEX, 1, NULL, NULL, 0, 3, 0xFF, 4 };
    remotePlanetHubMenu.records[2] = (MwUiRecord){ 1, 0, 65, 165, 0, 1, NULL, NULL, 1, 0, 0xFF, 0xFF };
    remotePlanetHubMenu.records[3] = (MwUiRecord){ 1, 0, 230, 65, CAMPAIGN_CONTINUE_OPEN_TRAVEL_SCREEN, 2, NULL, NULL, 1, 4, 0, 0xFF };
    remotePlanetHubMenu.records[4] = (MwUiRecord){ 1, 0, 230, 115, CAMPAIGN_CONTINUE_BAR, 2, NULL, NULL, 3, 5, 1, 0xFF };
    remotePlanetHubMenu.records[5] = (MwUiRecord){ 1, 0, 230, 165, CAMPAIGN_CONTINUE_OPTIONS, 2, NULL, NULL, 4, 0, 0xFF, 0xFF };
}

static void InitializePersonnelUi(void)
{
    companyMenuSelectedRow = barMenuSelectedRow = 0;
    crewScreenRightEdge = pilotCardRosterSlot = pilotCardTextX = displayedPilotId = 0;
    pilotCardGunneryTier = pilotCardPilotingTier = pilotCardPortraitId = 0;
    pilotCardQuotedWageTier = pilotCardOwnedUnitSlot = 0;
    static const uint16_t columnOrigins[] = { 44, 112, 180, 248 };
    memcpy(pilotCardColumnOrigins, columnOrigins, sizeof(columnOrigins));
    static const char reputations[][0x10] = { "RISKY", "WORTH WATCHING", "VETERAN", "ELITE" };
    memcpy(commanderReputationLabels, reputations, sizeof(reputations));
    static const char attitudes[][0x0A] = { "HATRED", "NEGATIVE", "NEUTRAL", "POSITIVE", "CONFIDENT" };
    memcpy(houseAttitudeLabels, attitudes, sizeof(attitudes));
    static const uint8_t standingToLabel[] = { 0, 1, 1, 1, 2, 3, 3, 3, 4 };
    for (unsigned i = 0; i < sizeof(standingToLabel); ++i)
        houseAttitudeText[i] = houseAttitudeLabels[standingToLabel[i]];
    static const char assignments[][PILOT_ASSIGNMENT_CAPTION_BYTES] = {
        "DISMISS",
        "NONE",
        "LOCUST",
        "WASP",
        "JENNER",
        "PHOENIX",
        "SHADOW",
        "WOLVERINE",
        "RIFLEMAN",
        "WARHAMMER",
        "MARAUDER",
        "B-MASTER"
    };
    memcpy(pilotAssignmentCaptions, assignments, sizeof(assignments));
    memset(pilotAssignmentCaptionColours, 3, sizeof(pilotAssignmentCaptionColours));
    memcpy(commanderProfileName, "G BRAVER ", sizeof(commanderProfileName));
    memcpy(recruitStatLabels, "NAME\rGUNRY\rPILOT\rPAY", sizeof("NAME\rGUNRY\rPILOT\rPAY"));
    memcpy(noAvailableRecruitsText, "THERE'S NOBODY AROUND RIGHT NOW.", sizeof(noAvailableRecruitsText));
    memcpy(fullFourPilotRosterText,
        "SORRY!\rYOU CAN'T HIRE\rMORE THAN THREE\rCREW MEMBERS", sizeof(fullFourPilotRosterText));
    memcpy(fullThreePilotRosterText,
        "SORRY!\rYOU CAN'T HIRE\rMORE THAN TWO\rCREW MEMBERS", sizeof("SORRY!\rYOU CAN'T HIRE\rMORE THAN TWO\rCREW MEMBERS"));

    /* 1090:21CE */
    companyMenuPanel = (MwPanelDescriptor){ 160, 130, 140, 20, 4, 1, 8, 4 };
    companyMenuPanel.lines[0] = SetCaption(&companyMenuLabels[0], 22, 8, 8, "BLAZING ACES");
    companyMenuPanel.lines[1] = SetCaption(&companyMenuLabels[1], 22, 20, 3, "    CREW    ");
    companyMenuPanel.lines[2] = SetCaption(&companyMenuLabels[2], 22, 30, 3, "  NEWS NET  ");
    companyMenuPanel.lines[3] = SetCaption(&companyMenuLabels[3], 22, 40, 3, "    DONE    ");

    /* 1090:222E */
    companyMenu.records[0] = TextChoice(1, 182, 150, CAMPAIGN_CONTINUE_CREW_MENU,
        companyMenuPanel.lines[1], 2, 1, 0xFF, 0xFF);
    companyMenu.records[1] = TextChoice(1, 182, 160, CAMPAIGN_CONTINUE_NEWSNET,
        companyMenuPanel.lines[2], 0, 2, 0xFF, 0xFF);
    companyMenu.records[2] = TextChoice(1, 182, 170, CAMPAIGN_CONTINUE_PLANET_HUB,
        companyMenuPanel.lines[3], 1, 0, 0xFF, 0xFF);

    /* 1090:2258 */
    commanderProfilePanel = (MwPanelDescriptor){ 10, 20, 114, 12, 11, 1, 6, 4 };
    commanderProfilePanel.lines[0] = SetCaption(&commanderProfileLabels[0], 30, 6, 8, "BLAZING ACES");
    commanderProfilePanel.lines[1] = SetCaption(&commanderProfileLabels[1], 8, 16, 3, "COMMANDER:");
    commanderProfilePanel.lines[2] = SetCaption(&commanderProfileLabels[2], 8, 24, 3, "AGE:");
    commanderProfilePanel.lines[3] = SetCaption(&commanderProfileLabels[3], 8, 32, 3, "REPUTATION:");
    commanderProfilePanel.lines[4] = SetCaption(&commanderProfileLabels[4], 8, 40, 3, "WEALTH:");
    commanderProfilePanel.lines[5] = SetCaption(&commanderProfileLabels[5], 8, 48, 3, "FAMILY ATTITUDES:");
    commanderProfilePanel.lines[6] = SetCaption(&commanderProfileLabels[6], 12, 56, 3, "KURITA :");
    commanderProfilePanel.lines[7] = SetCaption(&commanderProfileLabels[7], 12, 64, 3, "STEINER:");
    commanderProfilePanel.lines[8] = SetCaption(&commanderProfileLabels[8], 12, 72, 3, "MARIK  :");
    commanderProfilePanel.lines[9] = SetCaption(&commanderProfileLabels[9], 12, 80, 3, "LIAO   :");
    commanderProfilePanel.lines[10] = SetCaption(&commanderProfileLabels[10], 12, 88, 3, "DAVION :");

    /* 1090:2325 */
    crewLabelsPanel = (MwPanelDescriptor){ 0, 68, 44, 8, 7, 0, 6, 4 };
    crewLabelsPanel.lines[0] = SetCaption(&crewLabels[0], 4, 3, 3, "NAME");
    crewLabelsPanel.lines[1] = SetCaption(&crewLabels[1], 4, 11, 3, "GUNRY");
    crewLabelsPanel.lines[2] = SetCaption(&crewLabels[2], 4, 19, 3, "PILOT");
    crewLabelsPanel.lines[3] = SetCaption(&crewLabels[3], 4, 27, 3, "   ");
    crewLabelsPanel.lines[4] = SetCaption(&crewLabels[4], 4, 33, 3, "WAGE");
    crewLabelsPanel.lines[5] = SetCaption(&crewLabels[5], 4, 41, 3, "MECH");
    crewLabelsPanel.lines[6] = SetCaption(&crewLabels[6], 4, 52, 3, "DONE");

    /* 1090:238A */
    crewMenu.records[0] = TextChoice(1, 4, 120, CAMPAIGN_CONTINUE_COMPANY_MENU,
        crewLabelsPanel.lines[6], 1, 0xFF, 0xFF, 1);
    crewMenu.records[1] = TextChoice(1, 48, 109, CAMPAIGN_CALLBACK_ASSIGN_PILOT_SLOT_ZERO, NULL, 0xFF, 0, 0, 2);
    crewMenu.records[2] = TextChoice(1, 116, 109, CAMPAIGN_CALLBACK_ASSIGN_PILOT_SLOT_ONE, NULL, 0xFF, 0, 1, 3);
    crewMenu.records[3] = TextChoice(1, 184, 109, CAMPAIGN_CALLBACK_ASSIGN_PILOT_SLOT_TWO, NULL, 0xFF, 0, 2, 4);
    crewMenu.records[4] = TextChoice(1, 252, 109, CAMPAIGN_CALLBACK_ASSIGN_PILOT_SLOT_THREE, NULL, 0xFF, 0, 3, 0xFF);

    /* 1090:8FF6 */
    barMenuPanel = (MwPanelDescriptor){ 160, 130, 140, 16, 4, 4, 8, 4 };
    barMenuPanel.lines[0] = SetCaption(&barMenuLabels[0], 26, 8, 8, "    BAR");
    barMenuPanel.lines[1] = SetCaption(&barMenuLabels[1], 26, 20, 3, "ORDER DRINK");
    barMenuPanel.lines[2] = SetCaption(&barMenuLabels[2], 22, 30, 3, "RECRUIT CREW");
    barMenuPanel.lines[3] = SetCaption(&barMenuLabels[3], 26, 40, 3, "   LEAVE");

    /* 1090:904C */
    barMenu.records[0] = TextChoice(1, 186, 150, CAMPAIGN_CONTINUE_ORDER_DRINK,
        barMenuPanel.lines[1], 2, 1, 0xFF, 0xFF);
    barMenu.records[1] = TextChoice(1, 182, 160, CAMPAIGN_CONTINUE_RECRUIT_INTERVIEW,
        barMenuPanel.lines[2], 0, 2, 0xFF, 0xFF);
    barMenu.records[2] = TextChoice(1, 186, 170, CAMPAIGN_CONTINUE_PLANET_HUB,
        barMenuPanel.lines[3], 1, 0, 0xFF, 0xFF);

    /* 1090:9076 */
    recruitInterviewPanel = (MwPanelDescriptor){ 10, 10, 192, 86, 3, 4, 8, 4 };
    recruitInterviewPanel.lines[0] = SetCaption(&recruitInterviewLabels[0], 16, 8, 8,
        "HEARD YOU MIGHT\rBE LOOKING FOR\rA GOOD MECH PILOT.\r\r\r\r\r\r\rYOU INTERESTED?");
    recruitInterviewPanel.lines[1] = SetCaption(&recruitInterviewLabels[1], 84, 90, 3, "YES");
    recruitInterviewPanel.lines[2] = SetCaption(&recruitInterviewLabels[2], 90, 100, 3, "NO");

    /* 1090:90EA */
    recruitInterviewMenu.records[0] = TextChoice(1, 94, 100, CAMPAIGN_CONTINUE_HIRE_RECRUIT,
        recruitInterviewPanel.lines[1], 1, 1, 0xFF, 0xFF);
    recruitInterviewMenu.records[1] = TextChoice(1, 100, 110, CAMPAIGN_CONTINUE_REJECT_RECRUIT,
        recruitInterviewPanel.lines[2], 0, 0, 0xFF, 0xFF);
}

static void InitializeMechComplexUi(void)
{
    mechServiceNextAnimationTick = mechServiceAnimationByteOffset = 0;
    static const uint16_t frames[] = {
        34, 0, 0, 0, 31, 32, 31, 32, 31, 32, 31, 33,
        31, 33, 34, 31, 33, 34, 34, 0, 0, 0, 0xFFFF
    };
    memcpy(mechComplexAnimationFrames, frames, sizeof(frames));
    static const uint16_t pictureX[] = { 26, 17, 18, 24, 22, 20, 12, 23, 19, 18, 47 };
    memcpy(unitDetailPictureXOffsets, pictureX, sizeof(pictureX));
    static const uint16_t pictureY[] = { 6, 5, 15, 7, 6, 11, 5, 8, 27, 6, 10 };
    memcpy(unitDetailPictureYOrigins, pictureY, sizeof(pictureY));
    memcpy(mechNonfunctionalTextBytes, "NONFUNCTIONAL", sizeof(mechNonfunctionalTextBytes));
    memcpy(unassignedMechWarriorText, "NONE      ", sizeof(unassignedMechWarriorText));
    memcpy(ammoBayFullText, "AMMO BAY IS FULL!", sizeof(ammoBayFullText));
    memcpy(ownedListDoneText, "          DONE          ", sizeof(ownedListDoneText));

    /* 1090:25C5 */
    mechComplexPanel = (MwPanelDescriptor){ 90, 124, 140, 14, 5, 4, 8, 4 };
    mechComplexPanel.lines[0] = SetCaption(&mechComplexLabels[0], 22, 8, 8, "MECH COMPLEX");
    mechComplexPanel.lines[1] = SetCaption(&mechComplexLabels[1], 22, 20, 3, "REVIEW MECHS");
    mechComplexPanel.lines[2] = SetCaption(&mechComplexLabels[2], 22, 30, 3, " EXTRA AMMO");
    mechComplexPanel.lines[3] = SetCaption(&mechComplexLabels[3], 26, 40, 3, " BUY MECHS");
    mechComplexPanel.lines[4] = SetCaption(&mechComplexLabels[4], 22, 50, 3, "    DONE");

    /* 1090:2632 */
    mechComplexMenu.records[0] = TextChoice(1, 112, 144, CAMPAIGN_CONTINUE_OWNED_MECH_LIST,
        mechComplexPanel.lines[1], 3, 1, 0xFF, 0xFF);
    mechComplexMenu.records[1] = TextChoice(1, 112, 154, CAMPAIGN_CONTINUE_RESERVE_AMMO_SHOP,
        mechComplexPanel.lines[2], 0, 2, 0xFF, 0xFF);
    mechComplexMenu.records[2] = TextChoice(1, 116, 164, CAMPAIGN_CONTINUE_MARKET_MECH_LIST,
        mechComplexPanel.lines[3], 1, 3, 0xFF, 0xFF);
    mechComplexMenu.records[3] = TextChoice(1, 112, 174, CAMPAIGN_CONTINUE_PLANET_HUB,
        mechComplexPanel.lines[4], 2, 0, 0xFF, 0xFF);

    /* 1090:266A. One visible line until the list is populated. */
    ownedUnitListPanel = (MwPanelDescriptor){ 44, 40, 232, 14, 1, 4, 8, 4 };
    ownedUnitListPanel.lines[0] = SetCaption(&ownedUnitListHeading, 16, 8, 8, "MECHS OF THE BLAZING ACES");
    for (unsigned row = 0; row < 13; ++row)
    {
        ownedUnitListRows[row] = (MwOwnedUnitListRow){
            { 16, 20 + row * 10, 3, ownedUnitListRows[row].caption.text }, .caption.text = "                        " };
        ownedUnitListPanel.lines[row + 1] = &ownedUnitListRows[row].display;
    }

    /* 1090:283B */
    for (unsigned row = 0; row < 13; ++row)
        ownedUnitListMenu.records[row] = TextChoice(1, 60, 60 + row * 10, row ? 0 : CAMPAIGN_CALLBACK_SELECT_OWNED_MECH,
            ownedUnitListPanel.lines[row + 1], row ? row - 1 : 11, row == 12 ? 0 : row + 1, 0xFF, 0xFF);

    /* 1090:2C3F */
    mechStatusPanel = (MwPanelDescriptor){ 6, 4, 164, 142, 6, 0, 8, 4 };
    mechStatusPanel.lines[0] = SetCaption(&mechStatusLabels[0], 8, 8, 3,
        "       MECH STATUS\r\rTYPE:\r\rCONDITION:\r\rREPAIR COST:\r\rWEIGHT:   TONS\r\rSPEED:    KPH\r\rJUMP CAP:    M\r\rAMMO:");
    mechStatusPanel.lines[1] = SetCaption(&mechStatusLabels[1], 52, 146, 3, "REPAIR");
    mechStatusPanel.lines[2] = SetCaption(&mechStatusLabels[2], 52, 154, 3, "REPAIR ALL");
    mechStatusPanel.lines[3] = SetCaption(&mechStatusLabels[3], 52, 162, 3, "RELOAD");
    mechStatusPanel.lines[4] = SetCaption(&mechStatusLabels[4], 52, 170, 3, "SELL");
    mechStatusPanel.lines[5] = SetCaption(&mechStatusLabels[5], 52, 178, 3, "DONE");

    /* 1090:2D53 */
    mechServiceMenu.records[0] = TextChoice(1, 58, 150, CAMPAIGN_CONTINUE_COMPONENT_REPAIR_MENU,
        mechStatusPanel.lines[1], 4, 1, 0xFF, 0xFF);
    mechServiceMenu.records[1] = TextChoice(1, 58, 158, CAMPAIGN_CALLBACK_REPAIR_ALL_COMPONENTS,
        mechStatusPanel.lines[2], 0, 2, 0xFF, 0xFF);
    mechServiceMenu.records[2] = TextChoice(1, 58, 166, CAMPAIGN_CONTINUE_QUOTE_MECH_REARM,
        mechStatusPanel.lines[3], 1, 3, 0xFF, 0xFF);
    mechServiceMenu.records[3] = TextChoice(1, 58, 174, CAMPAIGN_CALLBACK_BEGIN_MECH_SALE,
        mechStatusPanel.lines[4], 2, 4, 0xFF, 0xFF);
    mechServiceMenu.records[4] = TextChoice(1, 58, 182, CAMPAIGN_CONTINUE_OWNED_MECH_LIST,
        mechStatusPanel.lines[5], 3, 0, 0xFF, 0xFF);

    /* 1090:2D06 */
    dropShipStatusPanel = (MwPanelDescriptor){ 6, 4, 164, 162, 3, 0, 8, 4 };
    dropShipStatusPanel.lines[0] = SetCaption(&dropShipStatusLabels[0], 8, 8, 3,
        "    STATUS\r\rTYPE:\r\rCONDITION:");
    dropShipStatusPanel.lines[1] = SetCaption(&dropShipStatusLabels[1], 52, 146, 3, "SELL");
    dropShipStatusPanel.lines[2] = SetCaption(&dropShipStatusLabels[2], 52, 162, 3, "DONE");

    /* 1090:2D99 */
    dropShipServiceMenu.records[0] = TextChoice(1, 58, 150, CAMPAIGN_CALLBACK_BEGIN_MECH_SALE,
        dropShipStatusPanel.lines[1], 1, 1, 0xFF, 0xFF);
    dropShipServiceMenu.records[1] = TextChoice(1, 58, 166, CAMPAIGN_CONTINUE_OWNED_MECH_LIST,
        dropShipStatusPanel.lines[2], 0, 0, 0xFF, 0xFF);

    /* 1090:3075 */
    saleConfirmationPanel = (MwPanelDescriptor){ 10, 114, 192, 46, 3, 4, 8, 4 };
    saleConfirmationPanel.lines[0] = SetCaption(&saleConfirmationLabels[0], 16, 8, 3,
        "I AM PREPARED TO\rOFFER YOU THE SUM OF\r           C-BILLS\rFOR YOUR MECH.");
    saleConfirmationPanel.lines[1] = SetCaption(&saleConfirmationLabels[1], 72, 50, 3, "ACCEPT");
    saleConfirmationPanel.lines[2] = SetCaption(&saleConfirmationLabels[2], 72, 60, 3, "REJECT");

    /* 1090:30F0 */
    saleConfirmationMenu.records[0] = TextChoice(1, 82, 164, CAMPAIGN_CONTINUE_MECH_SALE,
        saleConfirmationPanel.lines[1], 1, 1, 0xFF, 0xFF);
    saleConfirmationMenu.records[1] = TextChoice(1, 82, 174, CAMPAIGN_CONTINUE_CANCEL_MECH_SALE,
        saleConfirmationPanel.lines[2], 0, 0, 0xFF, 0xFF);

    /* 1090:3110 */
    rearmConfirmationPanel = (MwPanelDescriptor){ 16, 142, 162, 46, 3, 4, 0, 4 };
    rearmConfirmationPanel.lines[0] = SetCaption(&rearmConfirmationLabels[0], 12, 8, 3, "RELOAD COST: \r\rWEALTH: ");
    rearmConfirmationPanel.lines[1] = SetCaption(&rearmConfirmationLabels[1], 63, 30, 3, "RELOAD");
    rearmConfirmationPanel.lines[2] = SetCaption(&rearmConfirmationLabels[2], 63, 36, 3, "CANCEL");

    /* 1090:316D */
    rearmConfirmationMenu.records[0] = TextChoice(1, 79, 172, CAMPAIGN_CONTINUE_REARM_MECH,
        rearmConfirmationPanel.lines[1], 1, 1, 0xFF, 0xFF);
    rearmConfirmationMenu.records[1] = TextChoice(1, 79, 178, CAMPAIGN_CONTINUE_CANCEL_MECH_REARM,
        rearmConfirmationPanel.lines[2], 0, 0, 0xFF, 0xFF);
}

/* 3214 and 44F1 start with identical rows in separate writable storage.
 * Their headings, completion rows and menu links differ. */
static void InitializeConditionRows(MwPanelDescriptor *panel, MwComponentConditionTextRow *systems,
    MwBodyConditionText *body, MwComponentConditionTextRow *weapons)
{
    static const char labels[][26] = {
        "ENGINE:                  ", "GYROS:                   ",
        "SENSORS:                 ", "LIFE SUPPORT:            ",
        "HEAT SINK   :   OF       ", "LA ACTUATOR:             ",
        "RA ACTUATOR:             ", "LL ACTUATOR:             ",
        "RL ACTUATOR:             ", "JUMP JETS:     OF        "
    };
    for (unsigned i = 0; i < 10; ++i)
    {
        systems[i].display = (MwPanelText){ 12, 18 + 6 * i, 3, systems[i].caption.text };
        memcpy(systems[i].caption.text, labels[i], sizeof(labels[i]));
        panel->lines[1 + i] = &systems[i].display;
    }
    *body = (MwBodyConditionText){
        { 12, 78, 3, body->caption.text }, .caption.text = "ARMOR:           %" };
    panel->lines[11] = &body->display;
    for (unsigned i = 0; i < CAMPAIGN_WEAPON_SLOTS; ++i)
    {
        weapons[i] = (MwComponentConditionTextRow){
            { 12, 96 + 6 * i, 3, weapons[i].caption.text }, .caption.text = "                         " };
        panel->lines[13 + i] = &weapons[i].display;
    }
}

static void InitializeRepairsUi(void)
{
    mechDiagramUnitKind = 0;
    componentRepairDamage = NULL;
    mechDiagramBodyDamage = NULL;
    mechDiagramRectangle = NULL;
    static const uint16_t titlePadding[] = { 3, 4, 3, 0, 1, 2, 2, 2, 2, 0, 2 };
    memcpy(repairTitleLeadingSpacesByKind, titlePadding, sizeof(titlePadding));
    static const uint16_t damageColours[] = { 3, 13, 9, 1 };
    memcpy(bodyDamageTierFillColours, damageColours, sizeof(damageColours));
    memcpy(repairNoJumpJetsTextBytes, "NONE", sizeof(repairNoJumpJetsTextBytes));
    memcpy(repairJumpJetCountTemplateBytes, "   OF   ", sizeof(repairJumpJetCountTemplateBytes));
    memcpy(cannotAffordRepairText,
        "YOU DON'T HAVE ENOUGH MONEY\rTO REPAIR ALL THIS DAMAGE!", sizeof(cannotAffordRepairText));
    memcpy(noRepairWorkText, "THIS MECH IS NOT DAMAGED.", sizeof(noRepairWorkText));
    memcpy(repairCompleteText, "ALL SYSTEMS ARE NOW FUNCTIONAL.", sizeof(repairCompleteText));
    memcpy(repairIncompleteText, "NOT ALL PARTS WERE AVAILABLE.", sizeof(repairIncompleteText));
    memcpy(repairFailedText, "HAVE TO WAIT FOR PARTS", sizeof(repairFailedText));

    /* 36AE points to FF-terminated lists, including the final DONE line. */
    static const char labels[][CAMPAIGN_WEAPON_SLOTS + 1][0x0F] = {
        { "M LAS  CT     ", "MG     RA     ", "MG     LA     ", "DONE     " },
        { "M LAS  RA     ", "SRM2   LT     ", "DONE     " },
        { "SRM4   CT     ", "M LAS  RA     ", "M LAS  RA     ", "M LAS  LA     ",
          "M LAS  LA     ", "DONE     " },
        { "L LAS  RA     ", "M LAS  RA     ", "M LAS  LA     ", "MG     LA     ",
          "MG     RA     ", "DONE     " },
        { "AC/5   LT     ", "LRM5   RT     ", "SRM2   HD     ", "M LAS  RA     ",
          "DONE     " },
        { "AC/5   RA     ", "SRM6   LT     ", "M LAS  HD     ", "DONE     " },
        { "L LAS  RA     ", "L LAS  LA     ", "AC/5   RA     ", "AC/5   LA     ",
          "M LAS  RT     ", "M LAS  LT     ", "DONE     " },
        { "PPC    RA     ", "PPC    LA     ", "SRM6   RT     ", "M LAS  RT     ",
          "M LAS  LT     ", "S LAS  RT     ", "S LAS  LT     ", "MG     RT     ",
          "MG     LT     ", "DONE     " },
        { "PPC    RA     ", "PPC    LA     ", "M LAS  RA     ", "M LAS  LA     ",
          "AC/5   RT     ", "DONE     " },
        { "PPC    RA     ", "M LAS  RT     ", "M LAS  RT     ", "M LAS  RT     ",
          "MG     LA     ", "MG     LA     ", "SRM6   LT     ", "M LAS  LT     ",
          "M LAS  LT     ", "M LAS  LT     ", "DONE" },
    };
    memcpy(repairWeaponLabelStorage, labels, sizeof(labels));
    for (unsigned kind = 0; kind < CAMPAIGN_MECH_KIND_COUNT; ++kind)
    {
        unsigned row = 0;
        while (row <= CAMPAIGN_WEAPON_SLOTS && labels[kind][row][0])
        {
            repairWeaponLabels[kind][row] = repairWeaponLabelStorage[kind][row];
            ++row;
        }
        repairWeaponLabels[kind][row] = NULL;
    }

    /* 3CDA. The Wasp and Wolverine have null diagram entries. Each layout
     * begins with the background rectangle, followed by nine body regions. */
    static const MwMechBodyDiagramLayout layouts[] = {
        { { 191, 12, 111, 176 }, { /* LOCUST */
            { 211, 22, 17, 37 }, { 267, 21, 17, 37 }, { 207, 59, 31, 129 },
            { 257, 76, 28, 109 }, { 228, 29, 41, 31 }, { 228, 29, 41, 31 },
            { 228, 29, 41, 31 }, { 267, 21, 17, 37 }, { 211, 22, 17, 37 },
        } },
        { { 185, 17, 121, 162 }, { /* JENNER */
            { 185, 32, 14, 24 }, { 293, 32, 13, 23 }, { 203, 29, 17, 148 },
            { 271, 30, 17, 146 }, { 221, 38, 49, 51 }, { 220, 17, 51, 22 },
            { 220, 17, 51, 22 }, { 220, 17, 26, 20 }, { 246, 17, 26, 20 },
        } },
        { { 192, 9, 110, 179 }, { /* PHOENIX_HAWK */
            { 192, 41, 19, 76 }, { 282, 41, 20, 77 }, { 216, 93, 16, 97 },
            { 260, 91, 22, 97 }, { 225, 9, 44, 32 }, { 213, 41, 68, 50 },
            { 213, 41, 68, 50 }, { 213, 41, 34, 52 }, { 246, 41, 35, 52 },
        } },
        { { 189, 7, 115, 180 }, { /* SHADOW_HAWK */
            { 189, 32, 20, 85 }, { 285, 32, 19, 86 }, { 212, 107, 29, 80 },
            { 254, 107, 26, 79 }, { 219, 8, 53, 30 }, { 237, 39, 18, 69 },
            { 237, 39, 18, 69 }, { 210, 39, 25, 61 }, { 257, 39, 24, 61 },
        } },
        { { 180, 8, 129, 182 }, { /* RIFLEMAN */
            { 181, 25, 23, 120 }, { 288, 25, 21, 119 }, { 205, 99, 31, 91 },
            { 255, 101, 33, 89 }, { 228, 11, 35, 24 }, { 211, 48, 67, 27 },
            { 211, 48, 67, 27 }, { 206, 17, 28, 61 }, { 259, 18, 24, 58 },
        } },
        { { 190, 10, 110, 173 }, { /* WARHAMMER */
            { 193, 35, 16, 62 }, { 284, 37, 17, 58 }, { 203, 98, 34, 85 },
            { 255, 98, 35, 85 }, { 230, 24, 31, 28 }, { 212, 55, 68, 39 },
            { 212, 55, 68, 39 }, { 211, 33, 20, 60 }, { 264, 34, 17, 59 },
        } },
        { { 186, 29, 117, 157 }, { /* MARAUDER */
            { 186, 82, 23, 51 }, { 280, 82, 25, 53 }, { 210, 86, 24, 88 },
            { 255, 87, 31, 84 }, { 209, 29, 70, 51 }, { 209, 29, 70, 51 },
            { 209, 29, 70, 51 }, { 210, 33, 25, 53 }, { 255, 34, 23, 51 },
        } },
        { { 185, 9, 120, 176 }, { /* BATTLEMASTER */
            { 185, 28, 25, 94 }, { 286, 29, 20, 94 }, { 206, 101, 34, 86 },
            { 254, 101, 32, 85 }, { 231, 8, 28, 38 }, { 215, 48, 63, 28 },
            { 215, 48, 63, 28 }, { 209, 48, 30, 53 }, { 254, 48, 30, 54 },
        } },
    };
    memcpy(mechBodyDiagramLayouts, layouts, sizeof(layouts));
    MwMechBodyDiagramLayout *const byKind[] = {
        &mechBodyDiagramLayouts[0], NULL, &mechBodyDiagramLayouts[1], &mechBodyDiagramLayouts[2], &mechBodyDiagramLayouts[3],
        NULL, &mechBodyDiagramLayouts[4], &mechBodyDiagramLayouts[5], &mechBodyDiagramLayouts[6], &mechBodyDiagramLayouts[7]
    };
    memcpy(mechBodyDiagramLayoutsByKind, byKind, sizeof(byKind));

    /* 1090:3214. One visible line until the list is populated. */
    componentRepairPanel = (MwPanelDescriptor){ 0, 0, 160, 0, 1, 0, 0, 4 };
    componentRepairPanel.lines[0] = SetCaption(&repairTitle, 52, 8, 8, "                        ");
    InitializeConditionRows(&componentRepairPanel, repairSystemConditionRows,
        &repairBodyCondition, repairWeaponConditionRows);
    componentRepairPanel.lines[12] = SetCaption(&repairFooter, 12, 87, 3,
        "WPN    LOC    CONDITION\r\r\r\r\r\r\r\r\r\r\r\r\r\rCOST OF REPAIR:\r\rWEALTH:");
    repairWeaponConditionRows[10] = (MwComponentConditionTextRow){
        { 12, 156, 3, repairWeaponConditionRows[10].caption.text }, .caption.text = "                         " };
    componentRepairPanel.lines[23] = &repairWeaponConditionRows[10].display;

    /* 1090:3558 */
    /* The cursor skips the weapon heading. The last link really is 22,
     * one past the end, before the live repair list is configured. */
    for (unsigned i = 0; i < REPAIR_UI_RECORD_COUNT; ++i)
    {
        MwPanelText *line = componentRepairPanel.lines[i < 11 ? i + 1 : i + 2];
        componentRepairMenu.records[i] = TextChoice(1, line->x, line->y,
            i == REPAIR_UI_RECORD_COUNT - 1 ? 0 : CAMPAIGN_CALLBACK_REPAIR_MECH_COMPONENT,
            line, i ? i - 1 : 0xFF, i + 1, 0xFF, 0xFF);
    }
}

static void InitializeMarketUi(void)
{
    memcpy(noMarketMechsText,
        "SORRY, NO MECHS FOR SALE!\rTRY BACK NEXT WEEK.", sizeof(noMarketMechsText));
    memcpy(dealerPurchaseLimitText,
        "WE DON'T NEED ANY MORE MECHS\rAT THIS TIME, THANKS.", sizeof(dealerPurchaseLimitText));
    memcpy(purchaseInsufficientFundsText, "YOU CAN'T AFFORD THIS!", sizeof(purchaseInsufficientFundsText));
    memcpy(ownedMechCapacityText,
        "THE LAW ALLOWS A CITIZEN TO\rOWN NO MORE THEN 12 MECHS!", sizeof(ownedMechCapacityText));
    memcpy(marketListDoneText, "    DONE    ", sizeof(marketListDoneText));

    /* 1090:28F1. One visible line until the list is populated. */
    marketUnitListPanel = (MwPanelDescriptor){ 88, 40, 144, 14, 1, 4, 8, 4 };
    marketUnitListPanel.lines[0] = SetCaption(&marketListHeading, 16, 8, 8, "MECHS FOR SALE");
    for (unsigned row = 0; row < 13; ++row)
    {
        marketUnitListRows[row] = (MwMarketUnitListRow){
            { 24, 20 + row * 10, 3, marketUnitListRows[row].text }, .text = "            " };
        marketUnitListPanel.lines[row + 1] = &marketUnitListRows[row].display;
    }

    /* 1090:2A1B */
    for (unsigned row = 0; row < 13; ++row)
        marketUnitListMenu.records[row] = TextChoice(1, 112, 60 + row * 10, row ? 0 : CAMPAIGN_CALLBACK_SELECT_MARKET_MECH,
            marketUnitListPanel.lines[row + 1], row ? row - 1 : 11, row == 12 ? 0 : row + 1, 0xFF, 0xFF);

    /* 1090:437E */
    marketMechStatusPanel = (MwPanelDescriptor){ 6, 4, 164, 152, 4, 0, 8, 4 };
    marketMechStatusPanel.lines[0] = SetCaption(&marketMechStatusLabels[0], 8, 8, 3,
        "     MECH STATUS\r\rTYPE:\r\rCONDITION:\r\rREPAIR COST:\r\rWEIGHT:   TONS\r\rSPEED:    KPH\r\rJUMP CAP:    M\r\rAMMO:\r\r\r\r\r\rPRICE:\r\rWEALTH:");
    marketMechStatusPanel.lines[1] = SetCaption(&marketMechStatusLabels[1], 46, 166, 3, "BUY");
    marketMechStatusPanel.lines[2] = SetCaption(&marketMechStatusLabels[2], 46, 174, 3, "DAMAGE LEVELS");
    marketMechStatusPanel.lines[3] = SetCaption(&marketMechStatusLabels[3], 46, 182, 3, "DONE");

    /* 1090:44A9 */
    marketMechMenu.records[0] = TextChoice(1, 52, 170, CAMPAIGN_CONTINUE_PURCHASE_MECH,
        marketMechStatusPanel.lines[1], 2, 1, 0xFF, 0xFF);
    marketMechMenu.records[1] = TextChoice(1, 52, 178, CAMPAIGN_CALLBACK_INSPECT_MARKET_COMPONENTS,
        marketMechStatusPanel.lines[2], 0, 2, 0xFF, 0xFF);
    marketMechMenu.records[2] = TextChoice(1, 52, 186, CAMPAIGN_CONTINUE_MECH_PURCHASE_FINISHED,
        marketMechStatusPanel.lines[3], 1, 0, 0xFF, 0xFF);

    /* 1090:443E */
    marketDropShipStatusPanel = (MwPanelDescriptor){ 6, 4, 164, 162, 3, 0, 8, 4 };
    marketDropShipStatusPanel.lines[0] = SetCaption(&marketDropShipStatusLabels[0], 8, 8, 3,
        "    STATUS\r\rTYPE:\r\rCONDITION:\r\r\r\r\r\r\r\r\r\r\r\r\r\r\r\rPRICE:\r\rWEALTH:");
    marketDropShipStatusPanel.lines[1] = SetCaption(&marketDropShipStatusLabels[1], 46, 166, 3, "BUY");
    marketDropShipStatusPanel.lines[2] = SetCaption(&marketDropShipStatusLabels[2], 46, 174, 3, "DONE");

    /* 1090:44D3 */
    marketDropShipMenu.records[0] = TextChoice(1, 52, 170, CAMPAIGN_CONTINUE_PURCHASE_MECH,
        marketDropShipStatusPanel.lines[1], 1, 1, 0xFF, 0xFF);
    marketDropShipMenu.records[1] = TextChoice(1, 52, 178, CAMPAIGN_CONTINUE_MECH_PURCHASE_FINISHED,
        marketDropShipStatusPanel.lines[2], 0, 0, 0xFF, 0xFF);

    /* 1090:44F1. One visible line until the list is populated. */
    marketComponentPanel = (MwPanelDescriptor){ 0, 0, 164, 0, 1, 0, 0, 4 };
    marketComponentPanel.lines[0] = SetCaption(&marketComponentTitle, 52, 8, 8, "                        ");
    InitializeConditionRows(&marketComponentPanel, marketSystemConditionRows,
        &marketBodyCondition, marketWeaponConditionRows);
    marketComponentPanel.lines[12] = SetCaption(&marketWeaponHeading, 12, 87, 3, "WPN    LOC    CONDITION");
    marketComponentPanel.lines[23] = SetCaption(&marketComponentDone, 12, 156, 3, "                         ");

    /* 1090:480F */
    marketComponentMenu.records[0] = TextChoice(1, 12, 18, 0, marketComponentPanel.lines[1], 0xFF, 0xFF, 0xFF, 0xFF);
}

static void InitializeReserveAmmoUi(void)
{
    memset(reserveAmmoMechColours, 0, sizeof(reserveAmmoMechColours));
    memcpy(reserveAmmoBuyLabel, " BUY", sizeof(reserveAmmoBuyLabel));
    memcpy(reserveAmmoSellLabel, "SELL", sizeof(reserveAmmoSellLabel));

    /* 1090:3FC3 */
    reserveAmmoCompatibilityPanels[0] = (MwPanelDescriptor){ 0, 0, 100, 60, 1, 1, 0, 4 };
    reserveAmmoCompatibilityPanels[0].lines[0] = SetCaption(&reserveAmmoCompatibilityHeadings[0], 14, 12, 3, " AC 5-PKS:");

    /* 1090:4010 */
    reserveAmmoCompatibilityPanels[1] = (MwPanelDescriptor){ 0, 0, 100, 48, 1, 1, 0, 4 };
    reserveAmmoCompatibilityPanels[1].lines[0] = SetCaption(&reserveAmmoCompatibilityHeadings[1], 14, 12, 3, "LRM 5-PKS:");

    /* 1090:4041 */
    reserveAmmoCompatibilityPanels[2] = (MwPanelDescriptor){ 0, 0, 100, 48, 1, 1, 0, 4 };
    reserveAmmoCompatibilityPanels[2].lines[0] = SetCaption(&reserveAmmoCompatibilityHeadings[2], 14, 12, 3, "SRM 2-PKS:");

    /* 1090:4077 */
    reserveAmmoCompatibilityPanels[3] = (MwPanelDescriptor){ 0, 0, 100, 48, 1, 1, 0, 4 };
    reserveAmmoCompatibilityPanels[3].lines[0] = SetCaption(&reserveAmmoCompatibilityHeadings[3], 14, 12, 3, "SRM 4-PKS:");

    /* 1090:40A3 */
    reserveAmmoCompatibilityPanels[4] = (MwPanelDescriptor){ 0, 0, 100, 48, 1, 1, 0, 4 };
    reserveAmmoCompatibilityPanels[4].lines[0] = SetCaption(&reserveAmmoCompatibilityHeadings[4], 14, 12, 3, "SRM 6-PKS:");

    /* 1090:40E9 */
    reserveAmmoCompatibilityPanels[5] = (MwPanelDescriptor){ 0, 0, 100, 60, 1, 1, 0, 4 };
    reserveAmmoCompatibilityPanels[5].lines[0] = SetCaption(&reserveAmmoCompatibilityHeadings[5], 14, 12, 3, "MACH GUN:");

    /* 1090:4144 */
    reserveAmmoShopPanel = (MwPanelDescriptor){ 50, 100, 220, 68, 14, 1, 0, 4 };
    reserveAmmoShopPanel.lines[0] = SetCaption(&reserveAmmoShopHeading, 21, 6, 8,
        "            BUY AMMO\r\rAMMO TYPE     COST     IN HOLD\r\r\r\r\r\r\r\r\r\r\r        WEALTH:");
    reserveAmmoShopPanel.lines[1] = SetCaption(&reserveAmmoFamilyLabels[0], 21, 30, 3, "AC 5-PKS");
    reserveAmmoShopPanel.lines[2] = SetCaption(&reserveAmmoFamilyLabels[1], 21, 36, 3, "LRM 5-PKS");
    reserveAmmoShopPanel.lines[3] = SetCaption(&reserveAmmoFamilyLabels[2], 21, 42, 3, "SRM 2-PKS");
    reserveAmmoShopPanel.lines[4] = SetCaption(&reserveAmmoFamilyLabels[3], 21, 48, 3, "SRM 4-PKS");
    reserveAmmoShopPanel.lines[5] = SetCaption(&reserveAmmoFamilyLabels[4], 21, 54, 3, "SRM 6-PKS");
    reserveAmmoShopPanel.lines[6] = SetCaption(&reserveAmmoFamilyLabels[5], 21, 60, 3, "MACH GUN");
    for (unsigned i = 0; i < CAMPAIGN_AMMO_FAMILY_COUNT; ++i)
    {
        reserveAmmoQuantityRows[i] = (MwReserveAmmoQuantityRow){
            { 165, 30 + 6 * i, 3, reserveAmmoQuantityRows[i].text }, .text = "     " };
        reserveAmmoShopPanel.lines[7 + i] = &reserveAmmoQuantityRows[i].display;
    }
    reserveAmmoShopPanel.lines[13] = SetCaption(&reserveAmmoDoneLabel, 101, 72, 3, "DONE");

    /* 1090:4268 */
    reserveAmmoShopMenu.records[0] = TextChoice(1, 71, 130, CAMPAIGN_CALLBACK_BUY_RESERVE_AMMO,
        reserveAmmoShopPanel.lines[1], 12, 1, 0xFF, 6);
    reserveAmmoShopMenu.records[1] = TextChoice(1, 71, 136, CAMPAIGN_CALLBACK_BUY_RESERVE_AMMO,
        reserveAmmoShopPanel.lines[2], 0, 2, 0xFF, 7);
    reserveAmmoShopMenu.records[2] = TextChoice(1, 71, 142, CAMPAIGN_CALLBACK_BUY_RESERVE_AMMO,
        reserveAmmoShopPanel.lines[3], 1, 3, 0xFF, 8);
    reserveAmmoShopMenu.records[3] = TextChoice(1, 71, 148, CAMPAIGN_CALLBACK_BUY_RESERVE_AMMO,
        reserveAmmoShopPanel.lines[4], 2, 4, 0xFF, 9);
    reserveAmmoShopMenu.records[4] = TextChoice(1, 71, 154, CAMPAIGN_CALLBACK_BUY_RESERVE_AMMO,
        reserveAmmoShopPanel.lines[5], 3, 5, 0xFF, 10);
    reserveAmmoShopMenu.records[5] = TextChoice(1, 71, 160, CAMPAIGN_CALLBACK_BUY_RESERVE_AMMO,
        reserveAmmoShopPanel.lines[6], 4, 12, 0xFF, 11);
    reserveAmmoShopMenu.records[6] = TextChoice(1, 215, 130, CAMPAIGN_CONTINUE_SELL_RESERVE_AMMO,
        reserveAmmoShopPanel.lines[7], 12, 7, 0, 0xFF);
    reserveAmmoShopMenu.records[7] = TextChoice(1, 215, 136, CAMPAIGN_CONTINUE_SELL_RESERVE_AMMO,
        reserveAmmoShopPanel.lines[8], 6, 8, 1, 0xFF);
    reserveAmmoShopMenu.records[8] = TextChoice(1, 215, 142, CAMPAIGN_CONTINUE_SELL_RESERVE_AMMO,
        reserveAmmoShopPanel.lines[9], 7, 9, 2, 0xFF);
    reserveAmmoShopMenu.records[9] = TextChoice(1, 215, 148, CAMPAIGN_CONTINUE_SELL_RESERVE_AMMO,
        reserveAmmoShopPanel.lines[10], 8, 10, 3, 0xFF);
    reserveAmmoShopMenu.records[10] = TextChoice(1, 215, 154, CAMPAIGN_CONTINUE_SELL_RESERVE_AMMO,
        reserveAmmoShopPanel.lines[11], 9, 11, 4, 0xFF);
    reserveAmmoShopMenu.records[11] = TextChoice(1, 215, 160, CAMPAIGN_CONTINUE_SELL_RESERVE_AMMO,
        reserveAmmoShopPanel.lines[12], 10, 12, 5, 0xFF);
    reserveAmmoShopMenu.records[12] = TextChoice(1, 151, 172, CAMPAIGN_CONTINUE_MECH_COMPLEX,
        reserveAmmoShopPanel.lines[13], 5, 6, 0xFF, 0xFF);
}

static void InitializeContractsUi(void)
{
    memcpy(submitContractCaption, "SUBMIT", sizeof(submitContractCaption));
    memcpy(acceptContractCaption, "ACCEPT", sizeof(acceptContractCaption));
    memcpy(contractNarrative,
        "\r       MERCENARY CONTRACT\r\r THIS AGREEMENT BETWEEN\rHOUSE         AND "
        "BLAZING ACES\rOUTLINES THE CONTRACT FOR\r\rON THE         PLANET OF\r\rTHE "
        "ESTIMATED ENEMY FORCE\rIS    HEAVY,    MEDIUM AND\r   LIGHT MECHS.\r\r        "
        "WILL PAY      K C-BILLS\rAND     % OF ALL CONFISCATED\rEQUIPMENT WITH     % "
        "PAYABLE\rIMMEDIATELY.\r\rDATED", sizeof(contractNarrative));
    memcpy(noContractsText, "\r\rNO CONTRACTS ARE AVAILABLE\rAT THIS TIME.", sizeof(noContractsText));
    memcpy(negotiationTerminatedText,
        "\r\rYOUR OFFER IS UNACCEPTABLE!\rALL NEGOTIOATIONS ARE HEREBY\rTERMINATED.", sizeof(negotiationTerminatedText));
    memcpy(contractAcceptedText, "YOUR CONTRACT IS ACCEPTED.", sizeof(contractAcceptedText));
    memcpy(houseContractRefusalText,
        "\r\rBECAUSE OF YOUR MANY ACTIONS\rAGAINST OUR HOLDINGS WE HAVE NO\rDESIRE TO DO "
        "BUSINESS WITH YOU.", sizeof(houseContractRefusalText));
    memcpy(commanderNeedsMechText,
        "GOING INTO BATTLE WITHOUT A MECH\rIS A SURE WAY TO DIE.", sizeof(commanderNeedsMechText));
    memcpy(assignedMechUnreadyText,
        "IT'S DIFFICULT TO WIN A BATTLE\rWITH A NONFUNCTIONAL MECH.", sizeof(assignedMechUnreadyText));
    memcpy(contractCancelledText,
        "YOUR CONTRACT HAS BEEN CANCELED.\rCOME BACK WHEN YOU'RE SERIOUS\rABOUT FIGHTING.", sizeof(contractCancelledText));

    /* 1090:4822 */
    contractOfficePanel = (MwPanelDescriptor){ 90, 150, 140, 16, 2, 1, 8, 4 };
    contractOfficePanel.lines[0] = SetCaption(&contractOfficeLabels[0], 10, 10, 3, "REQUEST MISSION");
    contractOfficePanel.lines[1] = SetCaption(&contractOfficeLabels[1], 10, 20, 3, "     LEAVE");

    /* 1090:486F */
    contractOfficeMenu.records[0] = TextChoice(1, 100, 160, CAMPAIGN_CONTINUE_REQUEST_MISSION_OFFER,
        contractOfficePanel.lines[0], 1, 1, 0xFF, 0xFF);
    contractOfficeMenu.records[1] = TextChoice(1, 100, 170, CAMPAIGN_CONTINUE_PLANET_HUB,
        contractOfficePanel.lines[1], 0, 0, 0xFF, 0xFF);

    /* 1090:49DE */
    contractActionsPanel = (MwPanelDescriptor){ 0, 185, 140, 0, 3, 0, 0, 1 };
    contractActionsPanel.lines[0] = SetCaption(&contractActionLabels[0], 55, 0, 3, "ACCEPT");
    contractActionsPanel.lines[1] = SetCaption(&contractActionLabels[1], 143, 0, 3, "NEXT");
    contractActionsPanel.lines[2] = SetCaption(&contractActionLabels[2], 217, 0, 3, "LEAVE");

    /* 1090:4A15 */
    contractActionsMenu.records[0] = TextChoice(1, 55, 185, CAMPAIGN_CONTINUE_NEGOTIATE_CONTRACT,
        contractActionsPanel.lines[0], 5, 3, 5, 1);
    contractActionsMenu.records[1] = TextChoice(1, 143, 185, CAMPAIGN_CONTINUE_NEXT_MISSION_OFFER,
        contractActionsPanel.lines[1], 5, 3, 0, 2);
    contractActionsMenu.records[2] = TextChoice(1, 217, 185, CAMPAIGN_CONTINUE_CONTRACT_OFFICE,
        contractActionsPanel.lines[2], 5, 3, 1, 3);
    contractActionsMenu.records[3] = (MwUiRecord){ 1, 0, 148, 130, CAMPAIGN_CONTINUE_REQUEST_PAYMENT, 2, NULL, NULL, 0, 4, 2, 4 };
    contractActionsMenu.records[4] = (MwUiRecord){ 1, 0, 44, 138, CAMPAIGN_CONTINUE_REQUEST_SALVAGE, 2, NULL, NULL, 3, 5, 3, 5 };
    contractActionsMenu.records[5] = (MwUiRecord){ 1, 0, 132, 146, CAMPAIGN_CONTINUE_REQUEST_ADVANCE, 2, NULL, NULL, 4, 0, 4, 0 };
}

static void InitializeTravelUi(void)
{
    hiredTransportReverseTerminator = 0xFFFF;
    static const uint16_t transport[] = {
        4, 5, 6, 4, 5, 6, 4, 5, 6, 4, 5, 6,
        4, 5, 6, 4, 5, 6, 3, 2, 3, 2, 3, 2,
        1, 2, 1, 2, 1, 1, 1, 1, 1, 0xFFFF
    };
    memcpy(hiredTransportFrames, transport, sizeof(transport));
    static const uint16_t dropShip[] = {
        23, 24, 25, 24, 23, 24, 25, 24, 23, 24, 25, 24,
        23, 24, 25, 24, 23, 25, 23, 24, 23, 0xFFFF
    };
    memcpy(dropShipTravelFrames, dropShip, sizeof(dropShip));
    static const char houseNames[][0x10] = { " HOUSE KURITA", "HOUSE STEINER", " HOUSE MARIK ", "  HOUSE LIAO ", " HOUSE DAVION" };
    memcpy(travelHouseSearchNames, houseNames, sizeof(houseNames));
    static const char landscapes[][9] = { "DESERT", "TROPICAL", "ICE" };
    memcpy(travelLandscapeLabels, landscapes, sizeof(landscapes));
    memcpy(travelPopulationSuffix, ",000,000", sizeof(travelPopulationSuffix));
    memcpy(travelInsufficientFundsText, "YOU DON'T HAVE ENOUGH\rMONEY TO GO THERE!", sizeof(travelInsufficientFundsText));

    /* 1090:5C35 */
    travelDestinationHeaderPanel = (MwPanelDescriptor){ 9, 7, 280, 0, 2, 0, 0, 3 };
    /* 5FEF writes 5C4E, also used by the first map choice. */
    memcpy(travelDestinationName, "                  ", sizeof("                  "));
    travelDestinationHeaderLabels[0].display = (MwPanelText){ 1, 1, 2, travelDestinationName };
    travelDestinationHeaderPanel.lines[0] = &travelDestinationHeaderLabels[0].display;
    travelDestinationHeaderPanel.lines[1] = SetCaption(&travelDestinationHeaderLabels[1], 197, 1, 2, "POP:");

    /* 1090:5BF9 */
    travelCostPanel = (MwPanelDescriptor){ 258, 147, 52, 0, 1, 0, 0, 1 };
    travelCostPanel.lines[0] = SetCaption(&travelCostLabel, 0, 0, 2, "TRAVEL");

    /* 1090:5C75 */
    travelBrowsePanel = (MwPanelDescriptor){ 254, 166, 82, 0, 1, 0, 0, 1 };
    travelBrowsePanel.lines[0] = SetCaption(&travelBrowseLabel, 0, 0, 2, "PLANETS");

    /* 1090:5C17 */
    travelConfirmPanel = (MwPanelDescriptor){ 258, 185, 52, 0, 1, 0, 0, 1 };
    travelConfirmPanel.lines[0] = SetCaption(&travelConfirmLabel, 0, 0, 2, "CANCEL");

    /* 1090:5B8C */
    travelMapMenu.records[0] = TextChoice(1, 10, 8, CAMPAIGN_CONTINUE_SEARCH_PLANET,
        travelDestinationHeaderPanel.lines[0], 3, 1, 4, 0xFF);
    travelMapMenu.records[1] = TextChoice(1, 258, 147, CAMPAIGN_CONTINUE_CONFIRM_TRAVEL,
        travelCostPanel.lines[0], 0, 2, 4, 0xFF);
    travelMapMenu.records[2] = TextChoice(1, 254, 166, CAMPAIGN_CONTINUE_OPEN_HOUSE_BROWSER,
        travelBrowsePanel.lines[0], 1, 3, 4, 0xFF);
    travelMapMenu.records[3] = TextChoice(1, 258, 185, CAMPAIGN_CONTINUE_PLANET_HUB,
        travelConfirmPanel.lines[0], 2, 0, 4, 0xFF);
    travelMapMenu.records[4] = TextChoice(1, 0, 0, 0, NULL, 0xFF, 0xFF, 0xFF, 0xFF);

    /* 1090:5A0D */
    travelHouseBrowserPanel = (MwPanelDescriptor){ 126, 60, 68, 16, 7, 1, 6, 1 };
    travelHouseBrowserPanel.lines[0] = SetCaption(&travelHouseBrowserLabels[0], 14, 8, 8, "HOUSES");
    travelHouseBrowserPanel.lines[1] = SetCaption(&travelHouseBrowserLabels[1], 14, 18, 3, "KURITA");
    travelHouseBrowserPanel.lines[2] = SetCaption(&travelHouseBrowserLabels[2], 14, 26, 3, "STEINER");
    travelHouseBrowserPanel.lines[3] = SetCaption(&travelHouseBrowserLabels[3], 14, 34, 3, "MARIK");
    travelHouseBrowserPanel.lines[4] = SetCaption(&travelHouseBrowserLabels[4], 14, 42, 3, "LIAO");
    travelHouseBrowserPanel.lines[5] = SetCaption(&travelHouseBrowserLabels[5], 14, 50, 3, "DAVION");
    travelHouseBrowserPanel.lines[6] = SetCaption(&travelHouseBrowserLabels[6], 14, 58, 3, "DONE");

    /* 1090:5A7B */
    travelHouseBrowserMenu.records[0] = TextChoice(1, 140, 78, CAMPAIGN_CONTINUE_HOUSE_PLANET_LIST,
        travelHouseBrowserPanel.lines[1], 5, 1, 0xFF, 0xFF);
    travelHouseBrowserMenu.records[1] = TextChoice(1, 140, 86, CAMPAIGN_CONTINUE_HOUSE_PLANET_LIST,
        travelHouseBrowserPanel.lines[2], 0, 2, 0xFF, 0xFF);
    travelHouseBrowserMenu.records[2] = TextChoice(1, 140, 94, CAMPAIGN_CONTINUE_HOUSE_PLANET_LIST,
        travelHouseBrowserPanel.lines[3], 1, 3, 0xFF, 0xFF);
    travelHouseBrowserMenu.records[3] = TextChoice(1, 140, 102, CAMPAIGN_CONTINUE_HOUSE_PLANET_LIST,
        travelHouseBrowserPanel.lines[4], 2, 4, 0xFF, 0xFF);
    travelHouseBrowserMenu.records[4] = TextChoice(1, 140, 110, CAMPAIGN_CONTINUE_HOUSE_PLANET_LIST,
        travelHouseBrowserPanel.lines[5], 3, 5, 0xFF, 0xFF);
    travelHouseBrowserMenu.records[5] = TextChoice(1, 140, 118, CAMPAIGN_CONTINUE_CLOSE_HOUSE_BROWSER,
        travelHouseBrowserPanel.lines[6], 4, 0, 0xFF, 0xFF);

    /* 1090:54E4 */
    travelHousePlanetPanel = (MwPanelDescriptor){ 50, 30, 220, 103, 32, 1, 0, 1 };
    travelHousePlanetPanel.lines[0] = SetCaption(&travelHouseSearchCaption, 65, 8, 8, "                 ");
    for (unsigned row = 0; row < TRAVEL_PLANET_ROWS_PER_HOUSE; ++row)
        travelHousePlanetPanel.lines[row + 1] = SetCaption(&travelHousePlanetRows[row],
            row < 15 ? 14 : 122, 24 + 8 * (row % 15), 3, "                 ");
    travelHousePlanetPanel.lines[31] = SetCaption(&travelHousePlanetCancelLabel, 95, 152, 3, "CANCEL");

    /* 1090:5809 */
    /* Two columns of fifteen. Both end at Cancel, which goes back to
     * the bottom or top of the left column. */
    for (unsigned row = 0; row < TRAVEL_PLANET_ROWS_PER_HOUSE; ++row)
    {
        bool left = row < 15;
        unsigned line = row % 15;
        travelHousePlanetMenu.records[row] = TextChoice(1, left ? 64 : 172, 54 + 8 * line,
            CAMPAIGN_CONTINUE_SELECT_HOUSE_PLANET,
        travelHousePlanetPanel.lines[row + 1], line ? row - 1 : 30,
            line == 14 ? 30 : row + 1, left ? 0xFF : row - 15, left ? row + 15 : 0xFF);
    }
    travelHousePlanetMenu.records[30] = TextChoice(1, 145, 182, CAMPAIGN_CONTINUE_RETURN_TO_HOUSE_BROWSER,
        travelHousePlanetPanel.lines[31], 14, 0, 0xFF, 0xFF);
}

void MwInitializeCampaignUi(void)
{
    uiMenu = NULL;
    repairQuoteDamage = NULL;
    InitializeIntroUi();
    InitializeSettlementUi();
    InitializeHubUi();
    InitializePersonnelUi();
    InitializeMechComplexUi();
    InitializeRepairsUi();
    InitializeMarketUi();
    InitializeReserveAmmoUi();
    InitializeContractsUi();
    InitializeTravelUi();
    MwInitializeCampaignOptions();
}

bool MwImportCampaignInitialData(const uint8_t *data, size_t byteCount)
{
    if (!data || byteCount < NATIVE_SEGMENT_BYTE_COUNT) return false;
    MwInitializeCampaignStartup();
    MwInitializeCampaignEconomy();
    MwInitializeCampaignUi();

    /* Only the event directories, choice records and scripts still need 1090. */
    campaignEventClass = currentEventId = dispatchedEventCount = 0;
    eventConditionResult = eventCombineWithAnd = 0;
    eventScheduledMonthScratch = eventExpirySubmonthScratch = eventScheduledYearScratch = 0;
    planetArrivalEventsPending = campaignRestartPending = 0;
    eventChoiceCount = eventTextRowCount = 0;
    eventChoiceSavedFontIndex = 0;
    return MwImportCampaignEventData(data, byteCount);
}
