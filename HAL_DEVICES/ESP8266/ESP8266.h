/*
 * ESP8266.h
 *
 * HAL_DEVICES — STM32-side line-protocol driver for the ESP8266.
 *
 * The ESP8266 runs custom firmware (Arduino / PlatformIO) that owns the
 * relay GPIO and the WiFi stack. The STM32 just exchanges line-based
 * ASCII frames over UART with that firmware. NO AT command parsing.
 *
 *   ┌───────────────────────────────────────────────────────────────┐
 *   │                   ESP8266 firmware (separate)                 │
 *   │   - WiFi + MQTT/HTTP                                          │
 *   │   - drives relay GPIO                                         │
 *   │   - sends commands / acks back to STM32                       │
 *   └────────────────────────▲──────────────────────────────────────┘
 *                            │  UART  PA9 ↔ ESP_RX,  PA10 ↔ ESP_TX
 *                            │  115200, 8N1, line-based ASCII, '\n'
 *   ┌────────────────────────▼──────────────────────────────────────┐
 *   │                    ESP8266.c (this driver)                    │
 *   │                                                               │
 *   │   TX:  ESP_SendTelemetry()                                    │
 *   │         snprintf one CSV line, HAL_UART_Transmit (blocking)   │
 *   │                                                               │
 *   │   RX:  ESP_PollCommand()  — called every main-loop iteration  │
 *   │         HAL_UART_Receive(timeout=0) drains any pending bytes, │
 *   │         appends to a static line buffer, parses on '\n'.      │
 *   │         No interrupts. No DMA. No callbacks.                  │
 *   └───────────────────────────────────────────────────────────────┘
 *
 * Wire protocol (full grammar in ESP8266.c):
 *
 *   STM32 → ESP   (telemetry, ~1 Hz):
 *     T,V=220.50,I=1.85,P=408.0,S=410.5,PF=0.99,F=50.0,E=1.234\n
 *
 *   ESP → STM32   (commands, on demand):
 *     RLY,ON\n     ESP turned the relay on  (informational)
 *     RLY,OFF\n    ESP turned the relay off (informational)
 *     RST,E\n      reset the energy counter
 *     PING\n       request immediate telemetry frame
 *
 * HAL functions used in ESP8266.c:
 *   HAL_UART_Transmit            blocking TX of one telemetry line
 *   HAL_UART_Receive (timeout=0) non-blocking 1-byte read (returns
 *                                HAL_TIMEOUT immediately if RXNE clear)
 */

#ifndef HAL_DEVICES_ESP8266_ESP8266_H_
#define HAL_DEVICES_ESP8266_ESP8266_H_

#include "../../SERVICES/StdTypes.h"

/* --------------------------------------------------------------------------
 * Telemetry payload — one snapshot of the meter's state.
 * Field names match the CSV grammar above.
 * -------------------------------------------------------------------------- */
typedef struct {
    f32 v_rms;      /* V    */
    f32 i_rms;      /* A    */
    f32 p_real;     /* W    */
    f32 s_app;      /* VA   */
    f32 pf;         /* -    */
    f32 freq_hz;    /* Hz   */
    f32 energy_kwh; /* kWh  */
} EspTelemetry_t;

/* --------------------------------------------------------------------------
 * Commands the ESP can send us.
 * -------------------------------------------------------------------------- */
typedef enum {
    ESP_CMD_NONE         = 0,  /* no complete line received this poll  */
    ESP_CMD_RELAY_ON,          /* RLY,ON                               */
    ESP_CMD_RELAY_OFF,         /* RLY,OFF                              */
    ESP_CMD_RESET_ENERGY,      /* RST,E                                */
    ESP_CMD_STATUS_REQ,        /* PING                                 */
    ESP_CMD_UNKNOWN            /* line received but unrecognised       */
} EspCommand_t;

/* --------------------------------------------------------------------------
 * ESP_Init
 *
 * Resets the internal RX line buffer. Must be called AFTER
 * MX_USART1_UART_Init() (the HAL handle must already exist).
 * -------------------------------------------------------------------------- */
Std_ReturnType ESP_Init(void);

/* --------------------------------------------------------------------------
 * ESP_SendTelemetry
 *
 * Formats a CSV telemetry line and transmits via blocking UART TX.
 * Cost ~7 ms at 115200 baud. Acceptable at 1 Hz publish rate.
 * -------------------------------------------------------------------------- */
Std_ReturnType ESP_SendTelemetry(const EspTelemetry_t* tx);

/* --------------------------------------------------------------------------
 * ESP_PollCommand
 *
 * Non-blocking. Drains any bytes currently sitting in the UART RX
 * register (RXNE). Returns:
 *   ESP_CMD_NONE   no complete line received yet
 *   ESP_CMD_<...>  one complete line received and parsed
 *
 * Call from the main super-loop. Never call from an ISR.
 * -------------------------------------------------------------------------- */
EspCommand_t ESP_PollCommand(void);

#endif /* HAL_DEVICES_ESP8266_ESP8266_H_ */
