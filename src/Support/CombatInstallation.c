#include "mechwarrior/port_diagnostics.h"
#include "mechwarrior/combat_installation.h"
#include "mechwarrior/combat_startup.h"
#include "mechwarrior/combat_import.h"
#include "mechwarrior/combat_sound.h"
#include "mechwarrior/combat_heap.h"
#include "mechwarrior/combat_video.h"
#include "mechwarrior/combat_orders.h"
#include "mechwarrior/combat_cockpit.h"
#include "mechwarrior/combat_render.h"
#include "mechwarrior/combat_pose.h"
#include "mechwarrior/combat_scene.h"
#include <stdlib.h>

void (*btechHostReleaseChildDosAllocations)(void);

/*04FA overwrites its old near allocation without freeing it. Preserve that
 * lifetime through child disposal, without losing the host allocation owner. */
typedef struct RetiredShapeRegistry {
    BtechResourceBank *banks;
    struct RetiredShapeRegistry *next;
} RetiredShapeRegistry;
static RetiredShapeRegistry *retiredShapeRegistries;

void BtechHostRetainDetachedShapeRegistry(void)
{
    if (!shapeResourceBanks || shapeResourceBanks==&initialShapeResourceBank) return;
    for (uint16_t bank=0;bank<shapeResourceBankCount;++bank)
        if (shapeResourceBanks[bank].resources || shapeResourceBanks[bank].decodedResources) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: shapeResourceBanks[bank].resources || shapeResourceBanks[bank].decodedResources");
    RetiredShapeRegistry *retired=malloc(sizeof(*retired));if (!retired) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: !retired");
    *retired=(RetiredShapeRegistry){shapeResourceBanks,retiredShapeRegistries};retiredShapeRegistries=retired;
}

/* Decoded host-only allocations have no counterpart in the native paragraph
 * block. Dispose these at its release boundary or child disposal, once. */
void BtechHostDiscardDecodedShapeBank(BtechResourceBank *bank)
{
    if (bank->decodedResources)
        for (BtechShapeResource *resource=bank->decodedResources;resource<bank->decodedResources+bank->decodedResourceCount;++resource)
        {
            if (resource->entries)
                for (int16_t entryIndex=0;entryIndex<resource->entryCount;++entryIndex)
                {
                    BtechRenderEntry *entry=&resource->entries[entryIndex];
                    if (entry->variants)
                        for (uint32_t variant=0;variant<(entry->variantCount?entry->variantCount:1);++variant)
                        {
                            BtechRenderVariant *lod=&entry->variants[variant];
                            if (!lod->primitives) continue;
                            int32_t count=lod->primitiveCount>0?lod->primitiveCount:1;
                            for (int32_t record=lod->primitiveCount==0?-1:0;record<count;++record)
                                if (lod->primitives[record].kind==RENDER_PRIMITIVE_POLYGON)
                                    free(lod->primitives[record].polygonPayload.polygons);
                            free(lod->primitives-1);
                        }
                    free(entry->variants);free(entry->vectors);
                }
            free(resource->entries);
        }
    free(bank->resources);free(bank->decodedResources);
    bank->resources=NULL;bank->decodedResources=NULL;bank->decodedResourceCount=0;
}

void BtechHostDiscardDecodedSurfaceBank(BtechSurfaceBank *bank)
{
    if (bank->surfaces)
        for (uint16_t index=0;index<bank->resourceCount;++index)
        {
            BtechSurfaceDefinition *surface=bank->surfaces[index];
            bool alias=false;
            for (uint16_t prior=0;prior<index;++prior) alias|=bank->surfaces[prior]==surface;
            if (!surface || alias) continue;
            for (uint16_t patch=0;patch<surface->patchCount;++patch) free(surface->patches[patch].boundaries);
            free(surface->patches);free(surface);
        }
    free(bank->surfaces);bank->surfaces=NULL;
}

/* DOS EXEC process disposal, not a new game cleanup routine. The host owns
 * paragraph allocations (including native orphan allocations); converted
 * references/near allocations are released here before reloading the child.
 * Never run this on campaign owners or reuse it as1337/DE52. */
