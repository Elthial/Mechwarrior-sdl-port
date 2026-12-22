#include "mechwarrior/campaign_contracts.h"
#include "mechwarrior/campaign_economy.h"
#include "mechwarrior/campaign_handoff.h"
#include "mechwarrior/campaign_market.h"
#include "mechwarrior/campaign_pilots.h"
#include "mechwarrior/campaign_service.h"
#include "mechwarrior/campaign_travel.h"
#include <string.h>

/* 1090:2AED..3074. Purchase and sale prices have separate halves.
 * Planet entry recalculates the transaction table from the base prices. */
static void InitializeMarket(void)
{
    static const uint16_t ammoPrices[] = { 225,1250,540,1080,1800,5, 210,1180,510,1020,1700,4 };
    static const uint16_t freight[] = { 11,62,27,54,90,1 };
    static const uint8_t multipliers[] = { 10,12,13,15 };
    static const uint16_t prices[] = { 1504,2000,3183,4022,4622,4966,5500,6021,6729,8410,60000 };
    static const uint8_t systemCounts[] = { 9,10,10,10,10,10,9,9,9,9 };
    static const uint8_t divisors[] = { 70,70,79,78,78,77,79,96,82,99,100 };
    static const uint8_t tonnages[] = { 20,20,35,45,55,55,60,70,75,85 };
    static const uint8_t speeds[] = { 129,95,118,97,86,86,64,64,64,64 };
    static const uint8_t jumps[] = { 0,180,150,180,90,150,0,0,0,0 };
    static const uint8_t heatSinks[] = { 10,10,10,10,12,12,10,18,16,18 };
    static const char unitNames[][13] = {
        "LOCUST", "WASP", "JENNER", "PHOENIX HAWK", "SHADOW HAWK", "WOLVERINE",
        "RIFLEMAN", "WARHAMMER", "MARAUDER", "BATTLEMASTER", "DROPSHIP"
    };
    static const char ammoNames[][13] = {
        "AC 5-PKS   :", "LRM 5-PKS  :", "SRM 2-PKS  :", "SRM 4-PKS  :", "SRM 6-PKS  :", "MACH GUN   :"
    };
    /* 3F87. These lists describe shop compatibility, including the
     * original exclusions. Do not infer them from the stock profiles. */
    static const uint16_t compatible[][6] = {
        { CAMPAIGN_UNIT_SHADOW_HAWK, CAMPAIGN_UNIT_RIFLEMAN, CAMPAIGN_UNIT_MARAUDER, UINT16_MAX },
        { CAMPAIGN_UNIT_SHADOW_HAWK, UINT16_MAX },
        { CAMPAIGN_UNIT_SHADOW_HAWK, UINT16_MAX },
        { CAMPAIGN_UNIT_JENNER, UINT16_MAX },
        { CAMPAIGN_UNIT_WARHAMMER, CAMPAIGN_UNIT_BATTLEMASTER, UINT16_MAX },
        { CAMPAIGN_UNIT_LOCUST, CAMPAIGN_UNIT_PHOENIX_HAWK, CAMPAIGN_UNIT_WARHAMMER,
          CAMPAIGN_UNIT_BATTLEMASTER, UINT16_MAX }
    };

    memcpy(ammunitionBasePrices, ammoPrices, sizeof(ammoPrices));
    memcpy(ammunitionTransactionPrices, ammoPrices, sizeof(ammoPrices));
    memcpy(reserveAmmoFreightRates, freight, sizeof(freight));
    memcpy(reserveAmmoCompatibleMechs, compatible, sizeof(compatible));
    memcpy(ammoFamilyDisplayNames, ammoNames, sizeof(ammoNames));
    memcpy(unitPriceTierMultipliers, multipliers, sizeof(multipliers));
    memcpy(unitBasePrices, prices, sizeof(prices));
    memcpy(unitConditionSystemFieldCounts, systemCounts, sizeof(systemCounts));
    memcpy(unitConditionScoreDivisors, divisors, sizeof(divisors));
    memcpy(unitDisplayTonnages, tonnages, sizeof(tonnages));
    memcpy(unitDisplaySpeedsKph, speeds, sizeof(speeds));
    memcpy(unitDisplayJumpCapacitiesMetres, jumps, sizeof(jumps));
    memcpy(unitHeatSinkCounts, heatSinks, sizeof(heatSinks));
    memcpy(unitDisplayNames, unitNames, sizeof(unitNames));
    for (unsigned kind = 0; kind < CAMPAIGN_UNIT_KIND_COUNT; ++kind)
    {
        memset(shopUnitNames[kind], ' ', 13);
        memcpy(shopUnitNames[kind], unitNames[kind], strlen(unitNames[kind]));
        shopUnitNames[kind][13] = ':';
        shopUnitNames[kind][14] = 0;
    }
    /* 122B is a word table, unlike the display tonnages at 2B65. */
    for (unsigned kind = 0; kind < CAMPAIGN_MECH_KIND_COUNT; ++kind)
        campaignMechTonnages[kind] = tonnages[kind];

    unitTransactionPriceLow = unitTransactionPriceHigh = 0;
    unitInspectionContextCode = ownedUnitListSelectedRow = marketUnitListSelectedRow = 0;
    selectedOwnedUnitSlot = selectedOwnedUnitByteOffset = selectedOwnedUnitKind = 0;
    selectedMarketUnitSlot = selectedMarketUnitByteOffset = selectedMarketUnitKind = 0;
    memset(selectedMechAmmoFamilies, 0, sizeof(selectedMechAmmoFamilies));
    memset(selectedMechAmmoQuantities, 0, sizeof(selectedMechAmmoQuantities));
    memset(selectedMarketAmmoFamilies, 0, sizeof(selectedMarketAmmoFamilies));
    memset(selectedMarketAmmoQuantities, 0, sizeof(selectedMarketAmmoQuantities));
    ownedListRowUnitByteOffset = saleMarketSlotByteOffset = purchaseOwnedSlotByteOffset = 0;
    marketSystemRowIndex = mechServiceMenuSelectedRow = 0;
    selectedMechRearmQuoteLow = selectedMechRearmQuoteHigh = 0;
    reserveAmmoShopSelectedRow = reserveAmmoPreviewSelection = reserveAmmoSelling = 0;
    memset(reserveAmmoMechColours, 0, sizeof(reserveAmmoMechColours));
}

