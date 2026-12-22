#include "mechwarrior/combat_mechs.h"
#include "mechwarrior/combat_ballistics.h"
#include "mechwarrior/combat_import.h"
#include "mechwarrior/combat_installation.h"
#include "mechwarrior/combat_damage.h"
#include <string.h>

uint16_t resourceDiskPromptNumber,combatContinuationStage;
uint16_t salvageEntryCount;
uint16_t campaignUnitKindByCombatTemplate[COMBAT_MECH_TEMPLATES];
uint16_t actuatorIntegrityTierByCondition[5],systemDamageTierByHits[3],weaponIntegrityTierByOperational[2];
BtechMissionRules missionRules;
_Static_assert(offsetof(BtechMissionRules,fields.continuationProfileIndex)==0x48,"Mission36 aliases profile0974");
uint16_t reducedMemoryMode,combatTerrainDetailLevel,combatMissionDefinitionIndex,combatSoundEnabled;
uint16_t playbackCombatInputRequested,combatScenarioIndex;
uint16_t gunneryTargetNumbers[8],pilotingRecoveryBounds[8],activeCockpitLayoutIndex;
uint16_t combatToPilotRosterSlots[4],combatToOwnedMechSlots[4],deployedPilotIds[4];
BtechTemplateReservations mechTemplateReservations;
_Static_assert(sizeof(BtechTemplateReservations)==0x14,"Native reservation WORD aliases");
_Static_assert(offsetof(BtechTemplateReservations,fields.reservedCount)==0x0E,"Native reservation count alias");
uint32_t mechTemplateBudgetCostsBytes[8];
uint16_t hudColourSchemeIndex,specialTargetInteractionBlocked,sideObjectiveRules[2],combatLandscapeIndex;
BtechCombatStageProfile combatContinuationProfiles[9];
uint16_t opposingObjectiveRules[5];
uint16_t combatTemplateByCampaignUnitKind[10],weaponDisabledByDamageTier[4],systemHitsByDamageTier[4],actuatorLossByDamageTier[4];
uint16_t armorToBodyLocations[9],campaignBodyTierByArmorLocation[9];
uint16_t mechFallbackStartTemplates[8];
int16_t mechFallbackTemplateSteps[8];
uint8_t combatDefaultCommanderNameBytes[10];
uint16_t savedArgumentCount;
const char *const *savedArguments;
BtechUnitControlState *activeUnitControl;
uint8_t playerDamageSuppressed;
uint16_t damageTransferArmorLocations[COMBAT_BODY_LOCATIONS];
uint16_t criticalTransferBodyLocations[COMBAT_BODY_LOCATIONS],actuatorIndicesByBodyLocation[4];

BtechMechTemplate mechTemplates[COMBAT_MECH_TEMPLATES];
BtechWeaponDefinition weaponDefinitions[COMBAT_WEAPON_KINDS];
uint16_t templateMaximumCombatScores[COMBAT_MECH_TEMPLATES];
uint8_t unitVisibility[COMBAT_MECH_SLOTS][COMBAT_MECH_SLOTS];
BtechMechState mechStates[COMBAT_MECH_SLOTS];
BtechUnitBinding unitBindings[COMBAT_MECH_SLOTS];
BtechUnitControlState unitControls[COMBAT_MECH_SLOTS];
uint16_t heatAimJitterThresholds[COMBAT_HEAT_THRESHOLDS];
uint16_t heatSpeedPenalties[COMBAT_MECH_SLOTS],heatInhibitFlags[COMBAT_MECH_SLOTS];
uint16_t specialAssaultMode;
uint16_t randomStateWords[COMBAT_RANDOM_WORDS],randomWriteIndex,randomAddendIndex;

/* 304E:0EEC. Damage or missile count, ammunition family, reload, heat,
 * range class, minimum/short/medium/long, critical slots and the final WORD. */
