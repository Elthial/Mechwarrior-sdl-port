#ifndef MECHWARRIOR_COMBAT_INSTALLATION_H
#define MECHWARRIOR_COMBAT_INSTALLATION_H
/* Host EXEC/CRT data projections, NOT additional native game procedures. */
void BtechInitializeFreshMechOwners(void);
void BtechInitializeFreshWorldOwners(void);
void BtechInitializeFreshGeometryOwners(void);
void BtechInitializeFreshVideoOwners(void);
void BtechInitializeFreshPoseOwners(void);
void BtechInitializeFreshRenderOwners(void);
void BtechInitializeFreshPolygonOwners(void);
void BtechInitializeFreshStartupOwners(void);
void BtechInitializeFreshRuntimeOwners(void);
void BtechInitializeFreshOrderOwners(void);
void BtechInitializeFreshCockpitOwners(void);
void BtechInitializeFreshAdlibOwners(void);
void BtechInitializeFreshMpuOwners(void);
void BtechInitializeFreshSoundOwners(void);
void BtechInitializeFreshToneOwners(void);
void BtechHostInitializeChildData(void);
void BtechHostDiscardChildData(void);
struct BtechResourceBank;
struct BtechSurfaceBank;
/* Host decoded allocations only; never release DOS paragraphs or run game logic. */
void BtechHostDiscardDecodedShapeBank(struct BtechResourceBank *bank);
void BtechHostDiscardDecodedSurfaceBank(struct BtechSurfaceBank *bank);
void BtechHostRetainDetachedShapeRegistry(void);
extern void (*btechHostReleaseChildDosAllocations)(void);
#endif
