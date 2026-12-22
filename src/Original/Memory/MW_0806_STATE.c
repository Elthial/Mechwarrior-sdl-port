#include "mechwarrior/launcher.h"

/* MW 0806:0004. The resident exchange survives every child EXEC. */
MwCampaignTransferStorage campaignTransfer;
uint8_t childGraphicsCode,childAudioCode,childPhase,childMemoryTier;
uint8_t combatGraphicsCode,campaignGraphicsCode;

/* 07D4, 07E3, 07EF. The identity is exactly eleven bytes. Only the
 * filenames have a trailing NUL. */
const uint8_t launcherIdentity[11]="MECHWARRIOR";
const char launcherCampaignFilename[]="MW_MAIN.EXE";
const char launcherCombatFilename[]="BTECH.EXE";

/* 085A..09E9. INT 21h/09 stops at '$'. The audio menu follows the
 * graphics terminator in both editions, but 0A86 prints only the first. */
const char launcherReleaseError[0x17]="CANT RELEASE MEMORY.\r\n$";
const char launcherCampaignDiskPrompt[0x1C]="Please put DISK 1 in drive $";
const char launcherCombatDiskPrompt[0x1C]="Please put DISK 3 in drive $";
const char launcherMemoryError[0x21]="Not enough memory to continue.\r\n$";
const char launcherGraphicsPrompt[0xE7]=
    "\r\n\r\nMechwarrior. Copyright 1989 Activision Inc.\r\n\r\n"
    "Select graphics mode.\r\n\r\n1 - For EGA\r\n2 - For Tandy\r\n$"
    "\r\nSelect audio output.\r\n\r\n1 - For Internal speaker\r\n"
    "2 - For Tandy 1000\r\n3 - For AdLib PC Music System\r\n4 - For Roland MT-32\r\n$";
const char launcherDiskSuffix[0x39]=": and press any key to continue\r\nor press ESC to quit.\r\n$";

/* Fresh resident image before 09EE. The PSP tail and first FCB start
 * at 0807 and 080C. Memory probes replace '?' before launching a child. */
void MwInitializeResidentLauncher(void)
{
    campaignTransfer=(MwCampaignTransferStorage){0};
    childGraphicsCode='E';childAudioCode=' ';
    childPhase=0;childMemoryTier='?';
    combatGraphicsCode=0;campaignGraphicsCode=0;
}
