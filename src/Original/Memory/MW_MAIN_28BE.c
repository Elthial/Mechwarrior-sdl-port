/* MW_MAIN.EXE 28BE. Fresh writable music data for each campaign EXEC. */
#include "mechwarrior/campaign_music.h"
#include <string.h>

uint16_t midiTickDenominator,midiTickNumerator,midiTickRemainder;
uint16_t midiBeatDivision,midiBarDivision;
uint16_t midiStreamOffset,midiStreamSegment;
uint16_t midiPlaybackFlags,midiEventTickBalance;
uint16_t midiBeatRemainder,midiBarRemainder,midiElapsedBars;
uint8_t midiStateUpdateInProgress,midiTickInProgress,midiTrackRunningStatus;
uint16_t midiTrackChannelHandlers[MIDI_TRACK_CHANNEL_HANDLERS];
uint16_t midiTrackSystemHandlers[MIDI_TRACK_SYSTEM_HANDLERS];
MwMidiVoicePool audioVoicePool;
MwMidiChannel audioChannels[MIDI_CHANNEL_RECORDS],audioDummyChannel;
MwMidiSysexWorkspace midiSysex;
MwCampaignAudioBackend *selectedAudioBackend;
MwCampaignAudioBackend mpuBackend;
MwCampaignAudioBackend adlibBackend;
MwAdlibInstrument adlibInstruments[MIDI_INSTRUMENT_COUNT];
uint16_t adlibAddressDelayReads,adlibDataDelayReads;
uint8_t adlibRhythmRegister,adlibVoiceRoutes[MIDI_VOICE_CAPACITY][3];
uint16_t adlibPackedNoteFrequencies[MIDI_ADLIB_NOTE_COUNT];
uint16_t midiAdlibOutputPort;
uint8_t mpuTransmitQueue[MIDI_MPU_QUEUE_CAPACITY];
volatile uint16_t mpuQueueWriteIndex,mpuQueueReadIndex,mpuQueueByteCount;
uint32_t mpuPreviousIrq;
uint8_t musicRuntimeHeader[0x42];
uint16_t midiByteHandlerDisplacement,midiDispatchChannel,midiFirstDataByte,midiControllerValue;
uint16_t midiByteHandlers[14];

/* 28BE:0000..00AF. The MPU install can overwrite the runtime header.
 * The three dispatch tables contain near offsets in 0F41, even at 005D. */
static void InitializeMidiDispatch(void)
{
    static const char runtime[]="MS Run-Time Library - Copyright (c) 1988, Microsoft Corp";
    static const uint16_t channelHandlers[MIDI_TRACK_CHANNEL_HANDLERS]={
        MIDI_MUTED_NOTE_OR_TWO_DATA,MIDI_MUTED_NOTE_OR_TWO_DATA,MIDI_MUTED_NOTE_OR_TWO_DATA,
        MIDI_FORWARD_STATUS_TWO_DATA,MIDI_FORWARD_STATUS_ONE_DATA,MIDI_FORWARD_STATUS_ONE_DATA,
        MIDI_FORWARD_STATUS_TWO_DATA
    };
    static const uint16_t systemHandlers[MIDI_TRACK_SYSTEM_HANDLERS]={
        MIDI_FORWARD_SYSEX_STATUS,MIDI_FORWARD_STATUS_ONE_DATA,MIDI_FORWARD_STATUS_TWO_DATA,MIDI_FORWARD_STATUS_ONE_DATA,
        MIDI_READ_NEXT_DELTA,MIDI_READ_NEXT_DELTA,MIDI_FORWARD_CURRENT_BYTE,MIDI_FORWARD_SYSEX_PAYLOAD,
        MIDI_FORWARD_CURRENT_BYTE,MIDI_READ_NEXT_DELTA,MIDI_FORWARD_CURRENT_BYTE,MIDI_FORWARD_CURRENT_BYTE,
        MIDI_FORWARD_CURRENT_BYTE,MIDI_READ_NEXT_DELTA,MIDI_FORWARD_CURRENT_BYTE,MIDI_META_EVENT
    };
    static const uint16_t byteHandlers[14]={
        0x05C4,0x05CC,0x05C4,0x05DE,0x05C4,0x05F5,0x05C4,0x0625,
        0x0664,0x0621,0x0673,0x0594,0x05C4,0x0682
    };

    memset(musicRuntimeHeader,0,sizeof(musicRuntimeHeader));
    memcpy(musicRuntimeHeader+8,runtime,sizeof(runtime)-1);
    musicRuntimeHeader[0x40]=0x11;
    midiTickDenominator=0x1110;
    midiTickNumerator=0x2D00;
    midiTickRemainder=0;
    midiBeatDivision=MIDI_TICKS_PER_QUARTER;
    midiBarDivision=4;
    midiStreamOffset=midiStreamSegment=0;
    midiPlaybackFlags=midiEventTickBalance=0;
    midiBeatRemainder=midiBarRemainder=midiElapsedBars=0;
    midiStateUpdateInProgress=midiTickInProgress=midiTrackRunningStatus=0;
    memcpy(midiTrackChannelHandlers,channelHandlers,sizeof(channelHandlers));
    memcpy(midiTrackSystemHandlers,systemHandlers,sizeof(systemHandlers));
    memcpy(midiByteHandlers,byteHandlers,sizeof(byteHandlers));
    midiByteHandlerDisplacement=0x12;
    midiDispatchChannel=midiFirstDataByte=midiControllerValue=0;
}

