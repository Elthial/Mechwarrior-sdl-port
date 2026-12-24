#include "SDLBackend.h"
#include "mechwarrior/audio_devices.h"
#include "mechwarrior/campaign_input.h"
#include "mechwarrior/combat_sound.h"
#include "mechwarrior/combat_cockpit.h"
#include "mechwarrior/combat_orders.h"
#include "mechwarrior/combat_video.h"
#include "mechwarrior/combat_startup.h"
#include "mechwarrior/combat_mpu.h"
#include "mechwarrior/combat_platform.h"
#include "mechwarrior/combat_world.h"
#include <float.h>
#include <time.h>

/* User-approved playable budget; see the human speed review in CPU_TIMING_PROFILE.md.
 * Keep standalone startup consistent with the supplied MechWarrior.ini. */
enum { HOST_DEFAULT_CPU_CYCLES_PER_MS=2500,HOST_IDLE_WAIT_NS=100000,
    HOST_NS_PER_MILLISECOND=1000000,HOST_NS_PER_SECOND=1000000000,
    HOST_MS_PER_SECOND=1000,HOST_SECONDS_PER_MINUTE=60,HOST_SECONDS_PER_HOUR=3600 };
uint32_t mwSdlCpuCyclesPerMillisecond=HOST_DEFAULT_CPU_CYCLES_PER_MS;
/* Original x86 replay of paused cockpit RAM; see CPU_TIMING_PROFILE.md.
 * This is a measured reference workload, not an interpreter for arbitrary
 * branches. Live aperture traffic scales the dominant rendering cost. */
enum { REFERENCE_LOGIC_CYCLES=24080,REFERENCE_RENDER_CYCLES=263005,
    REFERENCE_VIDEO_BYTES=14154,REFERENCE_VIDEO_READ_NS=1000,
    REFERENCE_VIDEO_WRITE_NS=750 };
static bool combatCpuActive;
static uint64_t cpuIterationStarted,videoReadBytes,videoWriteBytes,lastCpuCycles;

void MwSdlResetCombatCpu(void)
{combatCpuActive=false;btechHostCombatWork=NULL;videoReadBytes=videoWriteBytes=lastCpuCycles=0;}
void MwSdlAccountCombatVideoAccess(bool write)
{
    if (!combatCpuActive) return;
    if (write) ++videoWriteBytes;else ++videoReadBytes;
}
uint64_t MwSdlLastCombatCpuCycles(void) {return lastCpuCycles;}
static void WaitCpuDeadline(uint64_t deadline)
{
    while (SDL_GetTicksNS()<deadline)
    {MwSdlPollEvents();MwSdlPumpTimer();SDL_DelayNS(HOST_IDLE_WAIT_NS);}
}
/* Measured DOS instruction work in the lance cockpit. See CPU_TIMING_PROFILE.md
 * for the replay, costs per operation and the separate solo calibration. */
enum { CONTROLS_BASE=6000,CONTROLS_SIGHT_LINE=400,COCKPIT_BASE=33000,COCKPIT_SIGHT_LINE=2400,
    LANCE_BASE=142000,SIGHT_LINE=4800,TERRAIN_SAMPLE=170,PATCH_TEST=250,
    WORD_VERTEX=164,WIDE_VECTOR=270,POLYGON_FILL=725,RADAR_REDRAW=167000,
    VIDEO_READ=5,VIDEO_WRITE=8 };
static BtechCombatWork lanceWork;
static bool paceIteration;
static unsigned lancemates;
static uint16_t panel;
static bool loadPanel;
static uint64_t flashStarted,flashBusTime,cockpitPageCycles;

/* 0810:0090 selects the screen. Its editor can change the dispatch word
 * again before the end of the same tick. Charge the actual draw and any
 * resource reload, including inspection -> orders and orders -> cockpit. */
static uint64_t PanelCycles(void)
{
    enum { INSPECT=350000,LOAD_INSPECTION=980000,LEAVE_INSPECTION=2870000,
        LOAD_MAP=1500000,MAP_SETUP=85000,MAP_VECTOR=400,RETURN_COCKPIT=1490000,
        MAP_WORD_VERTEX=650,ORDER_PANELS=12500,ORDER_WINGMATE=20000 };
    if (panel!=PLAYER_SCREEN_ORDERS)
        return INSPECT+(loadPanel?LOAD_INSPECTION:0)+
            (combatDispatchState!=panel?LEAVE_INSPECTION:0);
    uint64_t work=loadPanel?LOAD_MAP:0;
    if (lanceWork.wideVectors) work+=MAP_SETUP+(uint64_t)lanceWork.wideVectors*MAP_VECTOR;
    work+=(uint64_t)lanceWork.wordVertices*MAP_WORD_VERTEX;
    if (combatDispatchState==PLAYER_SCREEN_ORDERS) work+=ORDER_PANELS+lancemates*ORDER_WINGMATE;
    if (combatDispatchState==COMBAT_SCREEN_COCKPIT) work+=RETURN_COCKPIT;
    return work;
}

