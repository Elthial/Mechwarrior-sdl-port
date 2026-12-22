#include "mechwarrior/combat_world.h"
#include "mechwarrior/combat_resources.h"
#include "mechwarrior/combat_render.h"
#include "mechwarrior/combat_import.h"
#include "mechwarrior/combat_effects.h"
#include "mechwarrior/combat_damage.h"
#include "mechwarrior/combat_ballistics.h"
#include "mechwarrior/combat_projectiles.h"
#include "mechwarrior/combat_movement.h"
#include "mechwarrior/combat_navigation.h"
#include "mechwarrior/combat_tactics.h"
#include "mechwarrior/combat_installation.h"
#include <string.h>

BtechChassisResourceBases chassisResourceBases;
uint8_t boundaryMaskByCode[TACTICAL_BOUNDARY_CODES];
const uint16_t *activeSideRule;
uint16_t tacticalThreatUnitSlots[COMBAT_MECH_SLOTS],tacticalThreatHeadings[COMBAT_MECH_SLOTS];
int32_t unitDistancesToSpecialTarget[COMBAT_MECH_SLOTS];
uint16_t opposingSideFirstUnitSlots[2];
BtechScenarioSelectors scenarioSelectors;
BtechFormationPosition unitFormationPositions[8];
uint8_t terrainHeightGrid[TERRAIN_GRID_ROWS][TERRAIN_GRID_COLUMNS];
uint16_t terrainTileGridRowBases[4],terrainTileGridColumnBases[4];
char terrainVariantFilenameSuffixes[16][8],sceneChassisBankNames[8][16];
uint8_t sceneChassisResourcePresent[10];
char terrainWorldFilename[12],terrainGridFilename[12];
BtechPooledWorldObject pooledWorldObjects[COMBAT_POOLED_OBJECTS];
BtechWorldObjectPrefix *worldObjects[COMBAT_WORLD_OBJECTS];
BtechWorldObjectPrefix *selectedWorldObjects[COMBAT_SELECTED_WORLD_OBJECTS];
uint16_t selectedObjectCount;
uint8_t heapWorldObjectOwned[COMBAT_WORLD_OBJECTS];
BtechWorldObjectPrefix *cockpitWorldObjects[COMBAT_WORLD_OBJECTS];
uint16_t worldObjectCount,cockpitWorldObjectCount,distinctSceneMechChassisCount;
uint16_t beforeObjectListCallbackOffset,afterObjectListCallbackOffset;
BtechCameraContext cameraContexts[COMBAT_CAMERA_CONTEXTS];
BtechOrientationBasis cameraOrientationBasis;
uint16_t cameraReferenceVector[3];
BtechUnitBinding *playerUnitBinding;
BtechMechState *playerMechState;
BtechMechTemplate *playerMechTemplate;
BtechPooledWorldObject *playerPoseObject,*orderMapCameraObject,*specialTargetObject;
BtechPooledWorldObject *objectiveVisibilityObject;
BtechCameraContext *orderMapCameraContext,*playerPoseCameraContext;
uint16_t specialTargetDamageRemaining;
BtechResourceBank *shapeResourceBanks,initialShapeResourceBank;
BtechSurfaceBank surfaceResourceBank;
BtechEffectSequenceState effectSequences[COMBAT_EFFECT_SLOTS];
BtechBodyDestructionEmitter bodyDestructionEmitters[COMBAT_DESTRUCTION_EMITTER_SLOTS];
BtechBodyDamageEffect bodyDamageEffects[COMBAT_BODY_EFFECT_SLOTS];
uint16_t bodyDamageEffectResourceDeltas[COMBAT_BODY_EFFECT_FRAMES];
BtechBodyReferencePoint fallenBodyReferenceBanks[COMBAT_MECH_TEMPLATES][COMBAT_ARMOR_LOCATIONS];
BtechPosition3D bodyReferenceWorldPosition;
uint32_t jumpGroundHeight;
uint16_t unitMovementObstructionHistory[COMBAT_MECH_SLOTS];
uint16_t aiCandidateTargetSlot,aiCandidateDistance;
uint16_t hitLocationRows[ATTACK_ARCS][HIT_LOCATION_ROLLS],rangeHitModifiers[WEAPON_RANGE_BANDS];
int16_t avoidanceStepX,avoidanceStepY;
const BtechPosition3D *avoidancePosition;
const BtechWorldObjectPrefix *avoidanceOrientation;
uint16_t avoidanceHeadingOffsets[AVOIDANCE_TURNS];
int16_t avoidanceProbeSignsX[AVOIDANCE_PROBES],avoidanceProbeSignsY[AVOIDANCE_PROBES];
const int16_t *avoidanceProbeComponentsX[AVOIDANCE_PROBES],*avoidanceProbeComponentsY[AVOIDANCE_PROBES];
uint32_t unitDistances[COMBAT_MECH_SLOTS][COMBAT_MECH_SLOTS];
uint16_t beamHalfWidths[COMBAT_WEAPON_KINDS];
int16_t muzzleLateralOffsetsByBodyLocation[COMBAT_BODY_LOCATIONS];
BtechProjectileState projectiles[COMBAT_PROJECTILE_SLOTS];
BtechProjectileProfile projectileProfiles[COMBAT_PROJECTILE_PROFILES];
uint16_t projectileProfileIndicesByWeapon[COMBAT_WEAPON_KINDS],bodyLocationReferenceIndices[COMBAT_BODY_LOCATIONS];
int16_t missileClusterRowByWeapon[COMBAT_WEAPON_KINDS];
uint16_t missileClusterRows[COMBAT_MISSILE_CLUSTER_ROWS][COMBAT_MISSILE_CLUSTER_ROLLS];
uint8_t beamSlotOccupied[COMBAT_BEAM_SLOTS];
BtechShapeResource beamResources[COMBAT_BEAM_SLOTS];
BtechRenderEntry beamRenderEntries[COMBAT_BEAM_SLOTS];
uint16_t beamGeometry[COMBAT_BEAM_SLOTS][COMBAT_BEAM_VECTORS][3];
BtechHeapWorldObject beamWorldObjects[COMBAT_BEAM_SLOTS];
BtechRenderVariant ppcBeamVariant,laserBeamVariant;
static BtechRenderPrimitive ppcBeamPrimitive,laserBeamPrimitive;
static BtechRenderPolygon ppcBeamPolygons[2],laserBeamPolygons[2];
/* 27C2. Both beam styles reference the same two terminated lists. */
static const uint8_t beamVerticalTriangleIndices[]={1,2,3,POLYGON_VERTEX_LIST_END};
static const uint8_t beamHorizontalTriangleIndices[]={1,4,5,POLYGON_VERTEX_LIST_END};
uint16_t defaultEffectResourceDeltas[7],machineGunEffectResourceDeltas[3];
uint16_t *const effectResourceSequences[2]={defaultEffectResourceDeltas,machineGunEffectResourceDeltas};
uint16_t shapeResourceBankCount;
char resourceFilename[0x50];
BtechArchiveDescriptor *archiveDescriptors[RESOURCE_ARCHIVE_SLOTS],*selectedArchive;
uint8_t *archiveDestination;
uint16_t archiveRemainingBytes;
uint8_t archiveIoFlags,lzwInitialLiteralPending,lzwPhraseResumePending;
uint16_t lzwCodeWidth,lzwCodeWidthLimit,lzwNextFreeCode,lzwPacketBitOffset,lzwPacketBitLimit;
uint16_t lzwClearPending,lzwReverseReadOffset,lzwPreviousCode,lzwIncomingCode,lzwPhraseFirstByte;
uint8_t lzwPacketBytes[12];
BtechLzwReaderWorkspace *borrowedArchiveWorkspace;
uint8_t archiveStreamScratch[0x32];

