/*
 * app_event.c
 *
 * Sends JSON telemetry messages over UART to the ESP32 bridge.
 * Uses snprintf (bounded) instead of sprintf to prevent buffer overflow.
 *
 * Created: 2026
 */

#include "app_event.h"
#include <stdio.h>
#include <string.h>

void Send_Event(const char *event, const char *method, const uint8_t *uid)
{
    char msg[160];

    if (uid != NULL) {
        snprintf(msg, sizeof(msg),
                 "{\"event\":\"%s\",\"method\":\"%s\","
                 "\"uid\":\"%02X %02X %02X %02X\","
                 "\"card_count\":%d}\n",
                 event, method,
                 uid[0], uid[1], uid[2], uid[3],
                 g_state.card_count);
    } else {
        snprintf(msg, sizeof(msg),
                 "{\"event\":\"%s\",\"method\":\"%s\","
                 "\"card_count\":%d}\n",
                 event, method, g_state.card_count);
    }

    HAL_UART_Transmit(&huart1, (uint8_t *)msg, (uint16_t)strlen(msg), 100);
}

void Send_All_Cards(void)
{
    char msg[256];
    char tmp[12];

    snprintf(msg, sizeof(msg),
             "{\"event\":\"BOOT\",\"method\":\"FLASH\",\"cards\":[");

    for (int i = 0; i < g_state.card_count; i++) {
        snprintf(tmp, sizeof(tmp), "\"%02X%02X%02X%02X\"",
                 g_state.card_list[i][0], g_state.card_list[i][1],
                 g_state.card_list[i][2], g_state.card_list[i][3]);
        strncat(msg, tmp, sizeof(msg) - strlen(msg) - 1);
        if (i < g_state.card_count - 1) {
            strncat(msg, ",", sizeof(msg) - strlen(msg) - 1);
        }
    }

    strncat(msg, "]}\n", sizeof(msg) - strlen(msg) - 1);
    HAL_UART_Transmit(&huart1, (uint8_t *)msg, (uint16_t)strlen(msg), 100);
}