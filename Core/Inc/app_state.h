/*
 * app_state.h
 *
 * Central application state.  All runtime variables previously scattered
 * as globals in main.c are consolidated here into one struct.
 *
 * Created: 2026
 */

#ifndef INC_APP_STATE_H_
#define INC_APP_STATE_H_

#include "main.h"        /* stm32f4xx_hal.h + GPIO pin defines */
#include "cmsis_os.h"    /* osMutexId, osKernelSysTick          */
#include "app_config.h"

/* ===== Flash layout ===== */
typedef struct {
    uint8_t count;
    uint8_t cards[MAX_CARDS][4];
    char    password[PASSWORD_LEN + 1];
} FlashData;

/* ===== Application state ===== */
typedef struct {
    uint8_t   card_list[MAX_CARDS][4];
    uint8_t   card_count;

    char      password  [PASSWORD_LEN + 1];
    char      input_pass[PASSWORD_LEN + 1];

    uint8_t   door_open;
    uint32_t  door_time;

    osMutexId spi_mutex;   /* protects shared SPI bus (RC522 + TFT) */
} AppState;

/* Single global state instance (defined in app_state.c) */
extern AppState g_state;

/* ===== HAL handles defined by CubeMX in main.c ===== */
extern SPI_HandleTypeDef  hspi1;
extern TIM_HandleTypeDef  htim3;
extern UART_HandleTypeDef huart1;

/* ===== Servo & door helpers ===== */
void Servo_SetAngle(uint8_t angle);
void Door_Open(void);
void Door_Close(void);

#endif /* INC_APP_STATE_H_ */