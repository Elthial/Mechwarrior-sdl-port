#include "mechwarrior/port_diagnostics.h"
#include "mechwarrior/ega_campaign.h"
#include <stddef.h>
#include <string.h>

/* MW_EGA CS/DS 0800 owns these recovered globals and tables. Ordinary game
 * access uses their names, not a synthetic segment pointer or WORD adapter. */
uint16_t egaDisplayPage;
uint16_t egaDrawPage;
uint16_t scanlineOffsets[0x00C8];
uint16_t xByteOffsets[0x0140];
uint8_t xPixelMasks[0x0140];
uint16_t spriteWidth;
uint16_t spriteRowsRemaining;
uint16_t glyphX;
uint16_t glyphY;
uint16_t characterCode;
uint8_t glyphForeground;
uint8_t glyphBackground;
uint8_t glyphBitOffset;
uint16_t selectedFontHeight;
uint16_t selectedGlyphAdvance;
uint16_t selectedFontBitmapOffset;
uint16_t rectangleX, rectangleY, rectangleWidth, rectangleHeight;
uint16_t rectangleColour, firstByteWidth, lastByteWidth;
uint8_t firstByteMask, lastByteMask;
uint8_t rectangleLeadingMasks[EGA_PIXELS_PER_BYTE + 1], rectangleTrailingMasks[EGA_PIXELS_PER_BYTE + 1];
uint16_t copyRectangleX, copyRectangleY, copyRectangleWidth, copyRectangleHeight;
uint8_t egaLineColour;
uint16_t egaCurrentX,currentY,egaFinalX,egaFinalY;
uint16_t textStartX;
uint16_t textCurrentY;
uint8_t egaTextColour;
uint16_t textExtraLeading;
uint16_t fontReadBufferOffset;
uint16_t fontFileHandle;
char smallFontFilename[0x001A];
char largeFontFilename[0x0015];
uint8_t fontBitmapStorage[0x057B];
uint16_t selectedFontIndex;
uint16_t egaFontHeights[0x0005];
uint16_t fontAdvances[0x0005];
uint16_t fontBitmapOffsets[0x0005];

/* Four unused bytes between the character word and its colours. */
static uint8_t glyphPadding[4];
uint8_t defaultPaletteCodes[EGA_PALETTE_ENTRIES];
uint8_t alternatePaletteCodes[EGA_PALETTE_ENTRIES];

/* Representation bridge only: binary IO and out-of-table native offsets must
 * see the same canonical objects as direct assignments. WORDs are projected
 * little-endian explicitly, independent of host alignment or byte order.
 * This table owns no state and is not an additional game procedure. */
