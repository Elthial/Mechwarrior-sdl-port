#include "mechwarrior/combat_cockpit.h"
#include "mechwarrior/combat_import.h"
#include "mechwarrior/combat_installation.h"
#include <string.h>

uint16_t mechCockpitLayoutIndices[COMBAT_MECH_TEMPLATES];
BtechCockpitLayout cockpitLayouts[COMBAT_COCKPIT_LAYOUTS];
const char *cockpitScreenFilenames[COMBAT_COCKPIT_LAYOUTS];
const char *combatMissionTitles[COMBAT_BRIEFING_MISSIONS];
char mechTemplateNames[COMBAT_MECH_TEMPLATES][13],pilotDefinitionNames[COMBAT_PILOT_NAMES][11];
const char *mechTemplateNameDirectory[COMBAT_MECH_TEMPLATES],*pilotDefinitionNameDirectory[COMBAT_PILOT_NAMES];
const char *inspectionDamageBitmapFilenames[COMBAT_MECH_TEMPLATES];
char bodyLocationLabels[COMBAT_BODY_LOCATIONS][3],inspectionConditionLabels[6][11];
char inspectionLegendText[2][25],actuatorLabels[COMBAT_ACTUATORS][14];
char inspectionSubsystemLabels[5][14],heatSinksOfText[3],jumpJetsText[14];
char jumpJetsOfText[3],inspectionWeaponHeading[22],inspectionBlankWeaponRow[15];
const char errorInspectionShapeMemory[]="not enough memory for shape";
uint16_t twoHitSystemConditionLabelIndices[3],engineConditionLabelIndices[4],actuatorConditionLabelIndices[5];
BtechHudGaugeAnchor inspectionDiagramOrigins[COMBAT_MECH_TEMPLATES];
BtechScreenRectangle inspectionDiagramRegions[COMBAT_MECH_TEMPLATES][COMBAT_ARMOR_LOCATIONS];
const BtechMechTemplate *inspectionMechTemplate;
const BtechMechState *inspectionMechState;
uint16_t cachedJumpChargeGaugeLevel,cachedHeatGaugeLevel,unidentifiedField25;
uint8_t cockpitFullRedrawPending;
BtechHudColourScheme hudColourSchemes[COMBAT_HUD_COLOUR_SCHEMES];
BtechSubsystemLampColours subsystemLampColourTables;
char subsystemLampLabels[4][2];
uint16_t rememberedSensorTargetSlot;
char zoomLabel[7],automaticWeaponsLabel[4],reactorShutdownText[25];
char simulationText[11],pausedText[7],retreatQuestionText[15],retreatChoiceText[14];
uint16_t savedLineColour,savedFillColour,savedCopySourcePage,savedDrawPage;
uint16_t savedTextBackground,savedTextForeground,savedPolygonFilled,savedPolygonClip;
BtechDecimalFieldAndTargetCache decimalFieldAndTargetCache;
_Static_assert(offsetof(BtechDecimalFieldAndTargetCache,fields.targetSlot)==8,"53C4 overlaps decimal field tail");
BtechHudGaugeAnchor targetDiagramAnchors[COMBAT_MECH_TEMPLATES];
BtechScreenRectangle targetDiagramRegions[COMBAT_MECH_TEMPLATES][COMBAT_ARMOR_LOCATIONS];
uint16_t radarPreviousTick,radarMarkerCounts[COMBAT_RADAR_CACHE_PAGES];
BtechPooledWorldObject *radarPlayerObject;
uint16_t radarMarkerX[COMBAT_RADAR_MARKERS][COMBAT_RADAR_CACHE_PAGES];
uint16_t radarMarkerY[COMBAT_RADAR_MARKERS][COMBAT_RADAR_CACHE_PAGES];
uint16_t radarCentreX,radarCentreY;
uint16_t radarMarkerBackground[COMBAT_RADAR_MARKERS][COMBAT_RADAR_CACHE_PAGES];
uint16_t radarCachePage,radarMapOriginX,radarMapOriginY;
const BtechScreenRectangle *radarRectangle;
const char *radarRangeLabels[COMBAT_RADAR_RANGE_LABELS];
const char *weaponLabels[COMBAT_WEAPON_KINDS],*weaponRangeClassLabels[4],*energyAmmoPlaceholder;
_Static_assert(sizeof(BtechCockpitLayout)==0x6A,"Native cockpit layout stride");

/* 09F0,0DD2. Combat has its own briefing text. Keep the two empty
 * entries at 0CB0 and 0CB1 so mission numbers after them stay aligned. */