static void InitializeRepairPrices(void)
{
    /* 3B53. Rows are system categories, columns are Mech kinds. */
    static const CampaignSystemRepairPriceRow systems[] = {
        { { 210, 0, 570, 810, 1000, 1008, 960, 1300, 1500, 1900 } }, /* Engine */
        { { 190, 0, 540, 770, 900, 910, 880, 1200, 1300, 1600 } }, /* Gyro */
        { { 40, 40, 70, 90, 110, 110, 120, 140, 150, 170 } }, /* Sensors */
        { { 50, 50, 50, 50, 50, 50, 50, 50, 50, 50 } }, /* Life support */
        { { 2, 2, 2, 2, 2, 2, 2, 2, 2, 2 } }, /* Heat sinks */
        { { 5, 5, 8, 10, 13, 13, 14, 16, 17, 19 } }, /* Left arm */
        { { 5, 5, 8, 10, 13, 13, 14, 16, 17, 19 } }, /* Right arm */
        { { 7, 7, 12, 15, 19, 19, 21, 24, 26, 29 } }, /* Left leg */
        { { 7, 7, 12, 15, 19, 19, 21, 24, 26, 29 } }, /* Right leg */
        { { 0, 2, 2, 1, 1, 2, 0, 0, 0, 0 } }, /* Jump jets */
    };
    /* 3C1B points into 3C2F. Each Mech has one price per weapon and
     * a zero word after the last mount. */
    static const uint16_t weapons[] = {
        40,5,5,0,                    /* Locust */
        40,10,0,                     /* Wasp */
        60,40,40,40,40,0,            /* Jenner */
        100,40,40,5,5,0,             /* Phoenix Hawk */
        125,30,10,40,0,              /* Shadow Hawk */
        125,80,40,0,                 /* Wolverine */
        100,100,125,125,40,40,0,     /* Rifleman */
        200,200,80,40,40,11,11,5,5,0, /* Warhammer */
        200,200,40,40,125,0,         /* Marauder */
        200,40,40,40,5,5,80,40,40,40,0 /* BattleMaster */
    };
    static const uint8_t body[] = { 4,3,4,8,10,10,12,10,12,15 };
    static const uint8_t limits[] = { 95,76,58,40 };
    static const uint16_t times[] = { 0,1,2,5 };
    static const char labels[][13] = { "FUNCTIONAL", "LIGHT DAMAGE", "HEAVY DAMAGE", "JUNK" };
    memcpy(systemRepairBasePrices, systems, sizeof(systems));
    memcpy(weaponRepairPrices, weapons, sizeof(weapons));
    unsigned first = 0;
    for (unsigned kind = 0; kind < CAMPAIGN_MECH_KIND_COUNT; ++kind)
    {
        weaponRepairPricesByKind[kind] = &weaponRepairPrices[first];
        first += unitWeaponCounts[kind] + 1;
    }
    memcpy(bodyRepairBasePricesByKind, body, sizeof(body));
    memcpy(repairSuccessRollLimitsByMarketTier, limits, sizeof(limits));
    memcpy(unusedRepairTimeByDamageTier, times, sizeof(times));
    memcpy(campaignDamageTierLabels, labels, sizeof(labels));
    memset(repairAttemptFailuresByKind, 0, sizeof(repairAttemptFailuresByKind));
    unitRepairQuoteLow = unitRepairQuoteHigh = repairQuoteMechKind = 0;
    componentRepairPriceLow = componentRepairPriceHigh = repairPriceCategory = 0;
    repairQuoteDamage = componentRepairDamage = NULL;
    repairWorkIncomplete = repairSystemRowIndex = repairMenuSelectedCategory = 0;
}

