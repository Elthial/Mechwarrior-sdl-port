#include "mechwarrior/combat_polygons.h"
#include "mechwarrior/combat_installation.h"
#include <string.h>

int16_t screenPolygonX[COMBAT_POLYGON_VERTEX_WORDS],screenPolygonY[COMBAT_POLYGON_VERTEX_WORDS];
int16_t polygonWorkX[COMBAT_POLYGON_VERTEX_WORDS],polygonWorkY[COMBAT_POLYGON_VERTEX_WORDS];
int16_t polygonOutlineX[COMBAT_POLYGON_VERTEX_WORDS],polygonOutlineY[COMBAT_POLYGON_VERTEX_WORDS];
uint16_t polygonVertexCount;
BtechPolygonSpan polygonSpanStorage[COMBAT_SCREEN_HEIGHT+1];
BtechPolygonSpan *polygonScanlineHeader;
uint16_t polygonMinimumYVertexByteOffset,polygonMaximumYVertexByteOffset;
uint16_t polygonFirstChainVertexCount,polygonSecondChainVertexCount;
uint16_t polygonChainEdgesRemaining,polygonChainVertexByteOffset,polygonSpanBoundaryByteOffset;
uint16_t polygonPreviousVertexX,polygonPreviousVertexY,polygonOutlineVertexCount;
uint8_t egaPolygonLeadingMasks[8],egaPolygonTrailingMasks[8],egaSpanHighColour,egaSpanLowColour;
uint16_t egaSpanRowsRemaining;
void (*graphicsFillPolygonSpans)(const BtechPolygonSpan *);
void (*graphicsDrawLine)(uint16_t,uint16_t,uint16_t,uint16_t,uint16_t);

/* 2EFC..2FED, 2FFC..331F, 3FD0..3FE5 and 4494..44A7. */
void BtechInitializeFreshPolygonOwners(void)
{
    polygonScanlineHeader=NULL;
    graphicsFillPolygonSpans=NULL;
    graphicsDrawLine=NULL;
    memset(screenPolygonX,0,sizeof(screenPolygonX));
    memset(screenPolygonY,0,sizeof(screenPolygonY));
    memset(polygonWorkX,0,sizeof(polygonWorkX));
    memset(polygonWorkY,0,sizeof(polygonWorkY));
    memset(polygonOutlineX,0,sizeof(polygonOutlineX));
    memset(polygonOutlineY,0,sizeof(polygonOutlineY));
    memset(polygonSpanStorage,0,sizeof(polygonSpanStorage));
    polygonVertexCount=polygonOutlineVertexCount=0;
    polygonMinimumYVertexByteOffset=polygonMaximumYVertexByteOffset=0;
    polygonFirstChainVertexCount=polygonSecondChainVertexCount=0;
    polygonChainEdgesRemaining=polygonChainVertexByteOffset=polygonSpanBoundaryByteOffset=0;
    polygonPreviousVertexX=polygonPreviousVertexY=0;
    for (unsigned bit=0;bit<8;++bit)
    {
        egaPolygonLeadingMasks[bit]=UINT8_MAX>>bit;
        egaPolygonTrailingMasks[bit]=(uint8_t)~egaPolygonLeadingMasks[bit];
    }
    egaSpanHighColour=egaSpanLowColour=0;
    egaSpanRowsRemaining=0;
}