static void InitializeBriefing(void)
{
    static const char *const titles[COMBAT_BRIEFING_MISSIONS]={
        "GARRISON DUTY","GENERAL SECURITY DUTY",
        "DEFENSE OF A WATER FACTORY","DEFENSE OF A WEAPONS FACTORY",
        "DEFENSE OF A FUEL DUMP","DEFENSE OF FIELD COM UNIT",
        "DEFENSE OF A SUPPLY DEPOT","DEFENSE OF PORT FACILITIES",
        "SUPPRESSION OF REBELLION","TEMPORARY RELIEF OF FORCES",
        "RESCUE OF A KIDNAP VICTIM","RESCUE OF HOSTAGES",
        "RETRIEVAL OF STOLEN PROPERTY","RETRIEVAL OF CAPTURED MECHS",
        "AN EXTENDED OFFENSIVE CAMPAIGN","AN EXTENDED DEFENSIVE CAMPAIGN",
        "A PLANETARY ASSAULT","AN EXTENDED SIEGE CAMPAIGN",
        "RELIEF OF ENGAGED FORCES","A RECONNAISSANCE RAID",
        "A DIVERSIONARY RAID","CONTAINMENT OF SECURITY FORCES",
        "DESTRUCTION OF A WATER FACTORY","DISABLING OF A WEAPONS FACTORY",
        "DESTRUCTION OF A FUEL DUMP","DESTRUCTION OF AN AMMO DUMP",
        "DISABLING OF A FIELD COM CENTER","","",
        "ELIMINATION OF GARRISON FORCES","DESTROYING STOLEN PROTOTYPES",
        "DESTRUCTION OF MECH FACILITIES","ELIMINATION OF SECURITY FORCES",
        "DESTRUCTION OF LANDING FACILITIES","CAPTURE OF AMMO AND MECH PARTS",
        "PARTICIPATING IN HOSTAGE RAID"
    };
    for (unsigned i=0;i<COMBAT_BRIEFING_MISSIONS;++i) combatMissionTitles[i]=titles[i];

    /* 2045,20AD. The briefing indexes the fixed-width rows directly.
     * The panel directories at 229C and 22AC point into these same rows. */
    static const char chassis[COMBAT_MECH_TEMPLATES][13]={
        "LOCUST      ","JENNER      ","PHOENIX HAWK","SHADOW HAWK ",
        "RIFLEMAN    ","WARHAMMER   ","MARAUDER    ","BATTLEMASTER"
    };
    static const char pilots[COMBAT_PILOT_NAMES][11]={
        "G. BRAVER ","ELLI GUJAR","KAREN BLAK","TARIS REN ","TJ        ",
        "D. SAJAK  ","PAM NORTH ","TARA ELLIS","A. MORRIS ","ILSA MARN ",
        "ARA       ","S. MILLER ","ROSE ARTZ ","JJ KITTER ","EMMA MEYER",
        "ERIN FALLS","A. CHU LAI","ZERA TITH ","CHANEY TI ","BOB TRUE  ",
        "TED HEGEL ","TIM SEERS ","Z. RODGERS","T.D. BENTE","T. RICH   ",
        "JOHN ZOE  ","KELLY T.  ","KINJI TSI ","BILLY CHOW","ALEX VEER ",
        "PETE RYAN ","B. HENDRIK","A. COOPER ","TRICKY NIK","KILLER    ",
        "R. TORSAK ","G. LOFALL ","DARC HORSE","JIM EAGLE ","TANK SMITH",
        "KEVIN CALL","J. HOLMAAS","NASTY BILL"
    };
    memcpy(mechTemplateNames,chassis,sizeof(chassis));
    memcpy(pilotDefinitionNames,pilots,sizeof(pilots));
    for (unsigned i=0;i<COMBAT_MECH_TEMPLATES;++i) mechTemplateNameDirectory[i]=mechTemplateNames[i];
    for (unsigned i=0;i<COMBAT_PILOT_NAMES;++i) pilotDefinitionNameDirectory[i]=pilotDefinitionNames[i];
}