static void InitializeTravel(void)
{
    static const uint16_t starts[] = { 0,30,60,90,115 };
    static const uint16_t counts[] = { 30,30,30,25,30 };
    memcpy(housePlanetRangeStarts, starts, sizeof(starts));
    memcpy(housePlanetRangeCounts, counts, sizeof(counts));

    /* 4CE6. The nearest integer to sqrt(10*i) changes after n*(n+1).
     * The original table falls back to 98 twice near the end. */
    uint16_t root = 0;
    for (unsigned i = 0; i < TRAVEL_ROOT_TABLE_COUNT; ++i)
    {
        while (root * (root + 1u) < i * 10) ++root;
        travelSquareRootValues[i] = root;
    }
    travelSquareRootValues[991] = travelSquareRootValues[992] = 98;
    for (unsigned i = 993; i < TRAVEL_ROOT_TABLE_COUNT; ++i)
        travelSquareRootValues[i] = 99;

    travelDestinationMapPositionX = travelDestinationMapPositionY = 0;
    travelMapDeltaX = travelMapDeltaY = travelDestinationTimeWeight = 0;
    travelDestinationPlanetOffset = travelDistanceUnits = 0;
    travelQuoteCbillsLow = travelQuoteCbillsHigh = 0;
    travelMapSelection = travelDestinationPlanetIndex = 0;
    travelMarkerX = travelMarkerY = travelSavedMarkerX = travelSavedMarkerY = 0;
    travelJoystickLastTick = travelAnimationFrameStep = travelDropShipSelected = 0;
    travelSelectedHouseByteOffset = travelSelectedHouseRow = 0;
    travelHousePlanetStart = travelHousePlanetCount = 0;
}

static void InitializeContractRegions(void)
{
    /* 4B80. FF advances the contract office image, FE ends a House list.
     * Marik has no separators and lists planet 65 twice. */
    static const uint8_t kurita[] = {
        2, 15, 13, CONTRACT_REGION_SEPARATOR,
        1, 4, 14, 23, CONTRACT_REGION_SEPARATOR,
        24, 10, 26, CONTRACT_REGION_SEPARATOR,
        6, 11, 28, CONTRACT_REGION_SEPARATOR,
        12, 17, 21, CONTRACT_REGION_END
    };
    static const uint8_t steiner[] = {
        31, 40, 43, 58, CONTRACT_REGION_SEPARATOR,
        32, 46, 54, CONTRACT_REGION_SEPARATOR,
        34, 47, 56, CONTRACT_REGION_SEPARATOR,
        37, 49, 55, CONTRACT_REGION_SEPARATOR,
        42, 52, 59, CONTRACT_REGION_END
    };
    static const uint8_t marik[] = {
        62, 67, 77, 86, 65, 65, 70, 79, 88, 71, 61, 69, 80, 89, 83, 63, 74, 81, 90, CONTRACT_REGION_END
    };
    static const uint8_t liao[] = {
        97, 102, 112, CONTRACT_REGION_SEPARATOR,
        94, 104, 110, CONTRACT_REGION_SEPARATOR,
        98, 95, CONTRACT_REGION_SEPARATOR,
        92, 100, 115, CONTRACT_REGION_SEPARATOR,
        91, 101, 105, CONTRACT_REGION_END
    };
    static const uint8_t davion[] = {
        117, 121, 133, CONTRACT_REGION_SEPARATOR,
        118, 123, 136, CONTRACT_REGION_SEPARATOR,
        119, 126, 139, CONTRACT_REGION_SEPARATOR,
        120, 129, 140, CONTRACT_REGION_SEPARATOR,
        116, 131, 142, 143, CONTRACT_REGION_END
    };
    static const uint8_t *const groups[] = { kurita, steiner, marik, liao, davion };
    for (unsigned house = 0; house < CAMPAIGN_HOUSE_COUNT; ++house)
        contractOfficePlanetGroups[house] = groups[house];
}

