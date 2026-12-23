/*
 * app_event.h
 *
 * UART JSON event reporting to ESP32.
 *
 * Created: 2026
 */

#ifndef INC_APP_EVENT_H_
#define INC_APP_EVENT_H_

#include "app_state.h"

/**
 * @brief Send a JSON event line to ESP32 via UART.
 * @param event   Event name string e.g. "ACCESS_GRANTED"
 * @param method  Access method e.g. "RFID" or "PASSWORD"
 * @param uid     4-byte UID pointer, or NULL if not applicable
 */
void Send_Event    (const char *event, const char *method, const uint8_t *uid);

/** @brief Send all stored card UIDs as a BOOT telemetry message. */
void Send_All_Cards(void);

#endif /* INC_APP_EVENT_H_ */