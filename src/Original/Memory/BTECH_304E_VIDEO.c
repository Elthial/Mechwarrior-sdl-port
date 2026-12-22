#include "mechwarrior/combat_video.h"
#include "mechwarrior/combat_installation.h"
#include <string.h>

const uint8_t glyphTailMasks[8]={0xFF,0x80,0xC0,0xE0,0xF0,0xFF,0xFC,0xFE};
const char errorCardNotFound[]="card not found";

uint8_t textForegroundColour,textBackgroundColour,textTransparentBackground;
int16_t clipMinimumX,clipMaximumX,clipMinimumY,clipMaximumY;
uint8_t screenPolygonNeedsClip,drawPolygonFilled,egaBitmapEnabledPlanes;
uint8_t drawLineColour,drawFillColour;
uint16_t drawColourPattern,spanPrimaryPattern,spanSecondaryPattern,spanAlternationState;
uint8_t egaSpanLeadingMasks[8],egaSpanTrailingMasks[8],egaSpanPrimaryColour,egaSpanSecondaryColour;
uint8_t egaPixelBitMasks[8],egaLinePixelMask;
uint16_t egaLineRunLength,egaLineFractionStep,egaLineRemainingBeforeRun,egaLineFractionAccumulator;
void (*graphicsWritePixel)(uint16_t,uint16_t,uint16_t);
uint16_t (*graphicsReadPixel)(uint16_t,uint16_t);
void (*graphicsSetOverscanColour)(uint16_t);
void (*graphicsSwapScreenPages)(uint16_t);
void (*graphicsCopyScreenRectangle)(uint16_t,uint16_t,uint16_t,uint16_t);
BtechSolidSpan graphicsFillSolidSpan;
BtechAlternatingSpan graphicsFillAlternatingSpan;
BtechShapeSpanCallback shapeSpanCallback;
uint8_t ellipseLeftInsets[COMBAT_ELLIPSE_ROWS],ellipseBorderWidths[COMBAT_ELLIPSE_ROWS],ellipseInteriorWidths[COMBAT_ELLIPSE_ROWS];
uint16_t ellipsePageSelector;
uint16_t videoScratchPageSelector,backPageSelector,frontPageSelector;
uint16_t copySourcePageSelector,drawPageSelector;
uint8_t videoColourCount;
uint8_t pcjrTandyCompatible,combatRendererKind;
uint8_t textForegroundPattern,textBackgroundPattern,glyphTailMask;
uint16_t graphicsRowOffsets[COMBAT_SCREEN_HEIGHT];
uint16_t herculesDisplayRowOffsets[0x15C];
uint16_t palettePrimarySlots[COMBAT_PALETTE_SLOTS][COMBAT_PALETTE_WORDS];
uint16_t paletteSecondarySlots[COMBAT_PALETTE_SLOTS][COMBAT_PALETTE_WORDS];
uint16_t graphicsColourPatterns[COMBAT_PALETTE_SLOTS*COMBAT_PALETTE_WORDS];
uint8_t fontAdvanceWidths[COMBAT_FONT_SLOTS],combatFontHeights[COMBAT_FONT_SLOTS];
uint8_t fontFirstCharacters[COMBAT_FONT_SLOTS],fontCharacterCounts[COMBAT_FONT_SLOTS];
BtechFont fonts[COMBAT_FONT_SLOTS];
uint8_t *egaFontBuffer;
uint16_t egaFontChunkCounter;
uint8_t paletteSlotIds[COMBAT_PALETTE_SLOTS];
void (*graphicsDrawGlyph)(uint16_t,uint16_t,uint16_t,uint16_t);
uint16_t (*graphicsLoadFont)(BtechRuntimeStream *,uint16_t,uint8_t *);
uint16_t (*graphicsLoadPalette)(BtechRuntimeStream *,uint16_t);
void (*graphicsSelectPalette)(uint16_t);
uint8_t videoAdapterAllowedMask;
uint16_t bitmapRegistryCounts[COMBAT_BITMAP_LISTS];
BtechBitmapList *bitmapRegistryLists[COMBAT_BITMAP_LISTS],*promptBitmaps;
BtechBitmapList *pointPictures,*smallMechPictures,*strutPictures;
BtechBitmapList *cockpitPictures,*hudGlyphPictures,*inspectionDamagePictures;
uint8_t graphicsColourMode;
BtechLandscapeCameraColourRow landscapeCameraColourRows[COMBAT_HUD_COLOUR_SCHEMES][COMBAT_LANDSCAPES];
uint16_t landscapePaletteSlots[COMBAT_LANDSCAPES],playerCameraFillASuppressed;
uint16_t damagePaletteSlot;
uint32_t (*graphicsCaptureStorageSize)(uint16_t,uint16_t);
BtechScreenRectangleTransfer graphicsCaptureRectangle,graphicsRestoreRectangle;
BtechScreenRegionUpload graphicsUploadPackedScreenRegion;
void (*graphicsUploadAlternateScreenRegion)(void),(*graphicsPresentRectangle)(void);
uint16_t egaScreenUploadColumns,egaScreenUploadRowSkip,egaScreenUploadRowsRemaining;
uint8_t inspectionReloadPending;
uint16_t inspectionSetupComplete;
_Static_assert(sizeof(BtechLandscapeCameraColourRow)==0x1E,"Native landscape colour row");
uint32_t (*graphicsBitmapStorageSize)(const BtechBitmapList *,uint16_t *);
void (*graphicsPrepareBitmapList)(BtechBitmapList *,BtechResourceAllocation,uint32_t);
void (*graphicsDrawBitmap)(const BtechBitmap *,uint16_t,uint16_t);
uint16_t egaBitmapRoundedEndX,egaBitmapShiftPhase;
uint8_t egaBitmapClipSides;
uint16_t egaBitmapSourceRowSkip,egaBitmapDestinationRowSkip,egaBitmapPlaneStride;