/* 06DC, 07C4, 07E4. Tile rows advance before columns. */
static void InitializeWorldResources(void)
{
    static const char banks[COMBAT_MECH_TEMPLATES][16]={
        "locpck","jenpck","phapck","shapck","rifpck","hampck","marpck","bmapck"
    };
    static const char suffixes[16][8]={"0","1","2","3","4","5","6","7","8","9","10","11","12","13","14","15"};
    memcpy(sceneChassisBankNames,banks,sizeof(banks));
    memcpy(terrainVariantFilenameSuffixes,suffixes,sizeof(suffixes));
    for (unsigned tile=0;tile<TERRAIN_TILE_COUNT;++tile)
    {
        terrainTileGridRowBases[tile]=(tile%2)*TERRAIN_TILE_ROWS;
        terrainTileGridColumnBases[tile]=(tile/2)*TERRAIN_TILE_COLUMNS;
    }

    /* 0FC8..1177. Fallen reference points in armour order, including
     * both centre faces. Rifleman and Warhammer differ at the head. */
    static const BtechBodyReferencePoint fallen[COMBAT_MECH_TEMPLATES][COMBAT_ARMOR_LOCATIONS]={
        [COMBAT_TEMPLATE_LOCUST]={{-130,-115,-20},{130,-115,-20},{-90,-155,-220},{90,-155,-220},
            {0,-105,-90},{0,-105,-90},{0,-105,-90},{0,-105,-90},{0,30,-155}},
        [COMBAT_TEMPLATE_JENNER]={{-160,-380,-195},{160,-380,-195},{-80,-135,-125},{80,-135,-125},
            {0,-365,-195},{0,-365,-5},{0,-365,-5},{0,-365,-5},{0,-410,-5}},
        [COMBAT_TEMPLATE_PHOENIX_HAWK]={{-150,-305,-265},{150,-305,-265},{-65,-100,-220},{65,-100,-220},
            {0,-295,-240},{0,-295,-240},{0,-295,-240},{0,-295,-240},{0,-410,-260}},
        [COMBAT_TEMPLATE_SHADOW_HAWK]={{-150,-250,-245},{150,-250,-245},{-70,-100,-200},{70,-100,-200},
            {0,-300,-220},{0,-300,-220},{0,-300,-220},{0,-300,-220},{0,-425,-200}},
        [COMBAT_TEMPLATE_RIFLEMAN]={{-220,-425,-345},{220,-425,-345},{-75,-188,-300},{75,-188,-300},
            {0,-470,-345},{0,-470,-345},{0,-470,-345},{0,-470,-345},{0,-465,-250}},
        [COMBAT_TEMPLATE_WARHAMMER]={{-220,-425,-345},{220,-425,-345},{-75,-188,-300},{75,-188,-300},
            {0,-470,-345},{0,-470,-345},{0,-470,-345},{0,-470,-345},{0,-600,-274}},
        [COMBAT_TEMPLATE_MARAUDER]={{-255,0,-400},{255,0,-400},{-145,-140,-385},{145,-140,-385},
            {0,125,-170},{0,125,-170},{0,125,-170},{0,125,-170},{0,105,-250}},
        [COMBAT_TEMPLATE_BATTLEMASTER]={{-225,-510,-420},{225,-510,-420},{-90,-215,-385},{90,-215,-385},
            {0,-690,-350},{0,-690,-350},{0,-690,-350},{0,-690,-350},{0,-850,-335}}
    };
    memcpy(fallenBodyReferenceBanks,fallen,sizeof(fallen));

    /* 0E96, 0EA4 and 2342. The final resource delta is shared. */
    static const uint16_t ordinary[]={2,3,4,5,6,7,23},machineGun[]={8,9,23},damage[]={13,12,11,10};
    memcpy(defaultEffectResourceDeltas,ordinary,sizeof(ordinary));
    memcpy(machineGunEffectResourceDeltas,machineGun,sizeof(machineGun));
    memcpy(bodyDamageEffectResourceDeltas,damage,sizeof(damage));

    /* 27CA..2801. One primitive with two crossed triangles per variant. */
    for (unsigned style=0;style<2;++style)
    {
        BtechRenderVariant *variant=style?&laserBeamVariant:&ppcBeamVariant;
        BtechRenderPrimitive *primitive=style?&laserBeamPrimitive:&ppcBeamPrimitive;
        BtechRenderPolygon *polygons=style?laserBeamPolygons:ppcBeamPolygons;
        uint8_t colour=style?14:5;
        polygons[0]=(BtechRenderPolygon){POLYGON_FILLED,0,0,colour,colour,UINT8_MAX,beamVerticalTriangleIndices};
        polygons[1]=(BtechRenderPolygon){POLYGON_FILLED,0,0,colour,colour,UINT8_MAX,beamHorizontalTriangleIndices};
        *primitive=(BtechRenderPrimitive){1,RENDER_PRIMITIVE_POLYGON,.polygonPayload={2,polygons}};
        *variant=(BtechRenderVariant){1,primitive};
    }
    borrowedArchiveWorkspace=NULL;
}