/* 034E..059E. Preserve spaces that overwrite the previous panel. */
static void InitializeInspectionLabels(void)
{
    static const char *const pictures[COMBAT_MECH_TEMPLATES]={
        "loc.bmp","jen.bmp","pho.bmp","sha.bmp","rif.bmp","war.bmp","mar.bmp","bat.bmp"
    };
    static const char locations[COMBAT_BODY_LOCATIONS][3]={"LA","RA","LL","RL","CT","LT","RT","HD"};
    static const char conditions[6][11]={
        "FUNCTIONAL","LHT DAMAGE","MED DAMAGE","HVY DAMAGE","DAMAGED   ","DESTROYED "
    };
    static const char legend[2][25]={"Q - RETURN TO COCKPIT   ","C - GO TO COMMAND SCREEN"};
    static const char actuators[COMBAT_ACTUATORS][14]={
        " LA ACTUATOR:"," RA ACTUATOR:"," LL ACTUATOR:"," RL ACTUATOR:"
    };
    static const char systems[5][14]={
        "      ENGINE:","       GYROS:","     SENSORS:","LIFE SUPPORT:","  HEAT SINKS:"
    };
    static const uint16_t twoHit[3]={0,4,5},engine[4]={0,1,3,5},actuator[5]={0,1,2,3,5};
    for (unsigned i=0;i<COMBAT_MECH_TEMPLATES;++i) inspectionDamageBitmapFilenames[i]=pictures[i];
    memcpy(bodyLocationLabels,locations,sizeof(locations));
    memcpy(inspectionConditionLabels,conditions,sizeof(conditions));
    memcpy(inspectionLegendText,legend,sizeof(legend));
    memcpy(actuatorLabels,actuators,sizeof(actuators));
    memcpy(inspectionSubsystemLabels,systems,sizeof(systems));
    memcpy(twoHitSystemConditionLabelIndices,twoHit,sizeof(twoHit));
    memcpy(engineConditionLabelIndices,engine,sizeof(engine));
    memcpy(actuatorConditionLabelIndices,actuator,sizeof(actuator));
    memcpy(heatSinksOfText,"of",sizeof(heatSinksOfText));
    memcpy(jumpJetsText,"   JUMP JETS:",sizeof(jumpJetsText));
    memcpy(jumpJetsOfText,"of",sizeof(jumpJetsOfText));
    memcpy(inspectionWeaponHeading,"WPN    LOC  CONDITION",sizeof(inspectionWeaponHeading));
    memcpy(inspectionBlankWeaponRow,"              ",sizeof(inspectionBlankWeaponRow));
}

/* 1878 and 1AD8. Inspection and target diagrams have independent
 * anchors and rectangles. Keep all nine armour slots, including the
 * unused rectangle between the centre and side torso regions. */
