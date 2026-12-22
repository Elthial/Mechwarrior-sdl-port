#include "mechwarrior/combat_runtime.h"
#include "mechwarrior/combat_heap.h"
#include "mechwarrior/combat_installation.h"
#include "mechwarrior/combat_platform.h"
#include <string.h>

BtechRuntimePrefix runtimePrefix;
BtechRuntimeStream runtimeStreams[COMBAT_STREAM_SLOTS];
uint16_t lastStreamOffset,streamSetupCounter;
BtechCharacterClassStorage characterClassStorage;
BtechRuntimeCallback runtimeExitCallbacks[1],runtimeDiagnosticCallback;
void (*runtimeDeviceCleanup)(uint16_t);
uint32_t runtimeSavedDivideVector,runtimeSavedExtraVector;
uint8_t runtimeExtraVectorActive,runtimeExtraInterrupt;
uint16_t runtimeHandleLimit;
uint8_t runtimeHandleFlags[COMBAT_DOS_HANDLES];
uint16_t runtimeTemporaryFileIds[COMBAT_STREAM_SLOTS];
uint8_t runtimeStreamAuxiliaryFlags[COMBAT_STREAM_SLOTS];
uint16_t nearHeapFirstHeader,nearHeapSearchHeader,nearHeapEnd;
uint16_t nearHeapProgramBreak=BTECH_NEAR_INITIAL_BREAK;
uint16_t nearHeapGrowthAlignment=BTECH_NEAR_GROWTH_ALIGNMENT;
BtechRuntimeMessage runtimeMessages[COMBAT_RUNTIME_MESSAGES];

/* 304E:4B66..4B7B,4BC0..4CD9. DOS reserves five handles. Stream zero
 * uses a static input buffer in DOS. Host stdio owns buffering here. */
static void InitializeRuntimeStreams(void)
{
    static const uint8_t handles[COMBAT_DOS_HANDLES]={0x81,0x81,0x81,1,1};
    static const uint8_t modes[COMBAT_STANDARD_HANDLES]={
        COMBAT_STREAM_READ,COMBAT_STREAM_WRITE,COMBAT_STREAM_WRITE,
        0x80|COMBAT_STREAM_UNBUFFERED,COMBAT_STREAM_WRITE
    };
    runtimeHandleLimit=COMBAT_DOS_HANDLES;
    memcpy(runtimeHandleFlags,handles,sizeof(handles));
    for (uint16_t slot=0;slot<COMBAT_STREAM_SLOTS;++slot)
    {
        runtimeStreams[slot]=(BtechRuntimeStream){0};
        if (slot<COMBAT_STANDARD_HANDLES)
        {
            runtimeStreams[slot].flags=modes[slot];
            runtimeStreams[slot].dosHandle=(uint8_t)slot;
        }
        runtimeTemporaryFileIds[slot]=0;
        runtimeStreamAuxiliaryFlags[slot]=0;
    }
    runtimeStreamAuxiliaryFlags[0]=COMBAT_STREAM_AUX_EXTERNAL_BUFFER;
    lastStreamOffset=COMBAT_STREAM_TABLE+(COMBAT_STREAM_SLOTS-1)*COMBAT_STREAM_STRIDE;
    streamSetupCounter=0;
}

/* 0810:EAA0 indexes 304E:4CE9 with a signed command byte. Include the
 * preceding 128 bytes visible to negative indices, including 4CD8. */
static void InitializeCharacterClasses(void)
{
    enum { UPPER=1,LOWER=2,DIGIT=4,SPACE_CLASS=8,PUNCTUATION=16,CONTROL=32,BLANK=64,HEX_DIGIT=128 };
    uint8_t *preceding=characterClassStorage.fields.precedingBytes;
    memset(&characterClassStorage,0,sizeof(characterClassStorage));
    preceding[0x4CD8 - 0x4C69]=(uint8_t)lastStreamOffset;
    preceding[0x4CD9 - 0x4C69]=(uint8_t)(lastStreamOffset>>8);
    preceding[0x4CE3 - 0x4C69]=0x20;
    for (unsigned ch=0;ch<128;++ch)
    {
        uint8_t flags;
        if (ch<32 || ch==127) flags=CONTROL;
        else if (ch==' ') flags=SPACE_CLASS|BLANK;
        else if (ch>='0' && ch<='9') flags=DIGIT;
        else if (ch>='A' && ch<='Z') flags=UPPER;
        else if (ch>='a' && ch<='z') flags=LOWER;
        else flags=PUNCTUATION;
        if (ch>='\t' && ch<='\r') flags|=SPACE_CLASS;
        if (flags==DIGIT || (flags==UPPER && ch<='F') || (flags==LOWER && ch<='f')) flags|=HEX_DIGIT;
        characterClasses[ch]=flags;
    }
}

/* Fresh EXEC only, after BtechHostDiscardChildData releases the old heap
 * and streams. 4DFA points at FE80 (FFA6 in 1990) in the near exit list. */
void BtechInitializeFreshRuntimeOwners(void)
{
    static const BtechRuntimeMessage messages[COMBAT_RUNTIME_MESSAGES]={
        {0,"R6000\r\n- stack overflow\r\n"},
        {3,"R6003\r\n- integer divide by 0\r\n"},
        {9,"R6009\r\n- not enough space for environment\r\n"},
        {COMBAT_RUNTIME_MESSAGE_NEWLINE,"\r\n"},
        {COMBAT_RUNTIME_MESSAGE_PREFIX,"run-time error "},
        {2,"R6002\r\n- floating point not loaded\r\n"},
        {COMBAT_RUNTIME_MESSAGE_NULL_ASSIGNMENT,"R6001\r\n- null pointer assignment\r\n"},
        {UINT16_MAX,"\xFF"}
    };
    /* 0000..0041. F26C checks all 66 bytes, including the final 11 00. */
    runtimePrefix=(BtechRuntimePrefix){
        .copyrightBytes="MS Run-Time Library - Copyright (c) 1988, Microsoft Corp\x11"
    };
    runtimeSavedDivideVector=runtimeSavedExtraVector=0;
    runtimeExtraVectorActive=runtimeExtraInterrupt=0;
    runtimeDiagnosticCallback=NULL;
    runtimeDeviceCleanup=NULL;
    runtimeExitCallbacks[0]=BtechFlushAllRuntimeStreams;
    InitializeRuntimeStreams();
    InitializeCharacterClasses();
    memcpy(runtimeMessages,messages,sizeof(messages));
}
