#include "mechwarrior/combat_pose.h"
#include "mechwarrior/combat_installation.h"
#include <string.h>

BtechPoseKeyframe playerPoseKeyframes[PLAYER_POSE_KEYFRAMES];
const BtechPoseKeyframe *playerPoseSequences[PLAYER_POSE_SEQUENCES];
uint16_t playerPoseFrameCounts[PLAYER_POSE_SEQUENCES];
uint16_t playerPoseDistanceAccumulator,playerPosePerturbationTicks;
uint16_t playerPoseSequence,playerPoseFrame,unidentifiedField26;
uint8_t animationFrameMapStorage[UNIT_ANIMATION_MAP_BYTES];
const uint8_t *animationFrameMaps[UNIT_ANIMATION_SEQUENCES];
uint8_t animationLogicalFrameCounts[UNIT_ANIMATION_SEQUENCES];
uint8_t animationPartFrameCounts[UNIT_ANIMATION_SEQUENCES];
uint16_t animationPrefixSequenceCounts[UNIT_ANIMATION_SEQUENCES];
uint8_t chassisAnimationAvailability[COMBAT_MECH_TEMPLATES][UNIT_ANIMATION_SEQUENCES];
BtechPooledWorldObject *activeUnitPositionedObject,*activeUnitTorsoObject;
BtechMechState *activeMechState;
BtechMechTemplate *activeMechTemplate;

void BtechInitializeFreshPoseOwners(void)
{
    /* 245E..250D. The directory uses nonsequential starts.
     * Preserve the full bank and directory, including the idle zeroes. */
    static const uint8_t frames[UNIT_ANIMATION_MAP_BYTES]={
        0,1,2,2,3,4,5,0, 0,1,2,3,4,5,6,7, 0,1,2,1,0,1,2,3,
        4,0,3,2,1,0,3,2, 2,3,4,0,5,4,4,5, 0,0,0,0,0,0,0,0
    };
    static const uint8_t starts[]={40,8,0,16,20,26,36,30,42};
    static const uint8_t logical[]={1,8,7,4,5,4,4,5,3},parts[]={1,8,6,3,5,5,6,5,1};
    static const uint16_t prefixes[]={0,1,2,3,4,4,2,4,0};
    static const uint8_t available[COMBAT_MECH_TEMPLATES][UNIT_ANIMATION_SEQUENCES]={
        {1,1,0,0,1,1,0,1,1},{1,1,1,0,1,1,1,1,1},
        {1,1,1,0,1,1,1,1,1},{1,1,1,0,1,1,1,1,1},
        {1,1,0,0,1,1,0,1,1},{1,1,0,0,1,1,0,1,1},
        {1,1,0,0,1,1,0,1,1},{1,1,0,0,1,1,0,1,1}
    };
    memcpy(animationFrameMapStorage,frames,sizeof(frames));
    memcpy(animationLogicalFrameCounts,logical,sizeof(logical));
    memcpy(animationPartFrameCounts,parts,sizeof(parts));
    memcpy(animationPrefixSequenceCounts,prefixes,sizeof(prefixes));
    memcpy(chassisAnimationAvailability,available,sizeof(available));
    for (unsigned sequence=0;sequence<UNIT_ANIMATION_SEQUENCES;++sequence)
        animationFrameMaps[sequence]=&animationFrameMapStorage[starts[sequence]];

    /* 250E..266D. The landing and jump pitches wrap as unsigned WORDs. */
    static const BtechPoseKeyframe poses[PLAYER_POSE_KEYFRAMES]={
        {0,0,0,0},{0,0,40,0},{0,0,0,0},{0,0,-20,0},
        {0,0,0,0},{0,0,40,0},{0,0,0,0},{0,0,-20,0},
        {0,0,-10,910},{0,-50,-30,1820},{0,-100,-130,4550},
        {0,-300,-210,7280},{0,-350,-340,10920},{0,-400,-550,16380},
        {0,-350,-340,10920},{0,-300,-210,7280},{0,-100,-130,4550},
        {0,-50,-30,1820},{0,0,-10,910},
        {0,-350,-340,10920},{0,-300,-210,7280},{0,-100,-130,4550},
        {0,-300,-210,7280},{0,-350,-340,10920},{0,-400,-550,16380},
        {0,0,0,0},{0,0,0,0},{0,0,0,0},{0,0,0,0},
        {0,0,-50,(uint16_t)-546},{0,0,-100,(uint16_t)-1456},{0,0,-150,(uint16_t)-2730},
        {0,0,-160,(uint16_t)-3640},{0,0,-140,(uint16_t)-3094},{0,0,-80,(uint16_t)-1820},{0,0,0,0},
        {0,0,-200,(uint16_t)-1820},{0,0,-300,(uint16_t)-2730},
        {0,0,-300,(uint16_t)-2730},{0,0,-200,(uint16_t)-1820}
    };
    static const uint8_t firstFrames[]={25,0,29,26,8,14,36,19};
    static const uint16_t counts[]={1,8,7,3,6,5,4,6};
    memcpy(playerPoseKeyframes,poses,sizeof(poses));
    memcpy(playerPoseFrameCounts,counts,sizeof(counts));
    for (unsigned sequence=0;sequence<PLAYER_POSE_SEQUENCES;++sequence)
        playerPoseSequences[sequence]=&playerPoseKeyframes[firstFrames[sequence]];

    activeUnitPositionedObject=NULL;activeUnitTorsoObject=NULL;
    activeMechState=NULL;activeMechTemplate=NULL;
    playerPoseDistanceAccumulator=playerPosePerturbationTicks=0;
    playerPoseSequence=playerPoseFrame=unidentifiedField26=0;
}
