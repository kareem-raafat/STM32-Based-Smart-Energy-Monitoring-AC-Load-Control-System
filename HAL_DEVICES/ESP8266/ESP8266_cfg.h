/*
 * ESP8266_cfg.h
 *
 * Hardware bindings for the STM32 → ESP8266 UART link.
 *
 * The ESP8266 runs custom firmware (Arduino / PlatformIO) that owns the
 * relay GPIO and the WiFi stack. The STM32 just exchanges line-based
 * ASCII frames over UART with that firmware. NO AT COMMAND PARSING here.
 *
 * Wiring (already configured in CubeMX):
 *      STM32 PA9  (USART1 TX)  →  ESP-01 RX
 *      STM32 PA10 (USART1 RX)  ←  ESP-01 TX
 *      Common GND (mandatory)
 *
 * Both ends are 3.3 V; no level shifter required. Cross TX/RX as shown.
 *
 * Power: ESP-01 needs ~470 µF + 100 nF at its VCC pin or it will brown
 * out during TX bursts and look like a firmware bug.
 */

#ifndef HAL_DEVICES_ESP8266_ESP8266_CFG_H_
#define HAL_DEVICES_ESP8266_ESP8266_CFG_H_

#include "stm32f1xx_hal.h"
#include "../../SERVICES/system_config.h"

/* CubeMX-generated handle. Defined in main.c.                          */
extern UART_HandleTypeDef huart1;

#define ESP_UART_HANDLE             (&huart1)
#define ESP_BAUD                    SYS_ESP_BAUD               /* 115200 */
#define ESP_AT_TIMEOUT_MS           SYS_ESP_AT_TIMEOUT_MS      /* 2000   */
#define ESP_RX_BUFFER_SIZE          SYS_ESP_RX_BUFFER_SIZE     /* 256    */

/* Frame terminator used by the ASCII line protocol. Must match what
 * the ESP-side firmware emits. \n alone is enough; \r is ignored.      */
#define ESP_FRAME_TERMINATOR        '\n'

/* Maximum length of a single command frame received from ESP, including
 * terminator. Anything longer is dropped and the line buffer reset.    */
#define ESP_MAX_LINE_LEN            64u

#endif /* HAL_DEVICES_ESP8266_ESP8266_CFG_H_ */