static void InitializeDamageDiagrams(void)
{
    static const BtechHudGaugeAnchor origins[COMBAT_MECH_TEMPLATES]={
        {12,5},{164,5},{12,5},{12,5},{164,5},{164,5},{164,5},{12,5}
    };
    static const BtechScreenRectangle inspection[COMBAT_MECH_TEMPLATES][COMBAT_ARMOR_LOCATIONS]={
        [COMBAT_TEMPLATE_LOCUST]={
            {126,17,14,22},{30,17,14,22},{94,80,30,109},{46,62,29,127},
            {67,23,34,57},{0,0,0,0},{103,25,19,37},{42,24,24,37},{71,44,28,12}},
        [COMBAT_TEMPLATE_JENNER]={
            {287,35,16,32},{180,36,15,24},{264,67,22,116},{197,65,24,118},
            {215,21,50,42},{0,0,0,0},{267,34,16,32},{199,34,14,32},{217,44,42,28}},
        [COMBAT_TEMPLATE_PHOENIX_HAWK]={
            {126,45,18,75},{33,44,19,76},{104,95,18,97},{55,96,21,96},
            {75,14,27,112},{0,0,0,0},{103,13,22,82},{52,13,22,83},{79,25,21,19}},
        [COMBAT_TEMPLATE_SHADOW_HAWK]={
            {123,36,21,85},{29,36,20,85},{92,108,29,82},{51,104,30,86},
            {68,25,36,86},{0,0,0,0},{105,26,17,79},{50,26,19,79},{71,11,31,30}},
        [COMBAT_TEMPLATE_RIFLEMAN]={
            {279,26,26,119},{174,26,25,122},{249,93,36,99},{195,92,35,99},
            {228,22,23,100},{0,0,0,0},{251,20,27,70},{200,20,28,72},{228,51,25,11}},
        [COMBAT_TEMPLATE_WARHAMMER]={
            {276,40,17,61},{186,38,17,62},{248,102,36,86},{196,101,34,86},
            {220,28,37,72},{0,0,0,0},{258,37,15,59},{204,36,16,61},{225,28,27,27}},
        [COMBAT_TEMPLATE_MARAUDER]={
            {257,71,43,66},{180,71,38,66},{247,87,32,104},{201,89,31,102},
            {219,33,38,56},{0,0,0,0},{253,38,19,35},{205,38,17,35},{226,51,25,22}},
        [COMBAT_TEMPLATE_BATTLEMASTER]={
            {118,30,30,93},{23,29,30,93},{91,102,31,84},{44,102,31,84},
            {65,34,37,63},{0,0,0,0},{102,34,15,63},{48,35,17,67},{70,10,27,33}}
    };
    static const BtechHudGaugeAnchor anchors[COMBAT_MECH_TEMPLATES]={
        {67,34},{73,40},{68,32},{70,32},{69,30},{68,25},{69,32},{18,34}
    };
    static const BtechScreenRectangle target[COMBAT_MECH_TEMPLATES][COMBAT_ARMOR_LOCATIONS]={
        [COMBAT_TEMPLATE_LOCUST]={
            {105,37,3,6},{83,37,3,6},{98,48,7,33},{86,48,7,33},
            {91,37,9,15},{0,0,0,0},{101,38,3,9},{87,38,3,9},{93,41,5,2}},
        [COMBAT_TEMPLATE_JENNER]={
            {112,46,7,8},{83,46,7,8},{104,58,6,28},{92,58,6,28},
            {96,44,10,17},{0,0,0,0},{106,44,5,13},{91,44,5,13},{96,50,10,4}},
        [COMBAT_TEMPLATE_PHOENIX_HAWK]={
            {105,43,9,17},{79,43,9,18},{98,55,8,24},{87,55,8,24},
            {93,38,7,20},{0,0,0,0},{100,36,5,19},{88,36,5,19},{94,38,5,6}},
        [COMBAT_TEMPLATE_SHADOW_HAWK]={
            {108,39,6,18},{83,39,6,29},{98,54,10,25},{89,54,9,25},
            {94,38,9,20},{0,0,0,0},{101,36,7,23},{90,38,7,20},{96,35,5,6}},
        [COMBAT_TEMPLATE_RIFLEMAN]={
            {105,38,8,28},{80,38,8,28},{98,50,11,27},{84,50,11,27},
            {93,33,7,23},{0,0,0,0},{100,36,5,15},{88,36,5,15},{94,38,5,6}},
        [COMBAT_TEMPLATE_WARHAMMER]={
            {106,35,4,16},{82,35,4,16},{96,51,12,21},{84,51,12,21},
            {91,37,11,15},{0,0,0,0},{101,32,3,18},{86,32,5,18},{91,29,10,8}},
        [COMBAT_TEMPLATE_MARAUDER]={
            {105,47,8,16},{81,47,8,16},{99,52,8,27},{87,52,8,27},
            {93,36,8,17},{0,0,0,0},{101,40,4,11},{89,40,4,11},{94,43,6,5}},
        [COMBAT_TEMPLATE_BATTLEMASTER]={
            {56,41,6,23},{31,41,6,34},{48,57,7,24},{38,57,7,24},
            {43,46,7,14},{0,0,0,0},{50,37,5,19},{38,43,5,13},{44,38,5,8}}
    };
    memcpy(inspectionDiagramOrigins,origins,sizeof(origins));
    memcpy(inspectionDiagramRegions,inspection,sizeof(inspection));
    memcpy(targetDiagramAnchors,anchors,sizeof(anchors));
    memcpy(targetDiagramRegions,target,sizeof(target));
}

/* 0814,1D38,1D48. Each 6Ah record includes both firing banks and
 * all six placement slots, even after the stop index in the heavy layout. */
static void InitializeCockpitLayouts(void)
{
    static const char *const screens[COMBAT_COCKPIT_LAYOUTS]={"light.scr","medium.scr","heavy.scr"};
    static const uint16_t indices[COMBAT_MECH_TEMPLATES]={0,0,1,1,2,2,2,2};
    static const BtechCockpitLayout layouts[COMBAT_COCKPIT_LAYOUTS]={
        {
            {11,11,296,91},{120,117,72,67},{240,122,53,49},
            29,125,{198,183},{246,177},{299,171},
            {{36,92},{36,88},{33,84}},{{242,92},{241,88},{246,84}},
            {40,0,168,0},22,
            {{0,11,11},{2,11,73},{1,293,11},{3,277,73},{11,109,100},{4,122,11}}
        },
        {
            {9,0,300,102},{120,117,72,67},{240,122,53,49},
            29,125,{198,183},{246,177},{299,171},
            {{15,92},{15,88},{12,84}},{{263,92},{262,88},{267,84}},
            {40,0,111,0},4,
            {{5,9,0},{6,9,89},{7,296,0},{8,296,89},{11,109,100},{12,0,0}}
        },
        {
            {0,0,320,102},{120,117,72,67},{23,131,53,49},
            243,112,{198,183},{29,186},{82,135},
            {{0,92},{0,88},{0,84}},{{279,92},{278,88},{280,84}},
            {8,1,194,0},4,
            {{9,0,0},{10,293,0},{11,109,100},{12,0,0},{0,0,0},{0,0,0}}
        }
    };
    for (unsigned i=0;i<COMBAT_COCKPIT_LAYOUTS;++i) cockpitScreenFilenames[i]=screens[i];
    memcpy(mechCockpitLayoutIndices,indices,sizeof(indices));
    memcpy(cockpitLayouts,layouts,sizeof(layouts));
}

