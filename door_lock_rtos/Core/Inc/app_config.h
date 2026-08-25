/*
 * app_config.h
 *
 * Centralised configuration — all magic numbers and compile-time constants.
 * Edit this file instead of hunting for literals spread across source files.
 *
 * Created: 2026
 */

#ifndef INC_APP_CONFIG_H_
#define INC_APP_CONFIG_H_

/* ===== Card Management ===== */
#define MAX_CARDS                10U

/* ===== Door Control ===== */
/** Door stays open for this many RTOS ticks (1 tick = 1 ms default) */
#define DOOR_OPEN_TIMEOUT_MS     5000U
#define SERVO_ANGLE_OPEN         90U
#define SERVO_ANGLE_CLOSED       0U

/* ===== Flash Storage ===== */
/** STM32F401: Sector 5 starts at 0x08020000, size 128 KB */
#define FLASH_USER_SECTOR        FLASH_SECTOR_5
#define FLASH_USER_START_ADDR    0x08020000U

/* ===== Password ===== */
#define PASSWORD_LEN             4U          /* number of digits */
#define DEFAULT_PASSWORD         "1234"

/* ===== Keypad ===== */
#define KEYPAD_DEBOUNCE_MS       150U        /* wait after key detected  */

/* ===== RC522 IRQ Pin ===== */
/* PC4 → EXTI4 — configured as GPIO_EXTI Falling edge in CubeMX */
#define RC522_IRQ_PIN            GPIO_PIN_4   /* PC4 */
#define RC522_IRQ_PORT           GPIOC

#endif /* INC_APP_CONFIG_H_ */