static void InitializeWeaponTables(void)
{
    /* 0E6E, 232E. AC/5 and the four missile profiles share one directory. */
    static const BtechProjectileProfile profiles[COMBAT_PROJECTILE_PROFILES]={
        {60,COMBAT_WEAPON_AC5,57,0},{40,COMBAT_WEAPON_LRM5,67,1},
        {50,COMBAT_WEAPON_SRM2,28,1},{50,COMBAT_WEAPON_SRM4,28,1},{50,COMBAT_WEAPON_SRM6,28,1}
    };
    static const uint16_t profileIndices[]={UINT16_MAX,UINT16_MAX,UINT16_MAX,UINT16_MAX,UINT16_MAX,0,1,2,3,4};
    memcpy(projectileProfiles,profiles,sizeof(profiles));
    memcpy(projectileProfileIndicesByWeapon,profileIndices,sizeof(profileIndices));

    /* 234A, 235E. 5D82 adds two zero-based dice. Keep the unused final
     * WORD of each 18h-byte row and the original SRM2, SRM4, LRM5, SRM6 order. */
    static const int16_t clusterIndices[]={-1,-1,-1,-1,-1,-1,2,0,1,3};
    static const uint16_t clusters[COMBAT_MISSILE_CLUSTER_ROWS][COMBAT_MISSILE_CLUSTER_ROLLS]={
        {1,1,1,1,1,1,2,2,2,2,2,0},{1,2,2,2,2,3,3,3,3,4,4,0},
        {1,2,2,3,3,3,3,4,4,5,5,0},{2,2,3,3,4,4,4,5,5,6,6,0}
    };
    memcpy(missileClusterRowByWeapon,clusterIndices,sizeof(clusterIndices));
    memcpy(missileClusterRows,clusters,sizeof(clusters));

    /* 26BC, 2714. Armour locations include a separate rear centre face. */
    static const uint16_t locations[ATTACK_ARCS][HIT_LOCATION_ROLLS]={
        [ATTACK_ARC_FRONT]={4,1,1,3,7,4,6,2,0,0,8},
        [ATTACK_ARC_REAR] ={5,1,1,3,7,5,6,2,0,0,8},
        [ATTACK_ARC_LEFT] ={6,2,0,0,2,6,4,5,1,3,8},
        [ATTACK_ARC_RIGHT]={7,3,1,1,3,7,4,5,0,2,8}
    };
    static const uint16_t modifiers[]={6,2,4,6,12};
    memcpy(hitLocationRows,locations,sizeof(locations));
    memcpy(rangeHitModifiers,modifiers,sizeof(modifiers));

    /* 0EBC, 2302, 2802. The firing point uses the body index. */
    static const uint16_t references[]={0,1,2,3,4,6,7,8};
    static const int16_t muzzleOffsets[]={-500,500,-200,200,0,-200,200,0};
    static const uint16_t widths[]={30,50,80,0,100,0,0,0,0,0};
    memcpy(bodyLocationReferenceIndices,references,sizeof(references));
    memcpy(muzzleLateralOffsetsByBodyLocation,muzzleOffsets,sizeof(muzzleOffsets));
    memcpy(beamHalfWidths,widths,sizeof(widths));
}

