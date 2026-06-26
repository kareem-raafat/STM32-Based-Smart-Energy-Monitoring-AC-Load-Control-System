/*
 * ESP8266.c
 *
 * Simplest-path implementation:
 *
 *   - TX is blocking. snprintf into a stack buffer, HAL_UART_Transmit it,
 *     done. ~7 ms per 80-byte line at 115200 baud — fine at 1 Hz publish.
 *
 *   - RX is polled. Every call to ESP_PollCommand drains up to one line's
 *     worth of bytes from the UART, appending each into a static line
 *     buffer. When '\n' arrives, parse and return the corresponding
 *     EspCommand_t. If the buffer overflows, drop and reset.
 *
 *   - No interrupts, no DMA, no callbacks. The trade-off: if the main
 *     loop blocks for >~1 ms, we may drop received bytes (the F103 USART
 *     RX register holds only one byte and overruns silently). Acceptable
 *     for the prototype because:
 *       * the rest of the loop is bounded (sample + math + LCD ≈ a few ms),
 *       * the ESP only sends rare command lines,
 *       * the prof can later upgrade to IRQ RX as a documented improvement.
 *
 * Line protocol (line ::= command '\n'):
 *
 *     command ::= "RLY,ON"
 *               | "RLY,OFF"
 *               | "RST,E"
 *               | "PING"
 */

#include "ESP8266.h"
#include "ESP8266_cfg.h"
#include "stm32f1xx_hal.h"

#include <stdio.h>
#include <string.h>

/* ----- internal state ---------------------------------------------------- */

static char s_line[ESP_MAX_LINE_LEN];
static u32  s_line_len = 0u;

/* ----- helpers ----------------------------------------------------------- */

static EspCommand_t parse_command(const char* s)
{
    /* skip leading whitespace / stray \r from CRLF endings */
    while ((*s == ' ') || (*s == '\r') || (*s == '\t')) s++;

    if      (strncmp(s, "RLY,ON",  6) == 0) return ESP_CMD_RELAY_ON;
    else if (strncmp(s, "RLY,OFF", 7) == 0) return ESP_CMD_RELAY_OFF;
    else if (strncmp(s, "RST,E",   5) == 0) return ESP_CMD_RESET_ENERGY;
    else if (strncmp(s, "PING",    4) == 0) return ESP_CMD_STATUS_REQ;
    else                                    return ESP_CMD_UNKNOWN;
}

/* ----- public API -------------------------------------------------------- */

Std_ReturnType ESP_Init(void)
{
    s_line_len = 0u;
    return E_OK;
}

Std_ReturnType ESP_SendTelemetry(const EspTelemetry_t* tx)
{
    if (tx == NULL_PTR) return E_INVALID;

    char buf[128];
    int n = snprintf(buf, sizeof(buf),
                     "T,V=%.2f,I=%.2f,P=%.1f,S=%.1f,PF=%.2f,F=%.1f,E=%.3f\n",
                     (double)tx->v_rms,
                     (double)tx->i_rms,
                     (double)tx->p_real,
                     (double)tx->s_app,
                     (double)tx->pf,
                     (double)tx->freq_hz,
                     (double)tx->energy_kwh);
    if ((n <= 0) || (n >= (int)sizeof(buf))) return E_NOK;

    HAL_StatusTypeDef st = HAL_UART_Transmit(ESP_UART_HANDLE,
                                             (uint8_t*)buf,
                                             (u16)n,
                                             ESP_AT_TIMEOUT_MS);
    return (st == HAL_OK) ? E_OK : E_NOK;
}

EspCommand_t ESP_PollCommand(void)
{
    EspCommand_t cmd = ESP_CMD_NONE;

    /* Drain at most one full line's worth of bytes per call. The bound
     * keeps each iteration of the main loop well below the sample-period
     * budget even if the ESP floods us. */
    for (u32 guard = 0u; guard < ESP_MAX_LINE_LEN; ++guard)
    {
        u8 byte;
        HAL_StatusTypeDef st = HAL_UART_Receive(ESP_UART_HANDLE,
                                                &byte, 1u, 0u);
        if (st != HAL_OK) break;   /* HAL_TIMEOUT == no byte ready */

        if (byte == ESP_FRAME_TERMINATOR)
        {
            s_line[s_line_len] = '\0';
            cmd = parse_command(s_line);
            s_line_len = 0u;
            break;                  /* one command per poll */
        }

        if (s_line_len < (ESP_MAX_LINE_LEN - 1u))
        {
            s_line[s_line_len++] = (char)byte;
        }
        else
        {
            s_line_len = 0u;        /* overflow → drop the line */
        }
    }
    return cmd;
}