static const BtechWeaponDefinition initialWeapons[COMBAT_WEAPON_KINDS]={
    [COMBAT_WEAPON_SMALL_LASER]  ={ 3,-1,30, 80,1,0,2, 3, 4,1, 9},
    [COMBAT_WEAPON_MEDIUM_LASER] ={ 5,-1,30,240,2,0,4, 7,10,1, 5},
    [COMBAT_WEAPON_LARGE_LASER]  ={ 8,-1,30,640,3,0,6,11,16,2, 2},
    [COMBAT_WEAPON_MACHINE_GUN]  ={ 2, 5, 2,  0,1,0,2, 3, 4,1,15},
    [COMBAT_WEAPON_PPC]          ={10,-1,30,800,3,3,7,13,19,3, 2},
    [COMBAT_WEAPON_AC5]          ={ 5, 0,15, 80,3,3,7,13,19,4, 2},
    [COMBAT_WEAPON_LRM5]         ={ 5, 1,15,160,3,6,8,15,22,1, 1},
    [COMBAT_WEAPON_SRM2]         ={ 2, 2,15,160,2,0,4, 7,10,1, 5},
    [COMBAT_WEAPON_SRM4]         ={ 4, 3,15,240,2,0,4, 7,10,1, 5},
    [COMBAT_WEAPON_SRM6]         ={ 6, 4,15,320,2,0,4, 7,10,2, 5}
};

/* 304E:1178. Each E0h-byte chassis starts with tonnage, scale, two movement
 * thresholds, jet count, acceleration, limit, +0E, heat sinks and mounts.
 * Unused mounts retain both FFFF words. 34A8 modifies the live leg ratings. */
