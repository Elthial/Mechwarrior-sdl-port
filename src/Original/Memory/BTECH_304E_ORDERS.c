#include "mechwarrior/combat_orders.h"
#include "mechwarrior/combat_installation.h"
#include <string.h>

BtechResourceAllocation orderPanelCaptureBuffer;
uint16_t lanceOrderPanelTextX[3];
uint8_t orderScreenFullRedrawPending;
uint16_t previousOrderHighlightPanel,previousOrderHighlightRow;
uint32_t orderMapPositionMask;
BtechUnitControlState *lanceOrderControls[ORDER_WINGMATE_PANELS];
int16_t orderSelectionFirstRows[ORDER_SELECTION_CLASSES],orderSelectionLastRows[ORDER_SELECTION_CLASSES];
int16_t orderNavigationPanelDeltas[ORDER_NAVIGATION_CODES],orderNavigationRowDeltas[ORDER_NAVIGATION_CODES];
const char *orderLabels[ORDER_LABELS],*tacticalOrderLabels[ORDER_TACTICAL_LABELS];
const char *orderDamageLabels[ORDER_DAMAGE_LABELS],*orderEquipmentWeaponLabels[COMBAT_WEAPON_KINDS];
const char *orderWeaponHeading,*orderOfText,*orderColon,*orderSelectionHeading;
const char *orderLocationText,*orderBaseText,*orderDamageText,*orderWeaponsText;
uint16_t orderDisplayIndices[ORDER_DISPLAY_CODES];
uint16_t orderEngineConditionColours[2][4],orderSystemConditionColours[2][4];
uint16_t mountedWeaponCountsByKind[COMBAT_WEAPON_KINDS],operationalWeaponCountsByKind[COMBAT_WEAPON_KINDS];
uint16_t orderMapScaleIndex,selectedLanceOrderPanel,selectedOrderPanelRow;
uint16_t orderPanelMode,orderActionSelection,pendingOrderCommand;
uint16_t orderDestinationRepeatCountdown,previousOrderMapScaleIndex,previousOrderNavigationKey;
uint8_t orderMapScaleShifts[ORDER_MAP_SCALE_COUNT];
uint8_t orderMapMarkerMasks[ORDER_MAP_MARKER_STYLES][ORDER_MAP_MARKER_WIDTH][ORDER_MAP_MARKER_WIDTH];
BtechPosition3D combatWorldBoundaryCorners[2];
int16_t unitOrderMapScreenX[COMBAT_MECH_SLOTS],unitOrderMapScreenY[COMBAT_MECH_SLOTS];

/* 010C..030D. The command panel has its own padded abbreviations.
 * The cockpit uses a different width and spelling for the same weapons. */
static void InitializeOrderLabels(void)
{
    static const char *const commands[ORDER_LABELS]={
        "ACT ON OWN   ","AMBUSH       ","DEFEND       ","ATTACK ENEMY ",
        "MOVE (ATTACK)","MOVE (AVOID) ","RETREATED    "
    };
    static const char *const tactics[ORDER_TACTICAL_LABELS]={
        "UNENGAGED    ","AVOIDING     ","CHARGING     ","TRACKING     ","FLEEING      ",
        "WANDERING    ","CHARGING BASE","DEFENDING    ","RETREATING   "
    };
    static const char *const damage[ORDER_DAMAGE_LABELS]={
        "DAMAGE STATUS","  EXTERNAL","  INTERNAL","   ENGINE","    GYRO","   SENSORS","  L SUPPORT"
    };
    static const char *const weapons[COMBAT_WEAPON_KINDS]={
        "SLAS","MLAS","LLAS","  MG"," PPC"," AC5","LRM5","SRM2","SRM4","SRM6"
    };
    static const uint16_t display[ORDER_DISPLAY_CODES]={0,1,2,3,4,5,3,5,3,3,2};
    for (unsigned i=0;i<ORDER_LABELS;++i) orderLabels[i]=commands[i];
    for (unsigned i=0;i<ORDER_TACTICAL_LABELS;++i) tacticalOrderLabels[i]=tactics[i];
    for (unsigned i=0;i<ORDER_DAMAGE_LABELS;++i) orderDamageLabels[i]=damage[i];
    for (unsigned i=0;i<COMBAT_WEAPON_KINDS;++i) orderEquipmentWeaponLabels[i]=weapons[i];
    memcpy(orderDisplayIndices,display,sizeof(display));
    orderWeaponHeading="WEAPON STATUS";
    orderOfText="OF";
    orderColon=":";
    orderSelectionHeading="SELECT ORDER:";
    orderLocationText="LOCATION    ";
    orderBaseText="BASE        ";
    orderDamageText="DAMAGE";
    orderWeaponsText="WEAPONS";
}

