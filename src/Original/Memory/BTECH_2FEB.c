#include "mechwarrior/combat_sound.h"
#include "mechwarrior/combat_installation.h"
#include <string.h>

uint16_t soundEventIndices[COMBAT_TONE_CHANNELS],soundPriorities[COMBAT_TONE_CHANNELS];
uint16_t sampleSoundPriority;
BtechToneChannelFlags channelFlags[COMBAT_TONE_CHANNELS];
BtechToneChannelState toneChannels[COMBAT_TONE_CHANNELS];
BtechToneChannelState *toneChannelStates[COMBAT_TONE_CHANNELS];
MwNativeByteView toneEventData[COMBAT_TONE_CHANNELS],toneFallbackData[COMBAT_TONE_CHANNELS];
uint16_t fallbackAllocationOffsets[COMBAT_TONE_CHANNELS],levelSequenceDirectoryOffsets[COMBAT_TONE_CHANNELS];
uint16_t bytecodeReturnOffset,currentChannelDisplacement,selectedSpeakerPriority;
uint16_t bytecodeBranchHandlers[4];
BtechToneChannelState *selectedSpeakerState;
uint8_t soundOutputEnableMask;
uint8_t musicNoteBase,musicChannelBias;
uint16_t musicPitchTableOffset,musicPriority,musicHandlerOffsets[8];
uint16_t speakerMusicPeriods[TONE_SPEAKER_PITCH_WORDS],tandyMusicPeriods[TONE_TANDY_PITCH_WORDS],noiseMusicPeriods[TONE_NOISE_PERIOD_WORDS];
_Static_assert(sizeof(BtechToneChannelState)==0x30,"Native tone record");

/* 2FEB:03B4,04F4. The combat tables differ from the campaign PIT
 * divisors. The two backends agree from index 39 through 147. Keep
 * separate writable tables and the twelve extra words before 04F4. */
static void InitializeTonePeriods(void)
{
    static const uint16_t speakerLow[]={
        65009,61360,57917,54666,51598,48702,45968,43388,40953,38655,36485,34437,
        32504,30680,28958,27333,25799,24351,22984,21694,20477,19327,18242,17219,
        16252,15340,14479,13666,12899,12175,11491,10847,10238,9664,9121,8609,
        8126,7669,7239
    };
    static const uint16_t tandyLow[]={
        65012,61363,57919,54668,51600,48704,45970,43390,40955,38656,36486,34439,
        32506,30682,28960,27334,25800,24352,22985,21695,20477,19328,18243,17219,
        16253,15341,14480,13667,12900,12176,11492,10848,10239,9664,9122,8610,
        8127,7670,7240
    };
    static const uint16_t shared[]={
        6833,6450,6088,5745,5423,5119,4831,4560,4304,
        4063,3835,3620,3417,3224,3044,2873,2711,2560,2416,2280,2152,
        2032,1918,1810,1708,1612,1522,1437,1355,1280,1208,1140,1076,
        1016,959,905,854,806,761,718,678,640,604,570,538,
        508,479,452,427,403,380,359,339,320,302,285,269,
        254,240,226,214,202,190,180,169,160,151,143,135,
        127,120,113,107,101,95,90,85,80,75,71,67,
        63,60,57,53,50,48,45,42,40,38,36,34,
        32,30,28,27,25,24,22,21,20,19,18,17,
        16,15,14,13
    };
    static const uint16_t extra[]={36484,34436,32503,30679,29007,27332,25798,24350,22983,21693,20476,19326};
    static const uint16_t noise[]={384,320,256};
    enum { SHARED_START=sizeof(speakerLow)/sizeof(speakerLow[0]) };
    _Static_assert(sizeof(speakerLow)==sizeof(tandyLow),"Matching pitch table split");
    _Static_assert(sizeof(tandyLow)+sizeof(shared)==sizeof(tandyMusicPeriods),"Tandy pitch range");
    _Static_assert(sizeof(speakerLow)+sizeof(shared)+sizeof(extra)==sizeof(speakerMusicPeriods),"Speaker pitch range");
    memcpy(speakerMusicPeriods,speakerLow,sizeof(speakerLow));
    memcpy(tandyMusicPeriods,tandyLow,sizeof(tandyLow));
    memcpy(speakerMusicPeriods+SHARED_START,shared,sizeof(shared));
    memcpy(tandyMusicPeriods+SHARED_START,shared,sizeof(shared));
    memcpy(speakerMusicPeriods+TONE_TANDY_PITCH_WORDS,extra,sizeof(extra));
    memcpy(noiseMusicPeriods,noise,sizeof(noise));
}

void BtechInitializeFreshToneOwners(void)
{
    /* 0007..0016 and 00F6..00FD are dispatch offsets in 2134. */
    static const uint16_t handlers[]={
        TONE_MUSIC_NOTE_OFF,TONE_MUSIC_NOTE_ON,TONE_MUSIC_NO_OPERATION,TONE_MUSIC_NO_OPERATION,
        TONE_MUSIC_NO_OPERATION,TONE_MUSIC_NO_OPERATION,TONE_MUSIC_PITCH_BEND,TONE_MUSIC_NO_OPERATION
    };
    static const uint16_t branches[]={TONE_BRANCH_RETURN,TONE_BRANCH_CALL,TONE_BRANCH_STOP,TONE_BRANCH_REPEAT};
    memcpy(musicHandlerOffsets,handlers,sizeof(handlers));
    memcpy(bytecodeBranchHandlers,branches,sizeof(branches));
    soundOutputEnableMask=3;
    musicNoteBase=musicChannelBias=0;
    musicPitchTableOffset=TONE_SPEAKER_PITCH_TABLE;
    musicPriority=bytecodeReturnOffset=currentChannelDisplacement=selectedSpeakerPriority=0;
    selectedSpeakerState=NULL;
    /* 304E:4DFC selects the priority immediately after the eight tone slots. */
    sampleSoundPriority=0;
    samplePriorityOwner=&sampleSoundPriority;
    for (unsigned channel=0;channel<COMBAT_TONE_CHANNELS;++channel)
    {
        soundEventIndices[channel]=soundPriorities[channel]=0;
        channelFlags[channel]=(BtechToneChannelFlags){0};
        toneEventData[channel]=toneFallbackData[channel]=(MwNativeByteView){0};
        fallbackAllocationOffsets[channel]=levelSequenceDirectoryOffsets[channel]=0;
        /* 039E references successive 30h-byte states starting at 00FE. */
        toneChannels[channel]=(BtechToneChannelState){0};
        toneChannelStates[channel]=&toneChannels[channel];
    }
    InitializeTonePeriods();
}
