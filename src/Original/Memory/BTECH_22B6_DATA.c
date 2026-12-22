#include "mechwarrior/combat_render.h"
#include "mechwarrior/combat_installation.h"
#include <string.h>

uint16_t headingRatioAngles[0x200];
uint16_t orientationCosines[0x801];
uint16_t coefficientAngles[0x402];
uint8_t vertexNearPlaneState[0xFF];
BtechGeometryCoordinateCache geometryViewX,geometryViewDepth,geometryViewZ;
BtechGeometryCoordinateCache geometryProjectedX,geometryProjectedY;
uint8_t polygonShadeDeltas[POLYGON_SHADE_CLASSES][POLYGON_SHADE_STEPS];
uint8_t polygonVertexIndices[POLYGON_VERTEX_INDEX_BYTES];
uint32_t wideScreenX[WIDE_POLYGON_VERTICES],wideScreenY[WIDE_POLYGON_VERTICES];
uint32_t widePolygonWorkX[WIDE_POLYGON_VERTICES],widePolygonWorkY[WIDE_POLYGON_VERTICES];

/* Reconstruct the three authored CS tables at fresh EXEC. This is a data
 * initializer, separate from the native lookup procedures at 0819..095A.
 * One step is pi/2048. Keep a Q30 quarter wave for the inverse lookups.
 * Q40 constants are round(sin(step)*2^40) and round((1-cos(step))*2^40).
 * The products fit in 61 bits and all shifts have nonnegative operands. */
static void InitializeAngleTables(void)
{
    enum { QUARTER=1024, RATIO_SCALE=512, UNIT=1<<30 };
    const int64_t sineStep=1686629052,cosineLoss=1293629,rounding=INT64_C(1)<<39;
    int64_t cosine=UNIT,sine=0;
    int32_t wave[QUARTER+1];
    for (unsigned angle=0;angle<QUARTER;++angle)
    {
        wave[angle]=(int32_t)cosine;
        int64_t loss=(sine*sineStep+cosine*cosineLoss+rounding)>>40;
        int64_t gain=(cosine*sineStep-sine*cosineLoss+rounding)>>40;
        cosine-=loss;
        sine+=gain;
    }
    wave[QUARTER]=0;

    /* 486D rounds down on BOTH sides of zero. Bias the negative half
     * before truncation to avoid a signed right shift. */
    for (unsigned angle=0;angle<=QUARTER;++angle)
    {
        orientationCosines[angle]=(uint16_t)(wave[angle]>>(30-ORIENTATION_FRACTION_BITS));
        orientationCosines[2*QUARTER-angle]=(uint16_t)(((UNIT-wave[angle])>>(30-ORIENTATION_FRACTION_BITS))
            -(1<<ORIENTATION_FRACTION_BITS));
    }

    /* 586F contains asin then acos, each with both endpoints. 6073
     * stops one ratio short of unity. Compare products before division. */
    uint16_t asinIndex=0,acosIndex=QUARTER,heading=0;
    for (unsigned ratio=0;ratio<=RATIO_SCALE;++ratio)
    {
        int32_t component=ratio*(UNIT/RATIO_SCALE);
        while (asinIndex<QUARTER && wave[QUARTER-asinIndex-1]<=component) ++asinIndex;
        while (acosIndex && wave[acosIndex]<component) --acosIndex;
        coefficientAngles[ratio]=asinIndex;
        coefficientAngles[RATIO_SCALE+1+ratio]=acosIndex;
        if (ratio==RATIO_SCALE) break;
        while ((int64_t)wave[QUARTER-heading-1]*RATIO_SCALE<=(int64_t)wave[heading+1]*ratio)
            ++heading;
        headingRatioAngles[ratio]=heading;
    }
}

void BtechInitializeFreshGeometryOwners(void)
{
    /* 312C..476C is writable CS scratch. Clear only on a new child. */
    memset(vertexNearPlaneState,0,sizeof(vertexNearPlaneState));
    geometryViewX=geometryViewDepth=geometryViewZ=(BtechGeometryCoordinateCache){0};
    geometryProjectedX=geometryProjectedY=(BtechGeometryCoordinateCache){0};
    memset(polygonVertexIndices,0,sizeof(polygonVertexIndices));
    memset(wideScreenX,0,sizeof(wideScreenX));
    memset(wideScreenY,0,sizeof(wideScreenY));
    memset(widePolygonWorkX,0,sizeof(widePolygonWorkX));
    memset(widePolygonWorkY,0,sizeof(widePolygonWorkY));

    /* 476D. Row four is asymmetric at steps 8..13. The renderer adds
     * the signed deltas to the colour with BYTE wrap. */
    static const int8_t shades[POLYGON_SHADE_CLASSES][POLYGON_SHADE_STEPS]={
        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
        {-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-1,-1,-1,-1,-1,-1, 0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1},
        {-3,-3,-3,-3,-3,-3,-3,-3,-2,-2,-2,-2,-1,-1,-1,-1, 0,0,0,0,1,1,1,1,2,2,2,2,2,2,2,2},
        {-4,-4,-4,-4,-4,-4,-3,-3,-3,-3,-2,-2,-2,-2,-1,-1, 0,0,1,1,1,1,2,2,2,2,3,3,3,3,3,3},
        {-5,-5,-5,-5,-5,-5,-4,-4,-3,-3,-2,-2,-1,-1,-1,-1, 0,0,1,1,2,2,3,3,3,3,4,4,4,4,4,4},
        {-6,-6,-6,-6,-6,-6,-5,-5,-4,-4,-3,-3,-2,-2,-1,-1, 0,0,1,1,2,2,3,3,4,4,5,5,5,5,5,5},
        {-7,-7,-7,-7,-7,-6,-6,-5,-4,-4,-3,-3,-2,-2,-1,-1, 0,0,1,1,2,2,3,3,4,5,5,6,6,6,6,6},
        {-8,-8,-8,-8,-8,-7,-7,-6,-5,-5,-4,-3,-3,-2,-1,-1, 0,0,1,2,2,3,4,4,5,6,6,7,7,7,7,7}
    };
    memcpy(polygonShadeDeltas,shades,sizeof(shades));
    InitializeAngleTables();
}
