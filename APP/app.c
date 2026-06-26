#include "app.h"

#include "stm32f1xx_hal.h"
#include <stdio.h>                          /* sprintf */

#include "../MCAL/ADC/ADC.h"
#include "../HAL_DEVICES/LCD/LCD.h"
#include "../SERVICES/StdTypes.h"
#include "../SERVICES/system_config.h"
#include "../SERVICES/rms.h"
#include "../SERVICES/delay.h"
#include "../MCAL/ADC/adc_utils.h"
#include "../HAL_DEVICES/ESP8266/ESP8266.h"

/* ── Private Types ─────────────────────────────────────────────────────── */

typedef enum {
    MODE_SCALED,
    MODE_POWER,
    MODE_RAW,
    MODE_RMS
} DebugMode_t;

static SystemState_t g_state;

static DebugMode_t s_mode = MODE_SCALED;

/* Calibrated offsets (found at boot) */
static f32 s_cal_v = 0.0f;
static f32 s_cal_i = 0.0f;

/* Energy accumulation */
static f32 s_total_energy_Wh = 0.0f;
static uint32_t s_last_energy_tick = 0;

/* ── Private helper ─────────────────────────────────────────────────────── */

/*
 * raw_to_mV
 *
 * Converts a 12-bit ADC count to millivolts using only integer arithmetic.
 *
 *   mV = raw * 3300 / 4095
 *
 * Why integer and not ADC_ToVolts()?
 *   ADC_ToVolts() returns a float. The LCD has no float print function.
 *   Staying in integers lets us format "1.650 V" by splitting:
 *       mV / 1000  → integer part  (1)
 *       mV % 1000  → fraction part (650)
 *   and printing them with sprintf as "%u.%03u".
 */
static u32 raw_to_mV(u16 raw)
{
    return ((u32)raw * 3300u) / 4095u;
}

/* ── Public API ─────────────────────────────────────────────────────────── */

void App_Init(void)
{
    ADC_Init();
    LCD_Init();
    ESP_Init();

    LCD_Clear();
    LCD_GoTo(0, 0);
    LCD_WriteString("  ADC Debug Mode  ");
    LCD_GoTo(1, 0);
    LCD_WriteString("Calibrating...");

    /* Row 2: show progress for Voltage */
    LCD_GoTo(2, 0);
    LCD_WriteString("V-Sensor: Wait...");
    s_cal_v = ADC_CalculateOffset(SYS_ADC_CH_VOLTAGE);

    g_state.magic = 0xDEADBEEF;

    g_state.voltage_offset = s_cal_v;
    g_state.current_offset = s_cal_i;

    g_state.current_page = (uint8_t)s_mode;

    g_state.accumulated_kwh = 0.0f;
    
    /* Row 3: show progress for Current */
    LCD_GoTo(2, 0);
    LCD_WriteString("V-Sensor: OK      ");
    LCD_GoTo(3, 0);
    LCD_WriteString("I-Sensor: Wait...");
    s_cal_i = ADC_CalculateOffset(SYS_ADC_CH_CURRENT);

    LCD_Clear();
    LCD_GoTo(0, 0);
    LCD_WriteString("Calibration Done!");
    HAL_Delay(1000);
    LCD_Clear();
    
    s_last_energy_tick = HAL_GetTick();
}

static void check_button(void)
{
    static uint8_t last_state = 1; // 1 = High (Unpressed)
    static uint32_t last_press_tick = 0;
    static uint32_t hold_start_tick = 0;

    uint8_t current_state = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_8) == GPIO_PIN_SET) ? 1 : 0;

    // Detect Falling Edge (Instant Click)
    if (current_state == 0 && last_state == 1)
    {
        // 250ms software debounce
        if (HAL_GetTick() - last_press_tick > 250)
        {
            s_mode = (DebugMode_t)((int)(s_mode + 1) % 4);
            g_state.current_page = (uint8_t)s_mode;
            LCD_Clear();
            
            last_press_tick = HAL_GetTick();
            hold_start_tick = HAL_GetTick();
        }
    }

    // Detect Hold (4 seconds)
    if (current_state == 0 && last_state == 0)
    {
        if (HAL_GetTick() - hold_start_tick > 4000)
        {
            s_total_energy_Wh = 0.0f;
            g_state.accumulated_kwh = 0.0f;

            LCD_Clear();
            LCD_GoTo(1,0);
            LCD_WriteString("Energy Reset!");
            HAL_Delay(1000);
            LCD_Clear();

            // Reset timers so it doesn't chain loop
            hold_start_tick = HAL_GetTick();
            last_press_tick = HAL_GetTick();
        }
    }

    last_state = current_state;
}