static void InitializeAvoidanceProbes(void)
{
    /* 304E:2438..245D. 970C dereferences live step components. The
     * 1990 build moves 542A/542C to 546E/5470 without changing the probes. */
    static const uint16_t headings[AVOIDANCE_TURNS]={0,AVOIDANCE_CORRIDOR_ANGLE,(uint16_t)-AVOIDANCE_CORRIDOR_ANGLE};
    static const int16_t signsX[AVOIDANCE_PROBES]={1,-1,1,-1},signsY[AVOIDANCE_PROBES]={1,1,-1,-1};
    memcpy(avoidanceHeadingOffsets,headings,sizeof(headings));
    memcpy(avoidanceProbeSignsX,signsX,sizeof(signsX));
    memcpy(avoidanceProbeSignsY,signsY,sizeof(signsY));
    avoidanceProbeComponentsX[0]=avoidanceProbeComponentsX[3]=&avoidanceStepX;
    avoidanceProbeComponentsX[1]=avoidanceProbeComponentsX[2]=&avoidanceStepY;
    avoidanceProbeComponentsY[0]=avoidanceProbeComponentsY[3]=&avoidanceStepY;
    avoidanceProbeComponentsY[1]=avoidanceProbeComponentsY[2]=&avoidanceStepX;
}

