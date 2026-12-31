#include "mechwarrior/combat_mpu.h"
#include "mechwarrior/combat_installation.h"
#include "mechwarrior/hardware_ports.h"

uint16_t combatMpuDataPort,combatMpuStatusPort,combatMpuCommandPort,combatMpuReceivedBytes;
uint8_t combatMpuInstalled,combatMpuPicUnmask,combatMpuVector;
uint32_t combatMpuPreviousVector;
uint16_t combatMpuInstrumentOffset,combatMpuInstrumentSelector;

void BtechInitializeFreshMpuOwners(void)
{
    /* 2B76..2B84 and 2CA8..2CB3. The probe and the installed driver
     * retain separate port and interrupt state. */
    combatMpuDataPort=mpuProbeDataPort=MPU_DATA_PORT;
    combatMpuStatusPort=combatMpuCommandPort=MPU_STATUS_COMMAND_PORT;
    mpuProbeStatusPort=mpuProbeCommandPort=MPU_STATUS_COMMAND_PORT;
    combatMpuVector=BTECH_MPU_VECTOR;
    combatMpuInstalled=combatMpuPicUnmask=0;
    combatMpuPreviousVector=mpuProbePreviousIrq=0;
    combatMpuReceivedBytes=mpuProbeReceivedByteCount=0;
    combatMpuInstrumentOffset=combatMpuInstrumentSelector=0;
}