void App_Update(void)
{
    char buf[32];
    
    check_button();
    
    /* ---------------------------------------------------------
     * 1. Process any incoming commands from the ESP8266
     * --------------------------------------------------------- */
    EspCommand_t esp_cmd = ESP_PollCommand();
    if (esp_cmd == ESP_CMD_RESET_ENERGY)
    {
        s_total_energy_Wh = 0.0f;
        g_state.accumulated_kwh = 0.0f;
        LCD_Clear();
        LCD_GoTo(1,0);
        LCD_WriteString("WiFi: Energy Reset");
        HAL_Delay(1000);
    }

    /* ---------------------------------------------------------
     * 2. CONTINUOUS BACKGROUND MATH
     *    Always read 100ms of data, calculate RMS, power,
     *    and energy, regardless of what the LCD is showing!
     * --------------------------------------------------------- */
    Rms_Acc_t v_acc, i_acc;
    Rms_Reset(&v_acc, s_cal_v);
    Rms_Reset(&i_acc, s_cal_i);

    u16 raw_current_inst = 0, raw_voltage_inst = 0;

    for (int i = 0; i < 100; i++)
    {
        u16 r_v, r_i;
        ADC_ReadChannel(SYS_ADC_CH_VOLTAGE, &r_v);
        ADC_ReadChannel(SYS_ADC_CH_CURRENT, &r_i);
        
        if (i == 0) {
            raw_voltage_inst = r_v;
            raw_current_inst = r_i;
        }

        Rms_Push(&v_acc, ADC_ToVolts(r_v));
        Rms_Push(&i_acc, ADC_ToVolts(r_i));
        HAL_Delay(1);
    }

    f32 v_rms_pin = Rms_Value(&v_acc);
    f32 i_rms_pin = Rms_Value(&i_acc);

    /* Scale to Mains */
    f32 v_mains = v_rms_pin * SYS_ZMPT_DEFAULT_GAIN_V_V;
    f32 i_mains = i_rms_pin * 30.0f; // Exactly V_RMS * 30 for SCT013-030
    

    if (i_mains < 2.5f) 
    {
        i_mains = 0.0f;
    }


    // Force voltage to zero if current is zero, as requested
    if (i_mains == 0.0f)
    {
        v_mains = 0.0f;
    }

    /* Calculate Apparent Power (Watts/VA) */
    f32 power_W = v_mains * i_mains;

    /* Calculate elapsed time since last accumulation */
    uint32_t current_tick = HAL_GetTick();
    f32 dt_hours = (f32)(current_tick - s_last_energy_tick) / (1000.0f * 3600.0f);
    s_last_energy_tick = current_tick;

    /* Accumulate Energy in Watt-hours */
    s_total_energy_Wh += (power_W * dt_hours);

    /* ---------------------------------------------------------
     * 3. ALWAYS TRANSMIT TELEMETRY TO ESP8266
     * --------------------------------------------------------- */
    EspTelemetry_t esp_data = {
        .v_rms = v_mains,
        .i_rms = i_mains,
        .p_real = power_W,
        .s_app = power_W,
        .pf = 1.0f,
        .freq_hz = 50.0f,
        .energy_kwh = s_total_energy_Wh / 1000.0f
    };
    ESP_SendTelemetry(&esp_data);

    /* ---------------------------------------------------------
     * 4. UPDATE LCD BASED ON CURRENT PAGE
     * --------------------------------------------------------- */
    if (s_mode == MODE_RAW)
    {
        u32 cur_mV = raw_to_mV(raw_current_inst);
        u32 vol_mV = raw_to_mV(raw_voltage_inst);

        LCD_GoTo(0, 0);
        sprintf(buf, "MODE: RAW ADC     ");
        LCD_WriteString(buf);

        LCD_GoTo(1, 0);
        sprintf(buf, "I-RAW:%-4u (%lu.%02luV)", raw_current_inst, cur_mV/1000, (cur_mV%1000)/10);
        LCD_WriteString(buf);

        LCD_GoTo(2, 0);
        sprintf(buf, "V-RAW:%-4u (%lu.%02luV)", raw_voltage_inst, vol_mV/1000, (vol_mV%1000)/10);
        LCD_WriteString(buf);
    }
    else if (s_mode == MODE_RMS)
    {
        u32 v_rms_mV = (u32)(v_rms_pin * 1000.0f);
        u32 i_rms_mV = (u32)(i_rms_pin * 1000.0f);

        LCD_GoTo(0, 0);
        LCD_WriteString("MODE: RMS TEST    ");

        LCD_GoTo(1, 0);
        sprintf(buf, "V-RMS Pin: %lu.%03luV", v_rms_mV/1000, v_rms_mV%1000);
        LCD_WriteString(buf);

        LCD_GoTo(2, 0);
        sprintf(buf, "I-RMS Pin: %lu.%03luV", i_rms_mV/1000, i_rms_mV%1000);
        LCD_WriteString(buf);
        
        LCD_GoTo(3, 0);
        sprintf(buf, "Offsets:%lu.%02lu/%lu.%02lu", 
                (u32)s_cal_v, (u32)(s_cal_v*100)%100,
                (u32)s_cal_i, (u32)(s_cal_i*100)%100);
        LCD_WriteString(buf);
    }
    else if (s_mode == MODE_SCALED)
    {
        LCD_GoTo(0, 0);
        LCD_WriteString("MODE: SCALED UNITS");

        LCD_GoTo(1, 0);
        sprintf(buf, "MAINS V: %lu.%lu V   ", (u32)v_mains, (u32)(v_mains * 10) % 10);
        LCD_WriteString(buf);

        LCD_GoTo(2, 0);
        sprintf(buf, "MAINS I: %lu.%02lu A ", (u32)i_mains, (u32)(i_mains * 100) % 100);
        LCD_WriteString(buf);

        LCD_GoTo(3, 0);
        LCD_WriteString("PB8 for POWER PAGE->");
    }
    else if (s_mode == MODE_POWER)
    {
        LCD_GoTo(0, 0);
        LCD_WriteString("MODE: POWER & ENERGY");

        LCD_GoTo(1, 0);
        sprintf(buf, "POWER : %lu.%02lu W   ", (u32)power_W, (u32)(power_W * 100) % 100);
        LCD_WriteString(buf);

        LCD_GoTo(2, 0);
        sprintf(buf, "ENERGY: %lu.%03lu Wh  ", (u32)s_total_energy_Wh, (u32)(s_total_energy_Wh * 1000) % 1000);
        LCD_WriteString(buf);

        LCD_GoTo(3, 0);
        LCD_WriteString("PB8 -> Back to RAW  ");
    }
}