static void InitializeMissionDestinations(void)
{
    /* 8E90/8E9A. The eight columns correspond to the target selected by
     * 4F6E. Repeated entries intentionally weight the random choice. */
#define NO_DESTINATIONS { 0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF }
    static const MwHouseMissionPlanetPolicy policies[] = {
        { { /* KURITA */
            NO_DESTINATIONS,
            { 16, 17, 18, 20, 23, 26, 27, 15 },
            { 13, 16, 13, 16, 13, 16, 13, 16 },
            { 13, 16, 13, 16, 13, 16, 13, 16 },
            { 7, 8, 9, 10, 15, 12, 13, 14 },
            NO_DESTINATIONS,
            { 3, 4, 5, 30, 3, 4, 5, 30 },
            { 3, 4, 5, 30, 3, 4, 5, 30 },
        } },
        { { /* STEINER */
            { 43, 45, 46, 47, 49, 52, 58, 59 },
            NO_DESTINATIONS,
            { 35, 41, 44, 54, 55, 56, 58, 42 },
            { 44, 58, 44, 58, 44, 58, 44, 58 },
            { 39, 44, 58, 39, 44, 58, 39, 44 },
            { 35, 57, 36, 35, 57, 36, 35, 57 },
            { 50, 51, 50, 51, 50, 51, 50, 51 },
            NO_DESTINATIONS,
        } },
        { { /* MARIK */
            { 66, 76, 80, 66, 76, 80, 66, 76 },
            { 66, 74, 75, 76, 80, 85, 86, 90 },
            NO_DESTINATIONS,
            { 65, 66, 68, 69, 76, 81, 82, 83 },
            { 66, 76, 80, 66, 76, 80, 66, 76 },
            { 64, 73, 86, 64, 73, 86, 64, 73 },
            NO_DESTINATIONS,
            NO_DESTINATIONS,
        } },
        { { /* LIAO */
            { 99, 100, 101, 99, 100, 101, 99, 100 },
            { 99, 100, 101, 99, 100, 101, 99, 100 },
            { 92, 93, 96, 103, 106, 107, 110, 111 },
            NO_DESTINATIONS,
            { 95, 97, 102, 105, 108, 112, 113, 114 },
            NO_DESTINATIONS,
            NO_DESTINATIONS,
            NO_DESTINATIONS,
        } },
        { { /* DAVION */
            { 119, 121, 126, 126, 129, 133, 134, 143 },
            { 121, 133, 121, 133, 121, 133, 121, 133 },
            { 133, 133, 133, 133, 133, 133, 133, 133 },
            { 121, 123, 131, 133, 138, 139, 140, 143 },
            NO_DESTINATIONS,
            NO_DESTINATIONS,
            NO_DESTINATIONS,
            { 124, 132, 137, 124, 132, 137, 124, 132 },
        } },
    };
#undef NO_DESTINATIONS
    memcpy(houseMissionPlanetPolicies, policies, sizeof(policies));
    for (unsigned house = 0; house < CAMPAIGN_HOUSE_COUNT; ++house)
        houseMissionPlanetTableOffsets[house] = HOUSE_PLANET_POLICIES_START + house * sizeof(policies[0]);
}