typedef struct
{
    uint16_t offset;
    uint32_t byteCount;
    uint8_t *bytes;
    uint16_t *words;
} EgaOverlayByteSpan;
static const EgaOverlayByteSpan overlayByteSpans[] =
{
    { 0x0058, 0x0002, NULL, &egaDisplayPage },
    { 0x005A, 0x0002, NULL, &egaDrawPage },
    { 0x00A3, 0x0190, NULL, scanlineOffsets },
    { 0x0281, 0x0280, NULL, xByteOffsets },
    { 0x0501, 0x0140, xPixelMasks, NULL },
    { 0x06B1, 0x0002, NULL, &spriteWidth },
    { 0x06B3, 0x0002, NULL, &spriteRowsRemaining },
    { 0x0778, 0x0002, NULL, &glyphX },
    { 0x077A, 0x0002, NULL, &glyphY },
    { 0x077C, 0x0002, NULL, &characterCode },
    { 0x077E, 4, glyphPadding, NULL },
    { 0x0782, 0x0001, &glyphForeground, NULL },
    { 0x0783, 0x0001, &glyphBackground, NULL },
    { 0x0784, 0x0001, &glyphBitOffset, NULL },
    { 0x0785, 0x0002, NULL, &selectedFontHeight },
    { 0x0787, 0x0002, NULL, &selectedGlyphAdvance },
    { 0x0789, 0x0002, NULL, &selectedFontBitmapOffset },
    { 0x089E, 2, NULL, &rectangleX }, { 0x08A0, 2, NULL, &rectangleY },
    { 0x08A2, 2, NULL, &rectangleWidth }, { 0x08A4, 2, NULL, &rectangleHeight },
    { 0x08A6, 2, NULL, &rectangleColour },
    { 0x08A8, 1, &firstByteMask, NULL }, { 0x08A9, 1, &lastByteMask, NULL },
    { 0x08AA, 2, NULL, &firstByteWidth }, { 0x08AC, 2, NULL, &lastByteWidth },
    { 0x08AE, sizeof(rectangleLeadingMasks), rectangleLeadingMasks, NULL },
    { 0x08B7, sizeof(rectangleTrailingMasks), rectangleTrailingMasks, NULL },
    { 0x09BB, 0x0002, NULL, &textStartX },
    { 0x09BD, 0x0002, NULL, &textCurrentY },
    { 0x09BF, 0x0001, &egaTextColour, NULL },
    { 0x09C0, 0x0002, NULL, &textExtraLeading },
    { 0x0AD0, 0x0002, NULL, &fontReadBufferOffset },
    { 0x0AD2, 0x0002, NULL, &fontFileHandle },
    { 0x0AD4, 0x001A, (uint8_t *)smallFontFilename, NULL },
    { 0x0AEE, 0x0015, (uint8_t *)largeFontFilename, NULL },
    { 0x0B03, 0x057B, fontBitmapStorage, NULL },
    { 0x10CF, 0x0002, NULL, &selectedFontIndex },
    { 0x10D1, 0x000A, NULL, egaFontHeights },
    { 0x10DB, 0x000A, NULL, fontAdvances },
    { 0x10E5, 0x000A, NULL, fontBitmapOffsets },
    { 0x1114, 2, NULL, &copyRectangleX }, { 0x1116, 2, NULL, &copyRectangleY },
    { 0x1118, 2, NULL, &copyRectangleWidth }, { 0x111A, 2, NULL, &copyRectangleHeight },
    { 0x1206, 1, &egaLineColour, NULL },
    { 0x1207, 2, NULL, &egaCurrentX },{ 0x1209, 2, NULL, &currentY },
    { 0x120B, 2, NULL, &egaFinalX },{ 0x120D, 2, NULL, &egaFinalY },
    { 0x13AC, EGA_PALETTE_ENTRIES, defaultPaletteCodes, NULL },
    { 0x13BD, EGA_PALETTE_ENTRIES, alternatePaletteCodes, NULL },
};

/* A fresh 0800 overlay on each campaign entry. Mode setup (003D), scanline
 * generation (0233) and the two DOS font reads (107E) are separate calls. */
void EgaInitializeOverlay(void)
{
    static const uint8_t defaultCodes[EGA_PALETTE_ENTRIES] = {
        0x05,0x00,0x17,0x07,0x10,0x13,0x11,0x01,0x14,0x04,0x12,0x03,0x02,0x16,0x06,0x15,0x00
    };
    static const uint8_t alternateCodes[EGA_PALETTE_ENTRIES] = {
        0x00,0x10,0x17,0x03,0x15,0x05,0x07,0x13,0x07,0x07,0x13,0x17,0x07,0x07,0x07,0x07,0x00
    };
    static const uint16_t fontSizes[] = { 6, 8, 8, 8, 8 };
    static const uint16_t bitmaps[] = {
        EGA_SMALL_FONT_BITMAP, EGA_LARGE_FONT_BITMAP - 2, EGA_LARGE_FONT_BITMAP - 1,
        EGA_LARGE_FONT_BITMAP, EGA_FONT_DATA_END - 1
    };
    static const char smallNames[] = "6X6.FNT\0" "88C64.FNT\0" "8X8.FNT";
    static const char largeNames[] = "FOX88.FNT\0" "PROM88.FNT";

    /* Clear the writable overlay, including scratch fields reused after combat.
     * Adapter registers, callbacks and video memory belong to the hardware. */
    for (size_t i = 0; i < sizeof(overlayByteSpans) / sizeof(overlayByteSpans[0]); ++i)
    {
        const EgaOverlayByteSpan *span = &overlayByteSpans[i];
        if (span->words) memset(span->words, 0, span->byteCount);
        else memset(span->bytes, 0, span->byteCount);
    }

    egaDisplayPage = EGA_FIRST_PAGE_SELECTOR;
    egaDrawPage = EGA_SECOND_PAGE_SELECTOR;
    /* 0281 and 0501 are precomputed in the overlay, unlike the row table. */
    for (uint16_t x = 0; x < EGA_COLUMNS; ++x)
    {
        xByteOffsets[x] = x >> EGA_PIXEL_BYTE_SHIFT;
        xPixelMasks[x] = (uint8_t)(EGA_BYTE_HIGH_BIT >> (x & EGA_BYTE_LAST_BIT));
    }
    /* 08C7 masks the indices to 0..7, but each table has a ninth byte. */
    for (unsigned bit = 0; bit <= EGA_PIXELS_PER_BYTE; ++bit)
    {
        rectangleLeadingMasks[bit] = (uint8_t)(0xFF >> bit);
        rectangleTrailingMasks[bit] = (uint8_t)~rectangleLeadingMasks[bit];
    }

    /* 0AD4/0AEE hold consecutive NUL-terminated names. Only the first name
     * in each group is opened. All five slots share the same bitmap storage. */
    memcpy(smallFontFilename, smallNames, sizeof(smallNames));
    memcpy(largeFontFilename, largeNames, sizeof(largeNames));
    memcpy(egaFontHeights, fontSizes, sizeof(fontSizes));
    memcpy(fontAdvances, fontSizes, sizeof(fontSizes));
    memcpy(fontBitmapOffsets, bitmaps, sizeof(bitmaps));
    selectedFontHeight = egaFontHeights[0];
    selectedGlyphAdvance = fontAdvances[0];
    selectedFontBitmapOffset = fontBitmapOffsets[0];

    memcpy(defaultPaletteCodes, defaultCodes, sizeof(defaultCodes));
    memcpy(alternatePaletteCodes, alternateCodes, sizeof(alternateCodes));
}

