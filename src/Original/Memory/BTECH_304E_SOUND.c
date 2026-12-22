#include "mechwarrior/combat_sound.h"
#include "mechwarrior/combat_installation.h"
#include <string.h>

BtechTaggedStream taggedStreams[COMBAT_TAGGED_STREAMS],taggedStreamBackup;
BtechSoundBank soundBanks[COMBAT_AUDIO_BANK_ROOTS];
uint16_t selectedAudioBackendMask,activeSoundBankIndex,soundAllocationError;
BtechResourceAllocation soundAllocationOverride;
uint16_t timerSoundEventIndex,savedSoundTimerDivisor;
uint8_t soundTimerInstalled;
uint8_t musicTimerInstalled;
uint16_t savedMusicTimerDivisor;
uint32_t savedMusicTimerVector;
uint8_t adlibProbeInitialStatus;
uint8_t soundEffectsEnableMask;
void (*audioTickCallback)(void);
BtechMusicMessage audioMusicCallback;
uint8_t softwareMusicRateShift,softwareMusicDivisionScale;
uint16_t midiTrackIndex;
uint8_t midiRunningStatus,midiMessageData[2],midiMessageDataLength,midiChannel;
uint8_t midiMessageLengths[8];
uint16_t musicSequenceIndex,mpuTempoInterval,combatMidiStreamOffset;
uint16_t queuedMidiDeltaTicks,softwareMusicDelayTicks,midiTempoHighBytes;
MwNativeByteView midiStreamData;
bool midiStreamSelectorPresent;
uint16_t activeMusicBankIndex;
int16_t musicSequences[COMBAT_MUSIC_SEQUENCE_ROWS][COMBAT_MUSIC_SEQUENCE_WORDS];
uint16_t mpuProbeDataPort,mpuProbeStatusPort,mpuProbeCommandPort;
uint16_t mpuProbeReceivedByteCount;
uint32_t mpuProbePreviousIrq;
uint16_t *samplePriorityOwner;

void BtechInitializeFreshSoundOwners(void)
{
    /* Child disposal has already released the old bank directories. */
    for (unsigned bank=0;bank<COMBAT_AUDIO_BANK_ROOTS;++bank) soundBanks[bank]=(BtechSoundBank){0};
    for (unsigned stream=0;stream<COMBAT_TAGGED_STREAMS;++stream) taggedStreams[stream]=(BtechTaggedStream){0};
    taggedStreamBackup=(BtechTaggedStream){0};
    soundAllocationOverride=(BtechResourceAllocation){0};
    activeSoundBankIndex=activeMusicBankIndex=UINT16_MAX;
    soundAllocationError=0;
    memset(musicSequences,0,sizeof(musicSequences));

    /* 28D0..28E1 and 28F2. Both saved PIT divisors start at FFFF. */
    soundTimerInstalled=musicTimerInstalled=0;
    savedSoundTimerDivisor=savedMusicTimerDivisor=UINT16_MAX;
    savedMusicTimerVector=0;
    timerSoundEventIndex=selectedAudioBackendMask=0;
    soundEffectsEnableMask=3;
    musicTimerCallback=BtechAudioTimerNoOp; /* 1ADF:0F38 */

    /* 2C80..2CA6. 229C:0051 decrements the initial delay even when
     * the stream is absent. 229C:0020 preserves AX for the next delta. */
    static const uint8_t lengths[]={2,2,2,2,1,1,2,0};
    softwareMusicRateShift=0;
    midiTrackIndex=0;
    musicSequenceIndex=UINT16_MAX;
    softwareMusicDivisionScale=24;
    mpuTempoInterval=110;
    combatMidiStreamOffset=0;
    midiStreamData=(MwNativeByteView){0};
    midiStreamSelectorPresent=false;
    queuedMidiDeltaTicks=0;
    midiRunningStatus=midiMessageData[0]=midiMessageData[1]=0;
    softwareMusicDelayTicks=1;
    memcpy(midiMessageLengths,lengths,sizeof(lengths));
    audioMusicCallback=BtechMusicMessageNoOperation;
    audioTickCallback=BtechTickSoftwareMusic;
    midiMessageDataLength=midiChannel=0;
    midiTempoHighBytes=0;
    adlibProbeInitialStatus=0;
}