static void InitializeContracts(void)
{
    /* 11A3, 4B41..4B72 and 4BF0 use the same House order. Only the
     * adjustment is signed. The two FFFF entries reduce the offer. */
    static const char names[][8] = { "KURITA", "STEINER", "MARIK", "LIAO", "DAVION" };
    static const uint8_t attempts[] = { 3,0,4,5,0 };
    static const uint16_t paymentBias[] = { 10,10,5,5,0 };
    static const int16_t adjustments[] = { -1,1,-1,1,0 };
    static const uint16_t salvage[] = { 5,15,20,25,20 };
    static const uint16_t advance[] = { 5,10,15,20,25 };
    static const uint16_t extraEnemy[] = { 20,15,40,30,10 };
    static const uint8_t forceWeights[] = { 1,1,1,2,2,2,3,3,3,3 };
    static const uint16_t termX[] = { 174,70,158 };
    static const uint16_t termY[] = { 126,134,142 };
    static const uint16_t termDigits[] = { 4,3,3 };
    /* 8E46 is indexed by scenario code, including the missing objectives. */
    static const uint16_t deploymentTimes[] = {
        0,360,60,28,28,28,28,60,60,180,60,2,2,2,2,360,360,28,360,60,
        2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2
    };
    static const uint16_t deductionRolls[] = { 10,10,30,30,0 };
    static const uint16_t reducedPayouts[] = { 0,75,50,0,100 };

    InitializeContractRegions();
    InitializeMissionDestinations();
    memcpy(houseContractNames, names, sizeof(names));
    memcpy(houseNegotiationAttemptBase, attempts, sizeof(attempts));
    memcpy(housePaymentRollBias, paymentBias, sizeof(paymentBias));
    memcpy(housePaymentAdjustmentPercent, adjustments, sizeof(adjustments));
    memcpy(houseSalvageBasePercent, salvage, sizeof(salvage));
    memcpy(houseAdvanceBasePercent, advance, sizeof(advance));
    memcpy(houseExtraEnemyRollThresholds, extraEnemy, sizeof(extraEnemy));
    memcpy(missionForceWeightByUnitKind, forceWeights, sizeof(forceWeights));
    memcpy(requestedTermX, termX, sizeof(termX));
    memcpy(requestedTermY, termY, sizeof(termY));
    memcpy(requestedTermDigits, termDigits, sizeof(termDigits));
    memcpy(missionDeploymentUnitsByScenario, deploymentTimes, sizeof(deploymentTimes));
    memcpy(houseDeductionRollThresholds, deductionRolls, sizeof(deductionRolls));
    memcpy(houseReducedPayoutPercentages, reducedPayouts, sizeof(reducedPayouts));

    generatingMissionOfferSlot = missionForceBudget = missionPaymentBaseThousands = 0;
    negotiatingMissionOfferSlot = negotiatingMissionOfferByteOffset = 0;
    contractRequestEditorInitialized = contractRequestTextColour = 0;
    contractRequestTermByteOffset = contractNegotiationAttempts = 0;
    negotiationRequestsSatisfied = 0;
    acceptedContractAdvanceCbillsLow = acceptedContractAdvanceCbillsHigh = 0;
    deploymentRefusalCount = deploymentPenaltySuppressed = deploymentResolvedWithoutCombat = 0;
    afterActionRosterRowOffset = settlementPayoutPercent = 0;
}

/* Called after the child stock tables have been restored, before either
 * 181A generates a company or 144E restores the retained exchange. */
void MwInitializeCampaignEconomy(void)
{
    static const uint16_t wages[] = { 400,600,1000,2000 };
    static const char skills[][10] = { "POOR", "AVERAGE", "GOOD", "EXCELLENT" };
    static const uint8_t months[][12] = {
        "JANUARY, ", "FEBRUARY, ", "MARCH, ", "APRIL, ", "MAY, ", "JUNE, ",
        "JULY, ", "AUGUST, ", "SEPTEMBER, ", "OCTOBER, ", "NOVEMBER, ", "DECEMBER, "
    };
    static const uint16_t widths[] = { 48,54,36,36,24,30,30,42,60,48,54,54 };
    static const uint16_t yearOffsets[] = { 64,72,48,48,32,40,40,56,80,64,72,72 };

    MwInitializeCampaignDirectories();
    InitializeMarket();
    InitializeRepairPrices();
    InitializeTravel();
    InitializeContracts();
    memcpy(pilotWageAmounts, wages, sizeof(wages));
    memcpy(pilotSkillLabels, skills, sizeof(skills));
    recruitOfferSlot = selectedRecruitPilotId = 0;
    assignmentSelectedPilotSlot = assignmentCandidateOwnedSlot = 0;
    assignmentConflictingPilotSlot = assignmentConflictingOwnedSlot = assignmentConflictHighlighted = 0;
    memset(notificationPending, 0, sizeof(notificationPending));
    for (unsigned i = 0; i < CAMPAIGN_MONTH_COUNT; ++i) calendarMonthNames[i] = months[i];
    memcpy(calendarMonthNameWidths, widths, sizeof(widths));
    memcpy(contractDateYearXOffsets, yearOffsets, sizeof(yearOffsets));
    calendarTextX = calendarTextY = 0;
    calendarBackground = calendarForeground = 0;
}