/* EXEC/DFCE data projection only, not206D or a new game procedure. Clear
 * converted owners in the native4EDC..D5DF BSS interval; reload authored
 * scalars separately. Host bindings and campaign owners are untouched. */
void BtechInitializeFreshWorldOwners(void)
{
    /* 0EB6 and 2434. Boundary masks and first opposing unit by side. */
    static const uint8_t masks[]={1,2,4,8};
    memcpy(boundaryMaskByCode,masks,sizeof(masks));
    opposingSideFirstUnitSlots[0]=COMBAT_LANCE_SLOTS;
    opposingSideFirstUnitSlots[1]=0;
    InitializeWorldResources();
    InitializeWeaponTables();
    bodyReferenceWorldPosition=(BtechPosition3D){0};
    jumpGroundHeight=0;
    aiCandidateTargetSlot=aiCandidateDistance=0;
    InitializeAvoidanceProbes();
    avoidanceStepX=avoidanceStepY=0;avoidancePosition=NULL;avoidanceOrientation=NULL;
    activeSideRule=NULL;
    memset(unitDistancesToSpecialTarget,0,sizeof(unitDistancesToSpecialTarget));
    memset(tacticalThreatUnitSlots,0,sizeof(tacticalThreatUnitSlots));
    memset(tacticalThreatHeadings,0,sizeof(tacticalThreatHeadings));
    for (uint16_t slot=0;slot<COMBAT_MECH_SLOTS;++slot) unitMovementObstructionHistory[slot]=0;
    for (uint16_t slot=0;slot<COMBAT_PROJECTILE_SLOTS;++slot) projectiles[slot]=(BtechProjectileState){0};
    for (uint16_t row=0;row<COMBAT_MECH_SLOTS;++row)
        for (uint16_t column=0;column<COMBAT_MECH_SLOTS;++column) unitDistances[row][column]=0;
    for (uint16_t slot=0;slot<COMBAT_BEAM_SLOTS;++slot)
    {
        beamSlotOccupied[slot]=0;beamResources[slot]=(BtechShapeResource){0};
        beamRenderEntries[slot]=(BtechRenderEntry){0};beamWorldObjects[slot]=(BtechHeapWorldObject){0};
        for (uint16_t vector=0;vector<COMBAT_BEAM_VECTORS;++vector)
            for (uint16_t axis=0;axis<3;++axis) beamGeometry[slot][vector][axis]=0;
    }
    for (uint16_t slot=0;slot<COMBAT_BODY_EFFECT_SLOTS;++slot) bodyDamageEffects[slot]=(BtechBodyDamageEffect){0};
    for (uint16_t slot=0;slot<COMBAT_DESTRUCTION_EMITTER_SLOTS;++slot) bodyDestructionEmitters[slot]=(BtechBodyDestructionEmitter){0};
    for (uint16_t slot=0;slot<COMBAT_EFFECT_SLOTS;++slot) effectSequences[slot]=(BtechEffectSequenceState){0};
    for (uint16_t byte=0;byte<sizeof(archiveStreamScratch);++byte) archiveStreamScratch[byte]=0;
    scenarioSelectors=(BtechScenarioSelectors){0};
    for (uint16_t slot=0;slot<8;++slot)
        unitFormationPositions[slot]=(BtechFormationPosition){0};
    for (uint16_t slot=0;slot<TERRAIN_GRID_ROWS;++slot)
        for (uint16_t column=0;column<TERRAIN_GRID_COLUMNS;++column)
            terrainHeightGrid[slot][column]=0;
    for (uint16_t slot=0;slot<12;++slot)
        terrainWorldFilename[slot]=0;
    for (uint16_t slot=0;slot<12;++slot)
        terrainGridFilename[slot]=0;
    for (uint16_t slot=0;slot<COMBAT_POOLED_OBJECTS;++slot)
        pooledWorldObjects[slot]=(BtechPooledWorldObject){0};
    for (uint16_t slot=0;slot<COMBAT_WORLD_OBJECTS;++slot)
        worldObjects[slot]=NULL;
    for (uint16_t slot=0;slot<COMBAT_WORLD_OBJECTS;++slot)
        heapWorldObjectOwned[slot]=0;
    for (uint16_t slot=0;slot<COMBAT_WORLD_OBJECTS;++slot)
        cockpitWorldObjects[slot]=NULL;
    worldObjectCount=0;
    cockpitWorldObjectCount=0;
    distinctSceneMechChassisCount=0;
    for (uint16_t slot=0;slot<COMBAT_CAMERA_CONTEXTS;++slot)
        cameraContexts[slot]=(BtechCameraContext){0};
    cameraOrientationBasis=(BtechOrientationBasis){0};
    for (uint16_t slot=0;slot<3;++slot)
        cameraReferenceVector[slot]=0;
    playerUnitBinding=NULL;
    playerMechState=NULL;
    playerMechTemplate=NULL;
    playerPoseObject=NULL;
    orderMapCameraObject=NULL;
    specialTargetObject=NULL;
    objectiveVisibilityObject=NULL;
    orderMapCameraContext=NULL;
    playerPoseCameraContext=NULL;
    specialTargetDamageRemaining=0;
    for (uint16_t slot=0;slot<0x50;++slot)
        resourceFilename[slot]=0;
    for (uint16_t slot=0;slot<RESOURCE_ARCHIVE_SLOTS;++slot)
        archiveDescriptors[slot]=NULL;
    selectedArchive=NULL;
    archiveDestination=NULL;
    archiveRemainingBytes=0;
    archiveIoFlags=0;
    lzwInitialLiteralPending=0;
    lzwPhraseResumePending=0;
    lzwCodeWidth=0;
    lzwCodeWidthLimit=0;
    lzwNextFreeCode=0;
    lzwPacketBitOffset=0;
    lzwPacketBitLimit=0;
    lzwClearPending=0;
    lzwPreviousCode=0;
    lzwIncomingCode=0;
    lzwPhraseFirstByte=0;
    /* 06EC includes the two trailing bytes that survive a stage reset.
     * Both object callbacks start clear. The 4A9A packet starts filled with 0C. */
    memset(sceneChassisResourcePresent,0,sizeof(sceneChassisResourcePresent));
    beforeObjectListCallbackOffset=afterObjectListCallbackOffset=0;
    lzwReverseReadOffset=0;
    memset(lzwPacketBytes,0x0C,sizeof(lzwPacketBytes));
    chassisResourceBases=(BtechChassisResourceBases){0};
    surfaceResourceBank=(BtechSurfaceBank){0};
    initialShapeResourceBank=(BtechResourceBank){0};
    shapeResourceBanks=&initialShapeResourceBank;
    shapeResourceBankCount=1;
}