#define UNUSED_MOUNT { -1, UINT16_MAX, 0, 0 }
static const BtechMechTemplate initialChassis[COMBAT_MECH_TEMPLATES]={
    [COMBAT_TEMPLATE_LOCUST]={
        20,500,48,72,0,0,0,9,10,3,
        .bodyReferencePoints={{-140,-15,230},{140,-15,230},{-87,5,-78},{87,5,-78},
            {0,67,152},{0,-50,152},{-100,0,177},{100,0,177},{0,135,132}},
        .weaponMounts={{COMBAT_WEAPON_MEDIUM_LASER,4,79,62},
            {COMBAT_WEAPON_MACHINE_GUN,1,36,15},{COMBAT_WEAPON_MACHINE_GUN,0,122,15},
            UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT},
        .ammoBodyLocations={-1,-1,-1,-1,-1,4},.jumpJetGroups={{-1,0},{-1,0},{-1,0}},
        .maximumArmor={4,4,8,8,10,6,8,8,16},.maximumInternalStructure={3,3,4,4,6,5,5,6},
        .initialAmmoSalvos={0,0,0,0,0,200}
    },
    [COMBAT_TEMPLATE_JENNER]={
        35,600,42,66,3,6,72,9,10,5,
        .bodyReferencePoints={{-175,0,190},{175,0,190},{-78,30,-87},{78,30,-87},
            {0,210,190},{0,-90,190},{-160,5,197},{160,5,197},{-5,210,170}},
        .weaponMounts={{COMBAT_WEAPON_SRM4,4,75,18},
            {COMBAT_WEAPON_MEDIUM_LASER,1,12,29},{COMBAT_WEAPON_MEDIUM_LASER,1,21,39},
            {COMBAT_WEAPON_MEDIUM_LASER,0,138,29},{COMBAT_WEAPON_MEDIUM_LASER,0,129,39},
            UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT},
        .ammoBodyLocations={-1,-1,-1,6,-1,-1},.jumpJetGroups={{6,2},{5,2},{4,1}},
        .maximumArmor={4,4,6,6,10,11,8,8,14},.maximumInternalStructure={6,6,8,8,11,8,8,6},
        .initialAmmoSalvos={0,0,0,25,0,0}
    },
    [COMBAT_TEMPLATE_PHOENIX_HAWK]={
        45,700,36,54,2,6,72,1,10,5,
        .bodyReferencePoints={{-145,0,132},{145,0,70},{-65,15,-127},{65,15,-127},
            {0,80,170},{0,-48,150},{-86,7,115},{86,7,115},{0,0,238}},
        .weaponMounts={{COMBAT_WEAPON_LARGE_LASER,1,27,100},
            {COMBAT_WEAPON_MEDIUM_LASER,1,14,70},{COMBAT_WEAPON_MEDIUM_LASER,0,137,70},
            {COMBAT_WEAPON_MACHINE_GUN,1,27,74},{COMBAT_WEAPON_MACHINE_GUN,0,125,74},
            UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT},
        .ammoBodyLocations={-1,-1,-1,-1,-1,4},.jumpJetGroups={{6,3},{5,3},{-1,0}},
        .maximumArmor={10,10,15,15,23,13,18,18,18},.maximumInternalStructure={7,7,11,11,14,11,11,9},
        .initialAmmoSalvos={0,0,0,0,0,200}
    },
    [COMBAT_TEMPLATE_SHADOW_HAWK]={
        55,700,30,48,3,5,72,0,12,4,
        .bodyReferencePoints={{-147,0,110},{147,0,110},{-62,17,-78},{62,17,-78},
            {0,60,150},{0,-60,150},{-95,0,155},{95,0,155},{0,-10,267}},
        .weaponMounts={{COMBAT_WEAPON_AC5,5,109,21},{COMBAT_WEAPON_LRM5,6,56,38},
            {COMBAT_WEAPON_SRM2,7,77,6},{COMBAT_WEAPON_MEDIUM_LASER,1,20,94},
            UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT},
        .ammoBodyLocations={5,6,7,4,-1,-1},.jumpJetGroups={{5,1},{6,1},{4,1}},
        .maximumArmor={16,16,16,16,23,20,18,18,27},.maximumInternalStructure={3,3,4,4,6,5,5,9},
        .initialAmmoSalvos={20,24,50,0,0,0}
    },
    [COMBAT_TEMPLATE_RIFLEMAN]={
        60,800,24,36,0,0,0,9,10,6,
        .bodyReferencePoints={{-225,0,50},{225,0,50},{-100,12,-212},{100,12,-212},
            {0,70,188},{0,-70,188},{-125,0,200},{125,0,200},{0,92,125}},
        .weaponMounts={{COMBAT_WEAPON_LARGE_LASER,1,23,81},{COMBAT_WEAPON_LARGE_LASER,0,132,81},
            {COMBAT_WEAPON_AC5,1,29,96},{COMBAT_WEAPON_AC5,0,126,96},
            {COMBAT_WEAPON_MEDIUM_LASER,6,58,62},{COMBAT_WEAPON_MEDIUM_LASER,5,97,62},
            UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT},
        .ammoBodyLocations={4,-1,-1,-1,-1,-1},.jumpJetGroups={{-1,0},{-1,0},{-1,0}},
        .maximumArmor={15,15,12,12,22,8,15,15,24},.maximumInternalStructure={10,10,14,14,20,14,14,12},
        .initialAmmoSalvos={20,0,0,0,0,0}
    },
    [COMBAT_TEMPLATE_WARHAMMER]={
        70,800,24,36,0,0,0,9,18,9,
        .bodyReferencePoints={{-225,0,55},{225,0,55},{-82,12,-192},{82,12,-192},
            {0,90,140},{0,-90,140},{-103,5,212},{103,5,212},{-2,37,307}},
        .weaponMounts={{COMBAT_WEAPON_PPC,1,36,97},{COMBAT_WEAPON_PPC,0,125,97},
            {COMBAT_WEAPON_SRM6,6,26,17},{COMBAT_WEAPON_MEDIUM_LASER,6,55,69},
            {COMBAT_WEAPON_MEDIUM_LASER,5,106,69},{COMBAT_WEAPON_SMALL_LASER,6,51,76},
            {COMBAT_WEAPON_SMALL_LASER,5,110,76},{COMBAT_WEAPON_MACHINE_GUN,6,61,75},
            {COMBAT_WEAPON_MACHINE_GUN,5,100,75},UNUSED_MOUNT},
        .ammoBodyLocations={-1,-1,-1,-1,6,4},.jumpJetGroups={{-1,0},{-1,0},{-1,0}},
        .maximumArmor={20,20,15,15,22,25,17,17,36},.maximumInternalStructure={11,11,15,15,22,15,15,12},
        .initialAmmoSalvos={0,0,0,0,15,200}
    },
    [COMBAT_TEMPLATE_MARAUDER]={
        75,900,24,36,0,0,0,0,16,5,
        .bodyReferencePoints={{-172,200,95},{172,200,95},{-110,110,-175},{110,110,-175},
            {0,300,137},{0,-200,137},{-125,-88,328},{125,-88,328},{0,305,232}},
        .weaponMounts={{COMBAT_WEAPON_PPC,1,21,94},{COMBAT_WEAPON_PPC,0,129,94},
            {COMBAT_WEAPON_MEDIUM_LASER,1,21,108},{COMBAT_WEAPON_MEDIUM_LASER,0,129,108},
            {COMBAT_WEAPON_AC5,6,75,11},UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT,UNUSED_MOUNT},
        .ammoBodyLocations={5,-1,-1,-1,-1,-1},.jumpJetGroups={{-1,0},{-1,0},{-1,0}},
        .maximumArmor={22,22,18,18,35,26,17,17,36},.maximumInternalStructure={12,12,16,16,23,16,16,12},
        .initialAmmoSalvos={20,0,0,0,0,0}
    },
    [COMBAT_TEMPLATE_BATTLEMASTER]={
        85,960,24,36,0,0,0,0,18,10,
        .bodyReferencePoints={{-237,12,140},{237,12,60},{-112,17,-262},{112,17,-262},
            {0,170,237},{0,-95,237},{-232,32,230},{232,32,230},{0,75,400}},
        .weaponMounts={{COMBAT_WEAPON_PPC,1,30,135},{COMBAT_WEAPON_MEDIUM_LASER,6,50,44},
            {COMBAT_WEAPON_MEDIUM_LASER,6,56,50},{COMBAT_WEAPON_MEDIUM_LASER,6,62,44},
            {COMBAT_WEAPON_MACHINE_GUN,0,24,118},{COMBAT_WEAPON_MACHINE_GUN,0,36,118},
            {COMBAT_WEAPON_SRM6,5,95,23},{COMBAT_WEAPON_MEDIUM_LASER,5,88,44},
            {COMBAT_WEAPON_MEDIUM_LASER,5,94,50},{COMBAT_WEAPON_MEDIUM_LASER,5,100,44}},
        .ammoBodyLocations={-1,-1,-1,-1,5,5},.jumpJetGroups={{-1,0},{-1,0},{-1,0}},
        .maximumArmor={24,24,26,26,40,27,28,28,36},.maximumInternalStructure={14,14,18,18,27,18,18,12},
        .initialAmmoSalvos={0,0,0,0,30,200}
    }
};
#undef UNUSED_MOUNT