void BtechInitializeFreshVideoOwners(void)
{
    /* 1E88. Desert, tropical and arctic rows in each HUD colour scheme. */
    static const BtechLandscapeCameraColourRow colours[COMBAT_HUD_COLOUR_SCHEMES][COMBAT_LANDSCAPES]={
        {
            {15,0,6,0,{2,0},15,10,{15,9,11,10,12},10,2,0,2,{2,0,12,0}},
            {9,0,2,0,{11,0},15,10,{15,9,11,10,12},10,11,0,11,{11,0,12,0}},
            {11,0,15,0,{9,0},8,10,{0,9,11,10,12},10,2,0,2,{2,0,12,0}}
        },{
            {15,0,4,0,{11,0},15,11,{3,3,3,3,0},0,11,0,1,{11,0,0,0}},
            {11,0,4,0,{15,0},15,11,{3,3,3,3,0},0,15,0,3,{15,0,0,0}},
            {11,0,15,0,{4,0},0,11,{1,1,1,1,2},0,4,0,2,{4,0,0,0}}
        }
    };
    memcpy(landscapeCameraColourRows,colours,sizeof(colours));
    memset(landscapePaletteSlots,0,sizeof(landscapePaletteSlots));
    damagePaletteSlot=0;
    playerCameraFillASuppressed=0;inspectionReloadPending=0;inspectionSetupComplete=0;

    /* 2E50. The viewport already covers the screen before mode selection. */
    textForegroundColour=textBackgroundColour=textTransparentBackground=0;
    clipMinimumX=clipMinimumY=0;
    clipMaximumX=COMBAT_SCREEN_WIDTH-1;
    clipMaximumY=COMBAT_SCREEN_HEIGHT-1;
    screenPolygonNeedsClip=0;
    drawPolygonFilled=1;
    drawLineColour=drawFillColour=0;
    egaBitmapEnabledPlanes=COMBAT_EGA_PLANE_MASK_ALL;
    videoScratchPageSelector=backPageSelector=frontPageSelector=0;
    copySourcePageSelector=drawPageSelector=0;
    pcjrTandyCompatible=graphicsColourMode=videoColourCount=0;
    combatRendererKind=COMBAT_VIDEO_AUTO;
    drawColourPattern=spanPrimaryPattern=spanSecondaryPattern=spanAlternationState=0;
    textForegroundPattern=textBackgroundPattern=0;

    /* 2E84..2EFB. No default font for an early fatal message. */
    for (unsigned slot=0;slot<COMBAT_FONT_SLOTS;++slot)
    {
        fonts[slot]=(BtechFont){0};
        fontAdvanceWidths[slot]=combatFontHeights[slot]=0;
        fontFirstCharacters[slot]=fontCharacterCounts[slot]=0;
    }
    memset(graphicsRowOffsets,0,sizeof(graphicsRowOffsets));
    memset(herculesDisplayRowOffsets,0,sizeof(herculesDisplayRowOffsets));
    memset(paletteSlotIds,0,sizeof(paletteSlotIds));
    memset(palettePrimarySlots,0,sizeof(palettePrimarySlots));
    memset(paletteSecondarySlots,0,sizeof(paletteSecondarySlots));
    memset(graphicsColourPatterns,0,sizeof(graphicsColourPatterns));

    /* 3F34. Only the glyph RETF has a pre-install typed entry. Discard
     * every old adapter binding, including capture and restore. */
    graphicsDrawGlyph=BtechGraphicsNoOperation;
    graphicsLoadFont=NULL;graphicsLoadPalette=NULL;graphicsSelectPalette=NULL;
    graphicsBitmapStorageSize=NULL;graphicsPrepareBitmapList=NULL;graphicsDrawBitmap=NULL;
    graphicsCaptureStorageSize=NULL;graphicsCaptureRectangle=NULL;graphicsRestoreRectangle=NULL;
    graphicsUploadPackedScreenRegion=NULL;graphicsUploadAlternateScreenRegion=NULL;
    graphicsPresentRectangle=NULL;
    graphicsWritePixel=NULL;graphicsReadPixel=NULL;graphicsSetOverscanColour=NULL;
    graphicsCopyScreenRectangle=NULL;graphicsSwapScreenPages=NULL;
    graphicsFillSolidSpan=NULL;graphicsFillAlternatingSpan=NULL;
    shapeSpanCallback=(BtechShapeSpanCallback){0};
    videoAdapterAllowedMask=UINT8_MAX;

    /* 401C, 46D2, 4702. The two EGA edge tables are separate from the
     * polygon masks, even though they have the same initial values. */
    ellipsePageSelector=0;
    memset(ellipseLeftInsets,0,sizeof(ellipseLeftInsets));
    memset(ellipseBorderWidths,0,sizeof(ellipseBorderWidths));
    memset(ellipseInteriorWidths,0,sizeof(ellipseInteriorWidths));
    glyphTailMask=0;
    for (unsigned bit=0;bit<8;++bit)
    {
        egaPixelBitMasks[bit]=0x80u>>bit;
        egaSpanLeadingMasks[bit]=UINT8_MAX>>bit;
        egaSpanTrailingMasks[bit]=(uint8_t)~egaSpanLeadingMasks[bit];
    }
    egaLinePixelMask=0;
    egaLineRunLength=egaLineFractionStep=egaLineRemainingBeforeRun=egaLineFractionAccumulator=0;
    egaBitmapRoundedEndX=egaBitmapShiftPhase=egaBitmapClipSides=0;
    egaBitmapSourceRowSkip=egaBitmapDestinationRowSkip=egaBitmapPlaneStride=0;
    egaSpanPrimaryColour=egaSpanSecondaryColour=0;
    egaFontBuffer=NULL;egaFontChunkCounter=0;
    egaScreenUploadColumns=egaScreenUploadRowSkip=egaScreenUploadRowsRemaining=0;

    for (unsigned slot=0;slot<COMBAT_BITMAP_LISTS;++slot)
    {bitmapRegistryCounts[slot]=0;bitmapRegistryLists[slot]=NULL;}
    promptBitmaps=pointPictures=smallMechPictures=strutPictures=NULL;
    cockpitPictures=hudGlyphPictures=inspectionDamagePictures=NULL;
}