/* 28BE:00B0..01EC. Block zero has 19 extra low notes. The last octave
 * repeats in blocks 1..7 with the block number in bits 10..12. */
static void InitializeAdlibData(void)
{
    enum { NOTES_PER_OCTAVE=12, OPL_BLOCK_STEP=0x0400 };
    static const uint16_t blockZero[]={
        0x0AB,0x0B6,0x0C0,0x0CC,0x0D8,0x0E5,0x0F2,
        0x101,0x110,0x120,0x132,0x144,0x157,0x16B,0x181,0x198,0x1B0,0x1CA,0x1E5,
        0x202,0x220,0x241,0x263,0x287,0x2AE,0x2D7,0x302,0x330,0x360,0x393,0x3CA
    };
    /* Chip channel, operator, melodic key or rhythm bit. */
    static const uint8_t routes[MIDI_VOICE_CAPACITY][3]={
        {0,0,0x20},{1,1,0x20},{2,2,0x20},{3,8,0x20},{4,9,0x20},{5,10,0x20},
        {6,16,0x10},{7,20,0x08},{8,18,0x04},{8,21,0x02},{7,17,0x01}
    };
    adlibBackend=(MwCampaignAudioBackend){
        .nameOffset=0x00CA,.sysexManufacturer=0x7A,.voiceCapacity=MIDI_VOICE_CAPACITY,
        .probeOffset=0x06B9,.initializeOffset=0x0712,.shutdownOffset=0x0736,.rawByteOffset=0x0737,
        .noteOnOffset=0x073A,.noteOffOffset=0x0841,.initializeVoicesOffset=0x0869,.decodeInstrumentOffset=0x0890
    };
    adlibAddressDelayReads=10;
    adlibDataDelayReads=80;
    adlibRhythmRegister=0;
    memcpy(adlibPackedNoteFrequencies,blockZero,sizeof(blockZero));
    for (size_t note=sizeof(blockZero)/sizeof(blockZero[0]);note<MIDI_ADLIB_NOTE_COUNT;++note)
        adlibPackedNoteFrequencies[note]=adlibPackedNoteFrequencies[note-NOTES_PER_OCTAVE]+OPL_BLOCK_STEP;
    memcpy(adlibVoiceRoutes,routes,sizeof(routes));
    memset(adlibInstruments,0,sizeof(adlibInstruments));
}

/* 28BE:01EE..0329. 0F41:0946 obtains the actual IRQ vector at install. */
static void InitializeMpuData(void)
{
    mpuBackend=(MwCampaignAudioBackend){
        .nameOffset=0x0208,.sysexManufacturer=0x41,
        .probeOffset=0x0912,.initializeOffset=0x0946,.shutdownOffset=0x098A,.rawByteOffset=0x09A4,
        .noteOnOffset=0x09CF,.noteOffOffset=0x09CF,.initializeVoicesOffset=0x09CB,
        .decodeInstrumentOffset=0x09CF,.timerOffset=0x09D0,.timerRateShift=4
    };
    mpuPreviousIrq=0;
    memset(mpuTransmitQueue,0,sizeof(mpuTransmitQueue));
    mpuQueueWriteIndex=mpuQueueReadIndex=mpuQueueByteCount=0;
}

/* 0F41:0F0D subtracts 14 but never checks the upper bound. BYTE notes
 * 128..255 reach 28BE:0912..0A11 of the adjacent Microsoft runtime.
 * The two segment words at 091A and 09AE include DOS load relocation. */