static void InitializeHud(void)
{
    /* 1F3C,1FA0. Each scheme is shared by inspection, orders, radar,
     * weapons, gauges and the target damage display, in that order. */
    static const BtechHudColourScheme schemes[COMBAT_HUD_COLOUR_SCHEMES]={
        {
            10,14,14,9,15,4, 14,12,{8,4,14,2,2},
            0,15,12,11,2,{10,14,12,4},
            15,0,4,10,10,9, 2,4,14,8, 9,7,2,4,4, 4,7,
            {1,9,14,4,0},{14,12},7,14,4,0
        },
        {
            10,14,14,10,14,12, 15,12,{0,4,11,15,15},
            0,0,2,3,11,{0,3,2,3},
            15,0,4,11,4,9, 11,4,15,0, 11,0,11,12,4, 4,15,
            {11,11,15,4,0},{11,11},15,11,4,0
        }
    };
    memcpy(hudColourSchemes,schemes,sizeof(schemes));

    /* 2004,23BE..2425. 240E starts one tick before zero. The first
     * range class is an empty string and the ammo placeholder is not. */
    static const char *const weapons[COMBAT_WEAPON_KINDS]={
        "S LAS","M LAS","L LAS","MG   ","PPC  ","AC/5 ","LRM5 ","SRM2 ","SRM4 ","SRM6 "
    };
    static const char lamps[4][2]={"S","G","E","L"};
    static const char *const ranges[COMBAT_RADAR_RANGE_LABELS]={" 500 M","1000 M","2000 M","4000 M"};
    static const char *const classes[4]={"","S","M","L"};
    for (unsigned i=0;i<COMBAT_WEAPON_KINDS;++i) weaponLabels[i]=weapons[i];
    memcpy(subsystemLampLabels,lamps,sizeof(lamps));
    subsystemLampColourTables=(BtechSubsystemLampColours){
        .tables={{{10,12,0},{11,4,0}},{{10,14,12,0},{11,15,4,0}}}
    };
    for (unsigned i=0;i<COMBAT_RADAR_RANGE_LABELS;++i) radarRangeLabels[i]=ranges[i];
    radarPreviousTick=UINT16_MAX;
    for (unsigned i=0;i<4;++i) weaponRangeClassLabels[i]=classes[i];
    energyAmmoPlaceholder="   ";
}

void BtechInitializeFreshCockpitOwners(void)
{
    InitializeBriefing();
    InitializeInspectionLabels();
    InitializeDamageDiagrams();
    InitializeCockpitLayouts();
    InitializeHud();
    memcpy(automaticWeaponsLabel,"AWS",sizeof(automaticWeaponsLabel));
    memcpy(reactorShutdownText,"FUSION REACTOR SHUT DOWN",sizeof(reactorShutdownText));
    memcpy(simulationText,"SIMULATION",sizeof(simulationText));
    memcpy(pausedText,"PAUSED",sizeof(pausedText));
    memcpy(retreatQuestionText,"DO YOU WANT TO",sizeof(retreatQuestionText));
    memcpy(retreatChoiceText,"RETREAT (Y/N)",sizeof(retreatChoiceText));

    /* Fresh BSS. Startup already owns the decimal field/target slot
     * overlap and both pages of the radar marker cache. */
    inspectionMechTemplate=NULL;
    inspectionMechState=NULL;
    savedLineColour=savedFillColour=savedCopySourcePage=savedDrawPage=0;
    savedTextBackground=savedTextForeground=savedPolygonFilled=savedPolygonClip=0;
    rememberedSensorTargetSlot=0;
    cachedJumpChargeGaugeLevel=cachedHeatGaugeLevel=unidentifiedField25=0;
    cockpitFullRedrawPending=0;
}