void BtechHostDiscardChildData(void)
{
    bool paragraphs=false;
    for (uint16_t slot=0;slot<COMBAT_BITMAP_LISTS;++slot)
        if (bitmapRegistryLists[slot])
        {
            BtechBitmapList *list=bitmapRegistryLists[slot];
            paragraphs|=list->pixels.bytes!=NULL;
            for (uint16_t alias=slot;alias<COMBAT_BITMAP_LISTS;++alias)
                if (bitmapRegistryLists[alias]==list) bitmapRegistryLists[alias]=NULL;
            /* Near owners are retained until the whole child heap is disposed. */
        }
    promptBitmaps=NULL;
    pointPictures=NULL;smallMechPictures=NULL;strutPictures=NULL;
    cockpitPictures=NULL;hudGlyphPictures=NULL;inspectionDamagePictures=NULL;
    paragraphs|=orderPanelCaptureBuffer.bytes!=NULL;
    orderPanelCaptureBuffer=(BtechResourceAllocation){0};
    for (uint16_t slot=0;slot<RESOURCE_ARCHIVE_SLOTS;++slot)
        if (archiveDescriptors[slot])
        {
            FILE *stream=archiveDescriptors[slot]->stream;
            bool runtimeOwned=false;
            for (uint16_t file=0;file<COMBAT_STREAM_SLOTS;++file) runtimeOwned|=runtimeStreams[file].file==stream;
            if (stream && !runtimeOwned) fclose(stream);
            BtechReleaseArchiveDescriptor(slot);
        }
    for (uint16_t slot=0;slot<COMBAT_STREAM_SLOTS;++slot)
        if (runtimeStreams[slot].file)
        {fclose(runtimeStreams[slot].file);runtimeStreams[slot].file=NULL;}
    for (uint16_t slot=0;slot<COMBAT_WORLD_OBJECTS;++slot)
        if (heapWorldObjectOwned[slot])
        {worldObjects[slot]=NULL;heapWorldObjectOwned[slot]=0;}
    for (uint16_t bank=0;bank<COMBAT_AUDIO_BANK_ROOTS;++bank)
    {
        /* DOS and near allocator owners include detached/reused nodes. Process
         * disposal must not follow a game's stale or cyclic next chain. */
        paragraphs|=soundBanks[bank].root.allocation.bytes!=NULL;
        free(soundBanks[bank].events);soundBanks[bank]=(BtechSoundBank){0};
    }
    for (uint32_t owner=0;owner<(uint32_t)shapeResourceBankCount+1;++owner)
    {
        BtechResourceBank *bank;
        if (owner<shapeResourceBankCount)
        {
            if (!shapeResourceBanks || shapeResourceBanks==&initialShapeResourceBank) continue;
            bank=&shapeResourceBanks[owner];
            if (bank->resources==initialShapeResourceBank.resources) continue;
        }
        else bank=&initialShapeResourceBank;
        paragraphs|=bank->allocation.bytes!=NULL;
        BtechHostDiscardDecodedShapeBank(bank);
    }
    while (retiredShapeRegistries)
    {
        RetiredShapeRegistry *retired=retiredShapeRegistries;retiredShapeRegistries=retired->next;
        free(retired); /* Bank arrays belong to the shared child near heap. */
    }
    paragraphs|=surfaceResourceBank.allocation.bytes!=NULL;
    BtechHostDiscardDecodedSurfaceBank(&surfaceResourceBank);
    initialShapeResourceBank=(BtechResourceBank){0};surfaceResourceBank=(BtechSurfaceBank){0};
    shapeResourceBanks=NULL;shapeResourceBankCount=0;
    for (uint16_t slot=1;slot<COMBAT_FONT_SLOTS;++slot) paragraphs|=fonts[slot].bytes!=NULL;
    paragraphs|=soundAllocationOverride.bytes!=NULL;
    if (paragraphs && !btechHostReleaseChildDosAllocations) /* Port failsafe; not an original DOS exit. */ MW_PORT_FAILSAFE("Rejected condition: paragraphs && !btechHostReleaseChildDosAllocations");
    if (btechHostReleaseChildDosAllocations) btechHostReleaseChildDosAllocations();
    for (uint16_t slot=0;slot<COMBAT_FONT_SLOTS;++slot) fonts[slot]=(BtechFont){0};
    egaFontBuffer=NULL; // Borrowed staging reference, not a second allocation owner.
    BtechHostDiscardNearHeap();
}

/* Match fresh EXEC and CRT initialization before the hardware reset.
 * A stage transition within the child retains the live audio state. */
void BtechHostInitializeChildData(void)
{
    BtechHostDiscardChildData();
    BtechInitializeFreshRuntimeOwners();
    BtechInitializeFreshStartupOwners();
    BtechInitializeFreshMechOwners();
    BtechInitializeFreshWorldOwners();
    BtechInitializeFreshSceneOwners();
    BtechInitializeFreshGeometryOwners();
    BtechInitializeFreshVideoOwners();
    BtechInitializeFreshPoseOwners();
    BtechInitializeFreshRenderOwners();
    BtechInitializeFreshPolygonOwners();
    BtechInitializeFreshOrderOwners();
    BtechInitializeFreshCockpitOwners();
    BtechInitializeFreshAdlibOwners();
    BtechInitializeFreshMpuOwners();
    BtechInitializeFreshSoundOwners();
    BtechInitializeFreshToneOwners();
}