static void InitializeSpeakerAliases(uint16_t *words)
{
    enum { FIRST_ALIAS=0x0912, MUSIC_SEGMENT=0x28BE };
    words[(0x0916 - FIRST_ALIAS)/2]=0x115D;
    words[(0x091A - FIRST_ALIAS)/2]=MUSIC_SEGMENT;
    words[(0x0968 - FIRST_ALIAS)/2]=0x0918;
    memcpy(&words[(0x096A - FIRST_ALIAS)/2],";C_FILE_INFO",sizeof(";C_FILE_INFO"));
    words[(0x0990 - FIRST_ALIAS)/2]=20;
    words[(0x0992 - FIRST_ALIAS)/2]=0x8181;
    words[(0x0994 - FIRST_ALIAS)/2]=0x0181;
    words[(0x0996 - FIRST_ALIAS)/2]=1;
    words[(0x09AC - FIRST_ALIAS)/2]=0x09B0;
    words[(0x09AE - FIRST_ALIAS)/2]=MUSIC_SEGMENT;
    words[(0x09B0 - FIRST_ALIAS)/2]='C';
    words[(0x09BE - FIRST_ALIAS)/2]=words[(0x09C0 - FIRST_ALIAS)/2]=0xFFFF;
    words[(0x09C2 - FIRST_ALIAS)/2]=0x0BB0;
    static const char messages[]="<<NMSG>>\0\0R6000\r\n- stack overflow\r\n\0\x03\0"
        "R6003\r\n- integer divide by 0\r\n";
    memcpy(&words[(0x09D6 - FIRST_ALIAS)/2],messages,0x0A12 - 0x09D6);
}

/* 28BE:07CE..0A11. SysEx and speaker state share one writable owner. */
static void InitializeSpeakerData(void)
{
    /* Exact PIT divisors for notes 14..127, including DOS rounding. */
    static const uint16_t periods[]={
        65009,61360,57917,54666,51598,48702,45968,43388,40953,38655,36485,34437,
        32505,30680,28958,27333,25799,24351,22984,21694,20477,19327,18243,17219,
        16252,15340,14479,13666,12899,12175,11492,10847,10238,9664,9121,8609,
        8126,7670,7240,6833,6450,6088,5746,5424,5119,4832,4561,4305,
        4063,3835,3620,3417,3225,3044,2873,2712,2560,2416,2280,2152,
        2032,1918,1810,1708,1612,1522,1437,1356,1280,1208,1140,1076,
        1016,959,905,854,806,761,718,678,640,604,570,538,
        508,479,452,427,403,380,359,339,320,302,285,269,
        254,240,226,214,202,190,180,169,160,151,143,135,
        127,120,113,107,101,95
    };
    _Static_assert(sizeof(periods)/sizeof(periods[0])==128-SPEAKER_FIRST_NOTE,"Speaker note range");
    midiSysex=(MwMidiSysexWorkspace){
        .recordHandlers={0x0DB2,0x0E57,0x0E73},
        .speakerNameAndUnknown="Internal Speaker",.rotationCountdown=SPEAKER_ROTATION_TICKS
    };
    speakerBackend=(MwCampaignAudioBackend){
        .nameOffset=0x0816,.sysexManufacturer=0x7F,.voiceCapacity=4,
        .probeOffset=0x0EE4,.initializeOffset=0x0EE8,.shutdownOffset=0x0F01,.rawByteOffset=0x0F0A,
        .noteOnOffset=0x0F0D,.noteOffOffset=0x0F2D,.initializeVoicesOffset=0x0F4F,
        .decodeInstrumentOffset=0x0F72,.timerOffset=0x0F73,.timerRateShift=1
    };
    memcpy(midiSysex.tonePeriodsAndAdjacentWords,periods,sizeof(periods));
    InitializeSpeakerAliases(&midiSysex.tonePeriodsAndAdjacentWords[128-SPEAKER_FIRST_NOTE]);
}

void MwInitializeCampaignMusic(void)
{
    InitializeMidiDispatch();
    InitializeAdlibData();
    InitializeMpuData();
    selectedAudioBackend=NULL;
    audioVoicePool=(MwMidiVoicePool){0};
    memset(audioChannels,0,sizeof(audioChannels));
    audioDummyChannel=(MwMidiChannel){0};
    InitializeSpeakerData();
}