/* Two and three friendly units share one calibration. Surface queries
 * can scan many objects without reaching a patch boundary test. Count
 * projection and facing work even for geometry discarded before filling. */
static uint64_t PartialLanceCycles(void)
{
    enum { BASE=37500,LINE=200,SAMPLE=225,PATCH=515,SURFACE=3540,
        VERTEX=158,PROJECTION=1975,FACING=920,FILL=800,READ_COST=4,WRITE_COST=1 };
    return BASE+(uint64_t)lanceWork.sightLines*LINE+(uint64_t)lanceWork.terrainSamples*SAMPLE+
        (uint64_t)lanceWork.patchTests*PATCH+(uint64_t)lanceWork.surfaceQueries*SURFACE+
        (uint64_t)lanceWork.wordVertices*VERTEX+(uint64_t)lanceWork.viewProjections*PROJECTION+
        (uint64_t)lanceWork.wideFacingTests*FACING+(uint64_t)lanceWork.polygonFills*FILL+
        (uint64_t)lanceWork.radarRedraws*RADAR_REDRAW+videoReadBytes*READ_COST+videoWriteBytes*WRITE_COST;
}

static uint64_t CombatCycles(BtechCpuPhase phase)
{
    if (!btechHostCombatWork)
        return REFERENCE_LOGIC_CYCLES+
            (videoReadBytes+videoWriteBytes)*REFERENCE_RENDER_CYCLES/REFERENCE_VIDEO_BYTES;
    uint64_t terrain=(uint64_t)lanceWork.terrainSamples*TERRAIN_SAMPLE;
    if (phase==BTECH_CPU_CONTROLS)
        return CONTROLS_BASE+terrain+(uint64_t)lanceWork.sightLines*CONTROLS_SIGHT_LINE;
    terrain+=(uint64_t)lanceWork.patchTests*PATCH_TEST;
    uint64_t simulation=COCKPIT_BASE+terrain+(uint64_t)lanceWork.sightLines*COCKPIT_SIGHT_LINE;
    if (phase==BTECH_CPU_COCKPIT) return simulation;
    if (panel)
    {
        /* The approach to 0090 depends on how many units query the surface. */
        enum { PANEL_BASE=4000,PANEL_QUERY=6000 };
        simulation=simulation-COCKPIT_BASE+PANEL_BASE+(uint64_t)lanceWork.surfaceQueries*PANEL_QUERY;
        return phase==BTECH_CPU_PANEL?simulation:simulation+PanelCycles();
    }
    if (cockpitPageCycles) return cockpitPageCycles;
    if (lancemates<COMBAT_LANCE_SLOTS-1) return PartialLanceCycles();
    return LANCE_BASE+terrain+(uint64_t)lanceWork.sightLines*SIGHT_LINE+
        (uint64_t)lanceWork.wordVertices*WORD_VERTEX+
        (uint64_t)lanceWork.wideVectors*WIDE_VECTOR+(uint64_t)lanceWork.polygonFills*POLYGON_FILL+
        (uint64_t)lanceWork.radarRedraws*RADAR_REDRAW+videoReadBytes*VIDEO_READ+videoWriteBytes*VIDEO_WRITE;
}
static uint64_t CombatDuration(uint64_t cycles)
{
    return cycles*HOST_NS_PER_MILLISECOND/mwSdlCpuCyclesPerMillisecond+
        videoReadBytes*REFERENCE_VIDEO_READ_NS+videoWriteBytes*REFERENCE_VIDEO_WRITE_NS;
}
static void PaceCombatPhase(BtechCpuPhase phase)
{
    /* One cumulative deadline. Let the PIT run between weapon dispatch,
     * gait updates and page presentation without charging the work twice. */
    if (phase==BTECH_CPU_PANEL)
    {
        panel=combatDispatchState;
        loadPanel=panel==PLAYER_SCREEN_ORDERS?orderScreenFullRedrawPending:inspectionReloadPending;
    }
    /* Each 01C0 fill and bitmap pass precedes a separate native 24-IRQ
     * wait. Only the video traffic since that pass began belongs to it. */
    if (phase==BTECH_CPU_FLASH_BEGIN)
    {
        flashStarted=SDL_GetTicksNS();flashBusTime=CombatDuration(0);
        return;
    }
    if (phase==BTECH_CPU_FLASH_END)
    {
        enum { FLASH_DRAW=10000 };
        if (paceIteration) WaitCpuDeadline(flashStarted+CombatDuration(FLASH_DRAW)-flashBusTime);
        return;
    }
    uint64_t cycles=CombatCycles(phase);
    /* The post-swap EGA page copy still incurs bus time. It does not
     * repeat the polygon and sprite work of the just-rendered cockpit. */
    if (phase==BTECH_CPU_PRESENT && !panel && cockpitFullRedrawPending) cockpitPageCycles=cycles;
    if (paceIteration) WaitCpuDeadline(cpuIterationStarted+CombatDuration(cycles));
}
uint64_t MwSdlBeginCombatIteration(bool pace)
{
    uint64_t duration=0;
    if (combatCpuActive)
    {
        lastCpuCycles=CombatCycles(BTECH_CPU_PRESENT);
        duration=CombatDuration(lastCpuCycles);
        if (paceIteration) WaitCpuDeadline(cpuIterationStarted+duration);
    }
    cpuIterationStarted=SDL_GetTicksNS();combatCpuActive=true;paceIteration=pace;
    videoReadBytes=videoWriteBytes=0;
    btechHostCombatWork=NULL;
    /* Preserve solo pacing. The player occupies slot 0. */
    lancemates=0;panel=COMBAT_SCREEN_COCKPIT;cockpitPageCycles=0;
    for (unsigned slot=1;slot<COMBAT_LANCE_SLOTS;++slot)
        if (unitBindings[slot].mech) ++lancemates;
    if (lancemates)
    {
        lanceWork=(BtechCombatWork){.pacePhase=PaceCombatPhase};
        btechHostCombatWork=&lanceWork;
    }
    return duration;
}
void MwSdlPaceCombatCpu(void)
{
    MwSdlBeginCombatIteration(true);
    MwSdlUpdateSupportPilot(); /* Optional host input at the existing loop boundary. */
}
void MwSdlDelayCpuLoops(uint16_t loops)
{WaitCpuDeadline(SDL_GetTicksNS()+(uint64_t)loops*HOST_NS_PER_MILLISECOND/mwSdlCpuCyclesPerMillisecond);}

