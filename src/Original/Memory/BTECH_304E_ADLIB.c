#include "mechwarrior/combat_adlib.h"
#include "mechwarrior/combat_installation.h"
#include <string.h>

BtechAdlibNoteReferences combatAdlibNoteReferences;
uint8_t combatAdlibDefaultInstruments[BTECH_OPL_DEFAULT_INSTRUMENTS][14];
uint8_t combatAdlibOperatorMapping[28],combatAdlibRegisterOffsets[BTECH_OPL_OPERATORS];
uint8_t combatAdlibCarrierFlags[BTECH_OPL_OPERATORS],combatAdlibOperatorChannels[BTECH_OPL_OPERATORS];
uint8_t combatAdlibTremolo,combatAdlibVibrato,combatAdlibRhythm,combatAdlibNoteSelect;
uint8_t combatAdlibPercussionKeys,combatAdlibNotes[BTECH_OPL_CHANNELS],combatAdlibKeys[BTECH_OPL_CHANNELS];
uint8_t combatAdlibLevels[BTECH_OPL_OPERATORS],combatAdlibPitchClasses[BTECH_OPL_NOTES],combatAdlibOctaves[BTECH_OPL_NOTES];
uint16_t combatAdlibTransposes[BTECH_OPL_TUNING_CHANNELS],combatAdlibWaveforms;
uint16_t combatAdlibFrequencyStep,combatAdlibBendScale;
uint16_t combatAdlibFrequencies[BTECH_OPL_FREQUENCY_ROWS][BTECH_OPL_SEMITONES];
uint16_t *combatAdlibFrequencyRows[BTECH_OPL_TUNING_CHANNELS];
BtechAdlibOperator combatAdlibOperators[BTECH_OPL_OPERATORS];
int32_t combatAdlibCachedScaledBend;
uint16_t combatAdlibCachedTranspose;
uint16_t *combatAdlibCachedFrequencyRow;
_Static_assert(sizeof(BtechAdlibOperator)==14,"Native OPL operator parameters");
_Static_assert(sizeof(BtechAdlibWordInstrument)==0x38,"Native two-operator WORD instrument");
_Static_assert(offsetof(BtechAdlibWordInstrument,carrier)==0x1A,"Native carrier parameter offset");
_Static_assert(offsetof(BtechAdlibNoteReferences,fields.percussionMasks)==14,"Native count/mask overlap");

void BtechInitializeFreshAdlibOwners(void)
{
    /* 2B86. Three reference counts overlap the first six percussion
     * bytes. Only the last five bytes of the mask directory start set. */
    combatAdlibNoteReferences=(BtechAdlibNoteReferences){
        .fields={.percussionMasks={0,0,0,0,0,0,16,8,4,2,1}}
    };
    /* 2BA0. Fourteen bytes per operator, including the waveform byte. */
    static const uint8_t instruments[BTECH_OPL_DEFAULT_INSTRUMENTS][14]={
        {1,1,3,15,5,0,1,3,15,0,0,0,1,0},
        {0,1,1,15,7,0,2,4,0,0,0,1,0,0},
        {0,0,0,10,4,0,8,12,11,0,0,0,1,0},
        {0,0,0,13,4,0,6,15,0,0,0,0,1,0},
        {0,12,0,15,11,0,8,5,0,0,0,0,0,0},
        {0,4,0,15,11,0,7,5,0,0,0,0,0,0},
        {0,1,0,15,11,0,5,5,0,0,0,0,0,0},
        {0,1,0,15,11,0,7,5,0,0,0,0,0,0}
    };
    memcpy(combatAdlibDefaultInstruments,instruments,sizeof(instruments));

    /* 2C10..2C61. Nine melodic pairs followed by five rhythm pairs.
     * Each block of three channels occupies six of eight OPL registers. */
    static const uint8_t mapping[]={0,3,1,4,2,5,6,9,7,10,8,11,12,15,13,16,14,17, 12,15,16,0,14,0,17,0,13,0};
    memcpy(combatAdlibOperatorMapping,mapping,sizeof(mapping));
    for (unsigned op=0;op<BTECH_OPL_OPERATORS;++op)
    {
        combatAdlibRegisterOffsets[op]=(op/6)*8+op%6;
        combatAdlibCarrierFlags[op]=(op%6)>=3;
        combatAdlibOperatorChannels[op]=(op/6)*3+op%3;
    }
    combatAdlibCachedScaledBend=-1; /* 2C62, before the first pitch bend. */

    /* 6F78..73F3. The driver builds the frequency rows at installation. */
    combatAdlibCachedTranspose=0;
    combatAdlibCachedFrequencyRow=NULL;
    combatAdlibTremolo=combatAdlibRhythm=combatAdlibVibrato=combatAdlibNoteSelect=0;
    combatAdlibBendScale=combatAdlibWaveforms=combatAdlibFrequencyStep=0;
    combatAdlibPercussionKeys=0;
    memset(combatAdlibNotes,0,sizeof(combatAdlibNotes));
    memset(combatAdlibKeys,0,sizeof(combatAdlibKeys));
    memset(combatAdlibOperators,0,sizeof(combatAdlibOperators));
    memset(combatAdlibLevels,0,sizeof(combatAdlibLevels));
    memset(combatAdlibPitchClasses,0,sizeof(combatAdlibPitchClasses));
    memset(combatAdlibOctaves,0,sizeof(combatAdlibOctaves));
    memset(combatAdlibFrequencies,0,sizeof(combatAdlibFrequencies));
    for (unsigned channel=0;channel<BTECH_OPL_TUNING_CHANNELS;++channel)
    {
        combatAdlibTransposes[channel]=0;
        combatAdlibFrequencyRows[channel]=NULL;
    }
}