/* Fresh EXEC only. 206D can run again between stages without reloading
 * the mutable templates, random ring, accumulated salvage or profile. */
void BtechInitializeFreshMechOwners(void)
{
    /* 08AE..08F5. Wasp uses Locust and Wolverine uses Shadow Hawk. */
    static const uint16_t bodyTiers[]={1,0,3,2,5,6,7,8,4};
    static const uint16_t disabled[]={0,0,1,1},hits[]={0,1,1,2},losses[]={0,1,3,4};
    static const uint16_t opposition[]={OBJECTIVE_ELIMINATE_OPPOSITION,OBJECTIVE_OPPOSE_WITHDRAWAL,
        OBJECTIVE_WITHDRAW,OBJECTIVE_DEFEND_SPECIAL_TARGET,OBJECTIVE_SPECIAL_TARGET};
    static const uint16_t templates[]={COMBAT_TEMPLATE_LOCUST,COMBAT_TEMPLATE_LOCUST,
        COMBAT_TEMPLATE_JENNER,COMBAT_TEMPLATE_PHOENIX_HAWK,COMBAT_TEMPLATE_SHADOW_HAWK,
        COMBAT_TEMPLATE_SHADOW_HAWK,COMBAT_TEMPLATE_RIFLEMAN,COMBAT_TEMPLATE_WARHAMMER,
        COMBAT_TEMPLATE_MARAUDER,COMBAT_TEMPLATE_BATTLEMASTER};
    memcpy(campaignBodyTierByArmorLocation,bodyTiers,sizeof(bodyTiers));
    memcpy(weaponDisabledByDamageTier,disabled,sizeof(disabled));
    memcpy(systemHitsByDamageTier,hits,sizeof(hits));
    memcpy(actuatorLossByDamageTier,losses,sizeof(losses));
    memcpy(opposingObjectiveRules,opposition,sizeof(opposition));
    memcpy(combatTemplateByCampaignUnitKind,templates,sizeof(templates));

    /* 08F6, 092C. 2C40 subtracts one from the stored mission code.
     * Index 36 reads the live profile at 0974, initially FFFF. */
    static const BtechCombatStageProfile profiles[COMBAT_STAGE_PROFILES]={
        {{21,26,6}},{{20,27,19}},{{35,32,7}},{{17,8,30}},{{30,30,30}},
        {{8,8,8}},{{26,25,14}},{{22,33,5}},{{17,13,0}}
    };
    memcpy(combatContinuationProfiles,profiles,sizeof(profiles));
    missionRules=(BtechMissionRules){.fields={
        .rules={4,4,4,4,4,4,4,4,0,2,3,3, 3,3,3,4,0,3,2,1,1,2,3,3, 3,3,3,3,3,0,3,3,0,3,3,3},
        .continuationProfileIndex=UINT16_MAX
    }};
    salvageEntryCount=0;
    memcpy(combatDefaultCommanderNameBytes,"G. BRAVER",sizeof(combatDefaultCommanderNameBytes));

    /* 0982..09C1. Fallback search order and DOS allocation costs in bytes. */
    static const uint16_t fallback[]={1,0,3,2,7,7,7,6};
    static const int16_t steps[]={1,1,1,-1,-1,-1,-1,-1};
    static const uint32_t costs[]={40000,39000,41000,57000,43000,41000,51000,47000};
    memcpy(mechFallbackStartTemplates,fallback,sizeof(fallback));
    memcpy(mechFallbackTemplateSteps,steps,sizeof(steps));
    memcpy(mechTemplateBudgetCostsBytes,costs,sizeof(costs));

    /* 09CC..09EF. The reverse damage mappings are asymmetric. */
    static const uint16_t kinds[]={CAMPAIGN_UNIT_LOCUST,CAMPAIGN_UNIT_JENNER,CAMPAIGN_UNIT_PHOENIX_HAWK,
        CAMPAIGN_UNIT_SHADOW_HAWK,CAMPAIGN_UNIT_RIFLEMAN,CAMPAIGN_UNIT_WARHAMMER,
        CAMPAIGN_UNIT_MARAUDER,CAMPAIGN_UNIT_BATTLEMASTER};
    static const uint16_t actuatorTiers[]={0,1,2,2,3},systemTiers[]={0,2,3},weaponTiers[]={0,3};
    memcpy(campaignUnitKindByCombatTemplate,kinds,sizeof(kinds));
    memcpy(actuatorIntegrityTierByCondition,actuatorTiers,sizeof(actuatorTiers));
    memcpy(systemDamageTierByHits,systemTiers,sizeof(systemTiers));
    memcpy(weaponIntegrityTierByOperational,weaponTiers,sizeof(weaponTiers));

    /* 0E1A, 0E28, 0E3A, 0E4C, 0E5E. Both centre armour faces share body 4. */
    static const uint16_t criticalTransfer[]={5,6,5,6,4,4,4,4};
    static const uint16_t armorBodies[]={0,1,2,3,4,4,5,6,7};
    static const uint16_t damageTransfer[]={6,7,6,7,5,4,4,4};
    static const uint16_t actuators[]={0,1,2,3};
    playerDamageSuppressed=0;
    memcpy(criticalTransferBodyLocations,criticalTransfer,sizeof(criticalTransfer));
    memcpy(armorToBodyLocations,armorBodies,sizeof(armorBodies));
    memcpy(damageTransferArmorLocations,damageTransfer,sizeof(damageTransfer));
    memcpy(actuatorIndicesByBodyLocation,actuators,sizeof(actuators));
    sideObjectiveRules[0]=sideObjectiveRules[1]=0;
    specialTargetInteractionBlocked=0;
    memcpy(weaponDefinitions,initialWeapons,sizeof(initialWeapons));
    memcpy(mechTemplates,initialChassis,sizeof(initialChassis));
    combatLandscapeIndex=0;

    /* 271E, 281C..285F. CB56 adds the seed without rewinding either cursor. */
    static const uint16_t jitter[]={640,1040,1360,1920,2480};
    static const uint16_t initialRandomWords[COMBAT_RANDOM_WORDS]={
        0x3D52,0x7F31,0x80A2,0xED16,0x42BF,0x5C41,0x0C5E,0x9226,
        0xA58B,0x482D,0x64D9,0x82AD,0xE179,0x214B,0x814C,0xD736,
        0x97CF,0xAEB1,0xF7CB,0x6A9B,0x0C59,0x8534,0x7189,0x1593,
        0x6BC5,0x07AC,0x3C7F,0xA43E,0xDA69,0x181E,0x9BD1,0xD57F
    };
    memcpy(heatAimJitterThresholds,jitter,sizeof(jitter));
    memcpy(randomStateWords,initialRandomWords,sizeof(initialRandomWords));
    randomWriteIndex=0;
    randomAddendIndex=15;

    /* DFCE clears the following BSS owners before startup. */
    resourceDiskPromptNumber=0;
    combatContinuationStage=0;
    reducedMemoryMode=0;
    combatTerrainDetailLevel=0;
    combatMissionDefinitionIndex=0;
    combatSoundEnabled=0;
    playbackCombatInputRequested=0;
    combatScenarioIndex=0;
    for (uint16_t slot=0;slot<8;++slot)
        gunneryTargetNumbers[slot]=0;
    for (uint16_t slot=0;slot<8;++slot)
        pilotingRecoveryBounds[slot]=0;
    activeCockpitLayoutIndex=0;
    for (uint16_t slot=0;slot<4;++slot)
        combatToPilotRosterSlots[slot]=0;
    for (uint16_t slot=0;slot<4;++slot)
        combatToOwnedMechSlots[slot]=0;
    for (uint16_t slot=0;slot<4;++slot)
        deployedPilotIds[slot]=0;
    mechTemplateReservations=(BtechTemplateReservations){0};
    hudColourSchemeIndex=0;
    savedArgumentCount=0;
    activeUnitControl=NULL;
    for (uint16_t slot=0;slot<COMBAT_MECH_SLOTS;++slot)
        mechStates[slot]=(BtechMechState){0};
    for (uint16_t slot=0;slot<COMBAT_MECH_SLOTS;++slot)
        unitBindings[slot]=(BtechUnitBinding){0};
    for (uint16_t slot=0;slot<COMBAT_MECH_SLOTS;++slot)
        unitControls[slot]=(BtechUnitControlState){0};
    specialAssaultMode=0;
    savedArguments=NULL;
}