void BtechInitializeFreshOrderOwners(void)
{
    /* 0088..00C5. Direction masks index the signed steps directly. */
    static const uint8_t shifts[ORDER_MAP_SCALE_COUNT]={14,15,16};
    static const uint16_t panelX[ORDER_WINGMATE_PANELS]={16,121,228};
    static const int16_t first[ORDER_SELECTION_CLASSES]={3,1},last[ORDER_SELECTION_CLASSES]={6,6};
    static const int16_t panels[ORDER_NAVIGATION_CODES]={0,0,0,0,-1,-1,-1,0,1,1,1};
    static const int16_t rows[ORDER_NAVIGATION_CODES]={0,-1,1,0,0,-1,1,0,0,-1,1};
    memcpy(orderMapScaleShifts,shifts,sizeof(shifts));
    memcpy(lanceOrderPanelTextX,panelX,sizeof(panelX));
    memcpy(orderSelectionFirstRows,first,sizeof(first));
    memcpy(orderSelectionLastRows,last,sizeof(last));
    memcpy(orderNavigationPanelDeltas,panels,sizeof(panels));
    memcpy(orderNavigationRowDeltas,rows,sizeof(rows));

    /* 00E8. The first subscript within each marker is X. */
    static const uint8_t markers[ORDER_MAP_MARKER_STYLES][ORDER_MAP_MARKER_WIDTH][ORDER_MAP_MARKER_WIDTH]={
        {{1,1,1},{1,1,1},{1,1,1}},
        {{1,1,1},{0,1,0},{1,1,1}},
        {{1,0,1},{1,1,1},{1,0,1}},
        {{0,1,0},{1,1,1},{0,1,0}}
    };
    memcpy(orderMapMarkerMasks,markers,sizeof(markers));
    InitializeOrderLabels();

    /* 030E,031E,0336. Map corners use signed world coordinates stored as DWORDs. */
    static const uint16_t engine[2][4]={{2,14,4,8},{15,11,4,0}};
    static const uint16_t systems[2][4]={{2,4,8,0},{15,4,0,0}};
    memcpy(orderEngineConditionColours,engine,sizeof(engine));
    memcpy(orderSystemConditionColours,systems,sizeof(systems));
    combatWorldBoundaryCorners[0]=(BtechPosition3D){(uint32_t)-44160,24000,0};
    combatWorldBoundaryCorners[1]=(BtechPosition3D){44160,(uint32_t)-24000,0};

    /* 4EEC..4F59. Only a fresh child gets the CRT clear. The panel
     * setup at 17FB:0040 leaves some of this state live on re-entry. */
    orderPanelCaptureBuffer=(BtechResourceAllocation){0};
    for (unsigned panel=0;panel<ORDER_WINGMATE_PANELS;++panel) lanceOrderControls[panel]=NULL;
    memset(mountedWeaponCountsByKind,0,sizeof(mountedWeaponCountsByKind));
    memset(operationalWeaponCountsByKind,0,sizeof(operationalWeaponCountsByKind));
    memset(unitOrderMapScreenX,0,sizeof(unitOrderMapScreenX));
    memset(unitOrderMapScreenY,0,sizeof(unitOrderMapScreenY));
    orderScreenFullRedrawPending=0;
    previousOrderHighlightPanel=previousOrderHighlightRow=0;
    orderMapPositionMask=0;
    orderMapScaleIndex=selectedLanceOrderPanel=selectedOrderPanelRow=0;
    orderPanelMode=orderActionSelection=pendingOrderCommand=0;
    orderDestinationRepeatCountdown=previousOrderMapScaleIndex=previousOrderNavigationKey=0;
}
