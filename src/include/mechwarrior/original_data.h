#ifndef MECHWARRIOR_ORIGINAL_DATA_H
#define MECHWARRIOR_ORIGINAL_DATA_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Rebuild the campaign's writable data before startup and each EXEC. */
void MwInitializeCampaignData(void);

/* Music still uses the original 28BE installation data. */
bool MwImportCampaignMusicData(const uint8_t *data,size_t byteCount);
bool MwHostLoadCampaignMusicData(const char *executablePath);
#endif
