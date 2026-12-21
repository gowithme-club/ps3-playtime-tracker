/* What the plugin takes from the SDK's cell/rtc.h, for tests/loop_sim.c: a tick
 * is microseconds since 0001-01-01, and the console's clock is the simulator's. */

#ifndef SIM_CELL_RTC_H
#define SIM_CELL_RTC_H

#include <stdint.h>

typedef struct { uint64_t tick; } CellRtcTick;

typedef struct
{
	unsigned short year, month, day, hour, minute, second;
	unsigned int   microsecond;
} CellRtcDateTime;

int cellRtcGetCurrentTick(CellRtcTick *tick);
int cellRtcSetTick(CellRtcDateTime *date, const CellRtcTick *tick);
int cellRtcGetTick(const CellRtcDateTime *date, CellRtcTick *tick);

#endif
