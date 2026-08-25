/*
 * app_tasks.h
 *
 * FreeRTOS task handles, keypad helpers, password check, and Menu_Init.
 *
 * Created: 2026
 */

#ifndef INC_APP_TASKS_H_
#define INC_APP_TASKS_H_

#include "app_menu.h"
#include "app_cards.h"
#include "app_event.h"
#include "rc522.h"
#include "cmsis_os.h"

/* ===== Task handles ===== */
extern osThreadId keypadTaskHandle;
extern osThreadId rfidTaskHandle;

/**
 * Binary semaphore released by HAL_GPIO_EXTI_Callback when RC522 IRQ fires.
 * RFID_Task blocks on this semaphore instead of polling with osDelay.
 */
extern osSemaphoreId rfidIrqSemaphore;

/* ===== Keypad ===== */
char    Keypad_Scan  (void);
char    Keypad_GetKey(void);

/* ===== Password ===== */
/** Prompts user via keypad; returns 1 if input matches stored password. */
uint8_t CheckPassword(void);

/* ===== Menu initialisation ===== */
/** Build menu tree + assign action handlers. Call before osKernelStart(). */
void Menu_Init(void);

/* ===== RTOS tasks ===== */
void Keypad_Task(void const *argument);
void RFID_Task  (void const *argument);

#endif /* INC_APP_TASKS_H_ */