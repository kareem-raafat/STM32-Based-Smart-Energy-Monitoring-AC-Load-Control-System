/*

 *
 * What you should see on the LCD when sensors are idle (no AC load):
 *
 *   ┌────────────────────┐
 *   │I-RAW: 1500         │  ← ACS712  raw count  (~1480-1580  voltage division was applied to the current sensor) connected to 5v
 *   │I-PIN: 1.25 V      │  ← ACS712  pin voltage (1.25v)
 *   │V-RAW: 1800         │  ← ZMPT101B raw count (~1800 - 1900 ) connected to 3.3v
 *   │V-PIN: 1.5 V      │  ← ZMPT101B pin voltage (1.45-1.55v)
 *   └────────────────────┘
*/

#ifndef APP_APP_H_
#define APP_APP_H_

#include "../SERVICES/StdTypes.h"

void App_Init(void);

void App_Update(void);

typedef struct
{
    u32 magic;

    u8 current_page;

    f32 voltage_offset;
    f32 current_offset;

    f32 accumulated_kwh;

} SystemState_t;
#endif /* APP_APP_H_ */
