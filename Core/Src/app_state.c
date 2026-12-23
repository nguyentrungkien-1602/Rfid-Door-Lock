/*
 * app_state.c
 *
 * Global application state instance + low-level door/servo helpers.
 *
 * Created: 2026
 */

#include "app_state.h"

/* ===== Global state (zero-initialised by C runtime) ===== */
AppState g_state = {
    .card_count = 0,
    .door_open  = 0,
    .door_time  = 0,
    .spi_mutex  = NULL,
};

/* ===== Servo ===== */
void Servo_SetAngle(uint8_t angle)
{
    /* pulse width: 500 us (0 deg) to 2500 us (180 deg) */
    uint16_t pulse = 500U + ((uint32_t)angle * 2000U) / 180U;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, pulse);
}

/* ===== Door helpers ===== */
void Door_Open(void)
{
    Servo_SetAngle(SERVO_ANGLE_OPEN);
    g_state.door_open = 1;
    g_state.door_time = osKernelSysTick();
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_14, GPIO_PIN_SET);   /* status LED on */
}

void Door_Close(void)
{
    Servo_SetAngle(SERVO_ANGLE_CLOSED);
    g_state.door_open = 0;
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_14, GPIO_PIN_RESET); /* status LED off */
}