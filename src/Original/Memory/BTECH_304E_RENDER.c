#include "mechwarrior/combat_render.h"
#include "mechwarrior/combat_installation.h"

BtechCameraContext *activeCameraContext;
BtechPosition3D cameraReferencePosition,cameraRelativePosition,transformedViewPosition,projectionVectorScratch;
BtechProjectionRatio projectionRatio;
BtechOrientationBasis viewTransformBasis;
BtechOrientationBasis composedTransformBasis;
uint16_t cameraViewOrientation[3],transformedReferenceVector[3],viewVectorCoefficients[3];
uint16_t combatProjectionShift,nearClipDepth,combatProjectionUnit,objectProjectionScale;
uint32_t resourceScaledExtent,cameraDepthScratch;
uint8_t forceObjectScreenClip,projectionMode10,mirrorProjectionA,objectNeedsScreenClip,useViewBasisDirectly;
int16_t screenCentreA,screenCentreB;
const uint8_t *activeColourShadeClasses,*activePaletteRemap;
BtechOrientationBasis *activeRenderBasis;
uint16_t dotProductScratchHigh,dotProductScratchMiddle,dotProductScratchLow;
BtechDwordDivisionResult signedDivisionResult;
uint16_t selectionCount;
uint16_t selectionPointScreenX,selectionPointScreenY;
uint16_t selectionObjectListIndices[SELECTION_LIST_PREFIX];
uint32_t selectionMarkerPixels,selectionCapturedPixels,selectionPointBackground;
int16_t horizonPolygonX[4],horizonPolygonY[4];
uint8_t targetSelectionProbeActive;
const BtechShapeResource *activeRenderHeader;
const BtechRenderEntry *activeRenderEntry,*orderedRenderEntries[RENDER_ENTRY_PREFIX_CAPACITY];
const BtechRenderPrimitive *activePrimitiveRecord;
const BtechRenderVariant *activeVariant;
const uint16_t (*activeEntryGeometry)[3],(*renderGeometry)[3];
uint32_t renderEntryOrderingKeys[RENDER_ENTRY_PREFIX_CAPACITY];
uint8_t renderEntryVariants[RENDER_ENTRY_PREFIX_CAPACITY];
uint16_t resourceReferenceVector[3],transformedEntryVector[3];
uint16_t renderTransformedReference[3];
uint16_t projectionScaleMultiplier,renderGeometryVectorCount,resourceScaleShift;
uint8_t widePolygonCoordinates,useWordProductClipping,skipWordPolygonRenderer;
uint8_t polygonShadeClass;
uint8_t polygonHasNearClippedVertex;
uint16_t wordPolygonsRemaining;
uint8_t wordPolygonHasNearOutsideVertex;
uint16_t widePolygonsRemaining;

/* Fresh child only. The selection probe and projection multiplier
 * have nonzero initial values at 2816 and 2CE6. */
void BtechInitializeFreshRenderOwners(void)
{
    activeCameraContext=NULL;activeRenderBasis=NULL;
    polygonShadeClass=wordPolygonHasNearOutsideVertex=polygonHasNearClippedVertex=0;
    wordPolygonsRemaining=widePolygonsRemaining=0;
    activeRenderHeader=NULL;activeRenderEntry=NULL;activePrimitiveRecord=NULL;activeVariant=NULL;
    activeEntryGeometry=NULL;renderGeometry=NULL;
    for (uint16_t i=0;i<RENDER_ENTRY_PREFIX_CAPACITY;++i)
    {renderEntryOrderingKeys[i]=0;renderEntryVariants[i]=0;orderedRenderEntries[i]=NULL;}
    for (uint16_t i=0;i<3;++i) {resourceReferenceVector[i]=0;transformedEntryVector[i]=0;}
    for (uint16_t i=0;i<3;++i) renderTransformedReference[i]=0;
    projectionScaleMultiplier=0x100;renderGeometryVectorCount=0;
    resourceScaleShift=0;widePolygonCoordinates=0;useWordProductClipping=0;skipWordPolygonRenderer=0;
    activeColourShadeClasses=NULL;activePaletteRemap=NULL;
    cameraReferencePosition=(BtechPosition3D){0};cameraRelativePosition=(BtechPosition3D){0};
    transformedViewPosition=(BtechPosition3D){0};projectionVectorScratch=(BtechPosition3D){0};
    projectionRatio=(BtechProjectionRatio){0};viewTransformBasis=(BtechOrientationBasis){0};
    composedTransformBasis=(BtechOrientationBasis){0};
    for (uint16_t axis=0;axis<3;++axis)
    {cameraViewOrientation[axis]=0;transformedReferenceVector[axis]=0;viewVectorCoefficients[axis]=0;}
    combatProjectionShift=nearClipDepth=combatProjectionUnit=objectProjectionScale=0;
    resourceScaledExtent=0;cameraDepthScratch=0;
    forceObjectScreenClip=projectionMode10=mirrorProjectionA=0;
    objectNeedsScreenClip=useViewBasisDirectly=0;
    screenCentreA=screenCentreB=0;
    dotProductScratchHigh=dotProductScratchMiddle=dotProductScratchLow=0;
    signedDivisionResult=(BtechDwordDivisionResult){0};
    selectionCount=targetSelectionProbeActive=0;
    selectionPointScreenX=selectionPointScreenY=0;
    selectionMarkerPixels=0x03020100;
    selectionCapturedPixels=selectionPointBackground=0;
    for (unsigned i=0;i<SELECTION_LIST_PREFIX;++i) selectionObjectListIndices[i]=0;
    for (unsigned i=0;i<4;++i) horizonPolygonX[i]=horizonPolygonY[i]=0;
}