uint8_t EgaReadOverlayByte(uint16_t offset)
{
    for (size_t spanIndex = 0; spanIndex < sizeof(overlayByteSpans) / sizeof(overlayByteSpans[0]); ++spanIndex)
    {
        const EgaOverlayByteSpan *span = &overlayByteSpans[spanIndex];
        if (offset < span->offset || (uint32_t)offset - span->offset >= span->byteCount) continue;
        uint16_t relativeOffset = offset - span->offset;
        if (span->words != NULL)
            return (uint8_t)(span->words[relativeOffset / 2] >> ((relativeOffset & 1) * 8));
        return span->bytes[relativeOffset];
    }
    /* Unchecked lookups can reach instructions adjoining the tables. Keep
     * only the observed data aliases, in the byte order the 8086 reads. */
    static const struct
    {
        uint16_t start;
        uint8_t count;
        uint8_t bytes[8];
    } adjacentReads[] = {
        { 0x0233, 2, { 0xB9,0xC8 } },  /* row 200 */
        { 0x0641, 2, { 0xD1,0xE3 } },  /* pixel masks 320 and 321 */
        /* Font indices 7B59..7B5B read live heights at 0783..0788 first. */
        { 0x078D, 6, { 0x01,0x72, 0x08,0xB8, 0x00,0x00 } }, /* advances */
        { 0x0797, 6, { 0x43,0xA3, 0x78,0x07, 0x89,0x1E } }, /* bitmap offsets */
        { 0x1081, 8, { 0xBA,0xD4,0x0A,0xE8,0x0F,0x00,0x72,0x0C } }, /* font 4, space */
        { 0x10EF, 2, { 0x89,0x36 } }   /* font 5 bitmap offset */
    };
    for (size_t i = 0; i < sizeof(adjacentReads) / sizeof(adjacentReads[0]); ++i)
    {
        uint16_t index = (uint16_t)(offset - adjacentReads[i].start);
        if (index < adjacentReads[i].count) return adjacentReads[i].bytes[index];
    }
    if (offset >= 0x13DF) return 0; /* Zero-fill beyond the overlay image. */
    MW_PORT_FAILSAFE("Unrecovered EGA instruction byte read as data.");
}
void EgaWriteOverlayByte(uint16_t offset, uint8_t value)
{
    for (size_t spanIndex = 0; spanIndex < sizeof(overlayByteSpans) / sizeof(overlayByteSpans[0]); ++spanIndex)
    {
        const EgaOverlayByteSpan *span = &overlayByteSpans[spanIndex];
        if (offset < span->offset || (uint32_t)offset - span->offset >= span->byteCount) continue;
        uint16_t relativeOffset = offset - span->offset;
        if (span->words != NULL)
        {
            uint16_t *wordPointer = &span->words[relativeOffset / 2];
            uint8_t byteShift = (relativeOffset & 1) * 8;
            *wordPointer = (uint16_t)((*wordPointer & (uint16_t)~((uint16_t)0xFF << byteShift)) | ((uint16_t)value << byteShift));
        }
        else span->bytes[relativeOffset] = value;
        return;
    }
    /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("EGA overlay write has no mapped state owner.");
}
uint16_t EgaReadOverlayWord(uint16_t offset)
{
    return (uint16_t)(EgaReadOverlayByte(offset)
        | ((uint16_t)EgaReadOverlayByte((uint16_t)(offset + 1)) << 8));
}