static MwMusicTimerHandler irq0;
static bool interruptsEnabled,campaignInterruptsInstalled,inInterrupt;
static uint64_t startNanoseconds;
static double hardwareTime,nextIrq;
static uint32_t channel0Divisor,biosTicks;
static uint8_t channel0Low;
static bool channel0HighNext;
static uint8_t picMask;
static uint16_t latchedCounter;
static bool counterReadHigh;
static uint64_t counterLoadNanoseconds;

static void BiosTimerInterrupt(void)
{
    ++biosTicks;
    if (biosTicks>=BIOS_TICKS_PER_DAY) biosTicks=0;
    if (campaignInterruptsInstalled) MwCampaignTimerTick();
}
void MwSdlSetInterrupts(bool enabled) {interruptsEnabled=enabled;}
uint8_t MwSdlReadInterrupts(void) {return interruptsEnabled;}
MwMusicTimerHandler MwSdlReadTimerHandler(void) {return irq0;}
void MwSdlWriteTimerHandler(MwMusicTimerHandler handler) {irq0=handler;}
uint32_t MwSdlBiosTicksValue(void) {return biosTicks;}
uint8_t MwSdlExchangeInterrupts(uint8_t enabled)
{
    if (interruptsEnabled && !enabled && !inInterrupt) MwSdlPump();
    uint8_t previous=interruptsEnabled;interruptsEnabled=enabled!=0;return previous;
}
double MwSdlHardwareTime(void) {return hardwareTime;}
double MwSdlTimerLagMilliseconds(void)
{
    double elapsed=(double)(SDL_GetTicksNS()-startNanoseconds)/(double)HOST_NS_PER_MILLISECOND;
    return elapsed-hardwareTime*HOST_MS_PER_SECOND/HOST_PIT_CLOCK_HZ;
}
void MwSdlWriteDevicePort(uint16_t port,uint8_t value)
{
    /* Device writes occur at the delivered hardware time, including inside
     * an IRQ. No game state is ever touched by an SDL audio thread. */
    if (MwSdlWriteCombatVideoPort(port,value)) return;
    MwSdlAdvanceAudio(hardwareTime);
    if (port==PIC_COMMAND_PORT && value==PIC_END_OF_INTERRUPT) return;
    if (port==PIC_MASK_PORT) {picMask=value;return;}
    if (port==MPU_DATA_PORT || port==MPU_STATUS_COMMAND_PORT)
    {
        if (mwSdlSoundSystem==MW_SOUND_MT32) MwMpuWritePort(port,value);
        return;
    }
    if (port==ADLIB_INDEX_PORT || port==ADLIB_DATA_PORT)
    {
        if (mwSdlSoundSystem==MW_SOUND_ADLIB)
            MwAdlibWritePort(port==ADLIB_DATA_PORT,value,hardwareTime*1000000.0/HOST_PIT_CLOCK_HZ);
        return;
    }
    /* Native rhythm note-off can retain DX=0 from the VLQ reader. Those writes
     * reach unused DMA channel 0 ports, not the OPL card; never redirect them. */
    if (port==0 || port==1 || port==GAME_PORT) return;
    if (port==PIT_CONTROL_PORT && !(value&PIT_CONTROL_LATCH_TEST_MASK))
    {
        uint64_t cycles=(uint64_t)((double)(SDL_GetTicksNS()-counterLoadNanoseconds)*HOST_PIT_CLOCK_HZ/(double)HOST_NS_PER_SECOND);
        latchedCounter=(uint16_t)(channel0Divisor-(cycles*2)%channel0Divisor);counterReadHigh=false;return;
    }
    if (port==PIT_CONTROL_PORT && value==PIT_CHANNEL0_SQUARE_WAVE)
    {channel0HighNext=false;return;}
    if (port==PIT_CHANNEL0_PORT)
    {
        if (!channel0HighNext) {channel0Low=value;channel0HighNext=true;return;}
        uint16_t divisor=channel0Low|((uint16_t)value<<8);
        channel0Divisor=divisor?divisor:PIT_COUNTER_MODULUS;
        counterLoadNanoseconds=SDL_GetTicksNS();
        channel0HighNext=false;nextIrq=hardwareTime+channel0Divisor;
        return;
    }
    MwSdlWriteSpeakerPort(port,value);
}
uint8_t MwSdlReadDevicePort(uint16_t port)
{
    uint8_t videoValue;if (MwSdlReadCombatVideoPort(port,&videoValue)) return videoValue;
    if (port==KEYBOARD_DATA_PORT) return MwSdlReadKeyboardScanByte();
    if (port==PIC_MASK_PORT) return picMask;
    if (port==MPU_DATA_PORT || port==MPU_STATUS_COMMAND_PORT)
        return mwSdlSoundSystem==MW_SOUND_MT32?MwMpuReadPort(port):UINT8_MAX;
    if (port==ADLIB_INDEX_PORT)
        return mwSdlSoundSystem==MW_SOUND_ADLIB
            ?MwAdlibReadStatus(hardwareTime*1000000.0/HOST_PIT_CLOCK_HZ):UINT8_MAX;
    if (port==0 || port==1) return 0; /* Only ignored calibrated-delay reads here. */
    if (port==GAME_PORT) return UINT8_MAX;
    if (port==PIT_CHANNEL0_PORT)
    {uint8_t value=counterReadHigh?(uint8_t)(latchedCounter>>8):(uint8_t)latchedCounter;counterReadHigh=!counterReadHigh;return value;}
    if (port!=SPEAKER_CONTROL_PORT) MwSdlFail("Unsupported hardware read");
    return MwSdlReadSpeakerControl();
}
void MwSdlInitializeTimer(void)
{
    MwSdlResetCombatCpu();
    time_t now=time(NULL);struct tm localTime;
#if defined(_MSC_VER)
    localtime_s(&localTime,&now);
#else
    localTime=*localtime(&now);
#endif
    uint32_t seconds=localTime.tm_hour*HOST_SECONDS_PER_HOUR+localTime.tm_min*HOST_SECONDS_PER_MINUTE+localTime.tm_sec;
    biosTicks=(uint32_t)((double)seconds*HOST_PIT_CLOCK_HZ/(double)PIT_COUNTER_MODULUS);
    startNanoseconds=SDL_GetTicksNS();hardwareTime=0;channel0Divisor=PIT_COUNTER_MODULUS;
    nextIrq=channel0Divisor;irq0=BiosTimerInterrupt;interruptsEnabled=true;
    counterLoadNanoseconds=startNanoseconds;latchedCounter=0;counterReadHigh=false;picMask=0;
    campaignInterruptsInstalled=inInterrupt=channel0HighNext=false;
    MwMpuReset();
    mwMusicHardware=(MwMusicHardwareCalls){MwSdlSetInterrupts,MwSdlReadTimerHandler,MwSdlWriteTimerHandler,MwSdlWriteDevicePort,MwSdlReadDevicePort,
        MwSdlPumpTimer,btechHostGetInterruptVector,btechHostSetInterruptVector};
    /* Same physical PIT/speaker, different original sequencer. No backend
     * selection or invented combat callback is installed at this boundary. */
    btechHostWritePort=MwSdlWriteDevicePort;btechHostReadPort=MwSdlReadDevicePort;
}
void MwSdlPumpTimer(void)
{
    if (inInterrupt && !interruptsEnabled) return;
    if (!inInterrupt && interruptsEnabled && mwSdlCombatActive && mwSdlSoundSystem==MW_SOUND_MT32
        && !(picMask&BTECH_MPU_IRQ_MASK) && !(MwMpuReadPort(MPU_STATUS_COMMAND_PORT)&BTECH_MPU_INPUT_EMPTY))
    {
        inInterrupt=true;interruptsEnabled=false;
        MwSdlDeliverCombatMpuInterrupt();
        interruptsEnabled=true;inInterrupt=false;
    }
    if (!inInterrupt && interruptsEnabled && !(picMask&PIC_KEYBOARD_IRQ_MASK) && MwSdlCombatKeyboardPending())
    {
        inInterrupt=true;interruptsEnabled=false;
        MwSdlDeliverCombatKeyboardInterrupt();
        interruptsEnabled=true;inInterrupt=false;
    }
    double target=(double)(SDL_GetTicksNS()-startNanoseconds)*HOST_PIT_CLOCK_HZ/(double)HOST_NS_PER_SECOND;
    while (interruptsEnabled)
    {
        double mpuEvent=mwSdlCombatActive && mwSdlSoundSystem==MW_SOUND_MT32?MwMpuNextEventTime():DBL_MAX;
        double timerEvent=(picMask&PIC_TIMER_IRQ_MASK)?DBL_MAX:nextIrq;
        if (mpuEvent<=target && mpuEvent<timerEvent)
        {
            hardwareTime=mpuEvent;MwSdlAdvanceAudio(hardwareTime);MwMpuAdvance(hardwareTime);
            if (!(picMask&BTECH_MPU_IRQ_MASK) && !(MwMpuReadPort(MPU_STATUS_COMMAND_PORT)&BTECH_MPU_INPUT_EMPTY))
            {
                bool previousInInterrupt=inInterrupt;inInterrupt=true;interruptsEnabled=false;
                MwSdlDeliverCombatMpuInterrupt();interruptsEnabled=true;inInterrupt=previousInInterrupt;
            }
            continue;
        }
        if (timerEvent>target) break;
        /* BTECH's installed scheduler must service every elapsed PIT edge,
         * independently of presentation/poll frequency. Keep each original
         * callback and its timestamp; do not batch its game-state writes.
         * Campaign1610 waits for exact tick equality, so retain one BIOS tick
         * per caller observation while catching up intervening fast edges. */
        bool combatScheduler=irq0==BtechTimerSchedulerInterrupt;
        bool campaignScheduler=irq0==MwCampaignTimerInterrupt;
        MwMusicTimerHandler dispatchedHandler=irq0;
        uint32_t biosTicksBefore=biosTicks;
        hardwareTime=nextIrq;nextIrq+=channel0Divisor;
        MwSdlAdvanceAudio(hardwareTime);
        bool previousInInterrupt=inInterrupt;
        inInterrupt=true;bool savedInterrupts=interruptsEnabled;interruptsEnabled=false;
        if (!irq0) MwSdlFail("Unmapped IRQ0 handler");
        irq0();interruptsEnabled=savedInterrupts;inInterrupt=previousInInterrupt;
        /* MPU slot8 runs much faster than the speaker. Catch up those hardware
         * edges, but expose at most one BIOS tick to campaign1610's equality
         * wait. Stopping after every fast edge would slow MIDI with poll rate. */
        if (irq0!=dispatchedHandler || (!combatScheduler && (!campaignScheduler || biosTicks!=biosTicksBefore))) return;
    }
    if (nextIrq>target)
    {
        hardwareTime=target;MwSdlAdvanceAudio(hardwareTime);
        SDL_DelayNS(HOST_IDLE_WAIT_NS); /* Host idle only; no synthetic game ticks. */
    }
}
void MwSdlInstallCampaignInterrupts(void) {campaignInterruptsInstalled=true;}
void MwSdlRestoreCampaignInterrupts(void) {campaignInterruptsInstalled=false;}
uint32_t MwSdlReadBiosTicks(void) {MwSdlPump();return biosTicks;}
