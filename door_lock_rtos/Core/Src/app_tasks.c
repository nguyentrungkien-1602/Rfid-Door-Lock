/*
 * app_tasks.c
 *
 * - Keypad_Scan / Keypad_GetKey   : low-level keypad scanning
 * - CheckPassword                 : 4-digit PIN verification
 * - Menu node definitions          : menu tree + function-pointer assignment
 * - Menu_Init                     : links the tree and sets initial state
 * - Keypad action handlers        : called via MenuItem.on_enter (no goto!)
 * - RFID action handlers          : called via MenuItem.on_rfid
 * - Keypad_Task                   : navigation + enter actions
 * - RFID_Task                     : card scan + dispatch
 *
 * Created: 2026
 */

#include "app_tasks.h"
#include "rc522.h"
#include "tft_ili9341.h"
#include "font.h"
#include <stdio.h>
#include <string.h>

/* ===== Task handles ===== */
osThreadId keypadTaskHandle;
osThreadId rfidTaskHandle;

/**
 * Binary semaphore: given by HAL_GPIO_EXTI_Callback (RC522 IRQ falling edge).
 * RFID_Task blocks here instead of busy-polling every 100 ms.
 * Timeout = DOOR_OPEN_TIMEOUT_MS so door auto-close still works even without IRQ.
 */
osSemaphoreId rfidIrqSemaphore;

/* ===== Keypad map ===== */
static const char keypad_map[4][4] = {
    { '1', '4', '7', '*' },
    { '2', '5', '8', '0' },
    { '3', '6', '9', '#' },
    { 'A', 'B', 'C', 'D' }
};

/* ===== Forward declarations of static action handlers ===== */
static uint8_t handle_scan_enter       (void);
static uint8_t handle_password_enter   (void);
static uint8_t handle_setting_enter    (void);
static uint8_t handle_add_enter        (void);
static uint8_t handle_delete_enter     (void);
static uint8_t handle_change_pass_enter(void);

static void handle_scan_rfid  (uint8_t *uid, int index);
static void handle_add_rfid   (uint8_t *uid, int index);
static void handle_delete_rfid(uint8_t *uid, int index);

/* ===== Menu nodes ===== */
MenuItem menu_root    = { "MO KHOA CUA RFID", NULL, NULL, NULL, NULL,                        NULL              };
MenuItem menu_scan    = { "QUET THE",          NULL, NULL, NULL, handle_scan_enter,            handle_scan_rfid   };
MenuItem menu_pass    = { "NHAP MAT KHAU",     NULL, NULL, NULL, handle_password_enter,        NULL              };
MenuItem menu_setting = { "CAI DAT",           NULL, NULL, NULL, handle_setting_enter,         NULL              };
MenuItem menu_add     = { "THEM THE",          NULL, NULL, NULL, handle_add_enter,             handle_add_rfid    };
MenuItem menu_delete  = { "XOA THE",           NULL, NULL, NULL, handle_delete_enter,          handle_delete_rfid };
MenuItem menu_change  = { "DOI MAT KHAU",      NULL, NULL, NULL, handle_change_pass_enter,     NULL              };

/* ===== Menu_Init ===== */
void Menu_Init(void)
{
    /* Build linked-list tree */
    menu_root.child     = &menu_scan;

    menu_scan.parent    = &menu_root;
    menu_scan.next      = &menu_pass;

    menu_pass.parent    = &menu_root;
    menu_pass.next      = &menu_setting;

    menu_setting.parent = &menu_root;
    menu_setting.child  = &menu_add;

    menu_add.parent     = &menu_setting;
    menu_add.next       = &menu_delete;

    menu_delete.parent  = &menu_setting;
    menu_delete.next    = &menu_change;

    menu_change.parent  = &menu_setting;

    /* Set initial navigation pointers */
    current_menu  = &menu_root;
    selected_item = menu_root.child;

    /* Draw initial menu (called before RTOS - no mutex needed yet) */
    TFT_DrawMenu();
}

/* ===== Keypad helpers ===== */

char Keypad_Scan(void)
{
    static const uint16_t row_pins[4] = { R1_Pin, R2_Pin, R3_Pin, R4_Pin };
    static const uint16_t col_pins[4] = { C1_Pin, C2_Pin, C3_Pin, C4_Pin };

    for (int i = 0; i < 4; i++) {
        HAL_GPIO_WritePin(GPIOA, R1_Pin | R2_Pin | R3_Pin | R4_Pin,
                          GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOA, row_pins[i], GPIO_PIN_RESET);

        for (int j = 0; j < 4; j++) {
            if (HAL_GPIO_ReadPin(GPIOB, col_pins[j]) == GPIO_PIN_RESET)
                return keypad_map[i][j];
        }
    }
    return 0;
}

char Keypad_GetKey(void)
{
    char key = Keypad_Scan();
    if (key) {
        osDelay(KEYPAD_DEBOUNCE_MS);
        while (Keypad_Scan());   /* wait for key release */
        return key;
    }
    return 0;
}

/* ===== Password input ===== */

uint8_t CheckPassword(void)
{
    int  idx = 0;
    char key;

    while (idx < (int)PASSWORD_LEN) {
        key = Keypad_GetKey();
        if (key >= '0' && key <= '9') {
            g_state.input_pass[idx++] = key;
            osMutexWait(g_state.spi_mutex, osWaitForever);
            TFT_DrawString(10 + idx * 10, 150, "*",
                           &Font_11x16_times, WHITE, BLACK);
            osMutexRelease(g_state.spi_mutex);
        }
    }
    g_state.input_pass[PASSWORD_LEN] = '\0';
    return (strcmp(g_state.input_pass, g_state.password) == 0) ? 1u : 0u;
}

/* =======================================================================
 *  KEYPAD ENTER HANDLERS
 *  Return value: 1 = redraw menu after handler, 0 = skip (UI already set)
 * ====================================================================== */

/* --- QUET THE (Scan card) --- */
static uint8_t handle_scan_enter(void)
{
    osMutexWait(g_state.spi_mutex, osWaitForever);
    TFT_FillScreen(BLACK);
    TFT_DrawMenu();
    TFT_DrawString(10, 170, "VUI LONG QUET THE!",
                   &Font_11x16_times, CYAN, BLACK);
    osMutexRelease(g_state.spi_mutex);
    return 0;   /* leave custom screen visible - skip generic redraw */
}

/* --- NHAP MAT KHAU (Password unlock) --- */
static uint8_t handle_password_enter(void)
{
    osMutexWait(g_state.spi_mutex, osWaitForever);
    TFT_FillScreen(BLACK);
    TFT_DrawString(10, 50, "NHAP MAT KHAU:", &Font_11x16_times, WHITE, BLACK);
    osMutexRelease(g_state.spi_mutex);

    if (CheckPassword()) {
        osMutexWait(g_state.spi_mutex, osWaitForever);
        TFT_DrawString(10, 100, "CUA MO!", &Font_11x16_times, GREEN, BLACK);
        osMutexRelease(g_state.spi_mutex);
        Send_Event("ACCESS_GRANTED", "PASSWORD", NULL);
        osDelay(1000);
        Door_Open();
    } else {
        osMutexWait(g_state.spi_mutex, osWaitForever);
        TFT_DrawString(10, 100, "SAI MAT KHAU!", &Font_11x16_times, RED, BLACK);
        osMutexRelease(g_state.spi_mutex);
        Send_Event("ACCESS_DENIED", "PASSWORD", NULL);
        osDelay(1000);
    }
    return 1;   /* redraw menu */
}

/* --- CAI DAT (Settings - requires password) --- */
static uint8_t handle_setting_enter(void)
{
    osMutexWait(g_state.spi_mutex, osWaitForever);
    TFT_FillScreen(BLACK);
    TFT_DrawString(10, 50, "NHAP MAT KHAU:", &Font_11x16_times, WHITE, BLACK);
    osMutexRelease(g_state.spi_mutex);

    if (CheckPassword()) {
        Menu_Enter();   /* navigate into Settings submenu */
        return 1;
    }

    osMutexWait(g_state.spi_mutex, osWaitForever);
    TFT_DrawString(10, 100, "SAI MAT KHAU!", &Font_11x16_times, RED, BLACK);
    osMutexRelease(g_state.spi_mutex);
    osDelay(1000);
    return 1;
}

/* --- THEM THE (Add card mode) --- */
static uint8_t handle_add_enter(void)
{
    osMutexWait(g_state.spi_mutex, osWaitForever);
    TFT_FillScreen(BLACK);
    TFT_DrawMenu();
    TFT_DrawString(10, 170, "CHO THEM THE!",
                   &Font_11x16_times, CYAN, BLACK);
    osMutexRelease(g_state.spi_mutex);
    return 0;   /* skip generic redraw */
}

/* --- XOA THE (Delete card mode) --- */
static uint8_t handle_delete_enter(void)
{
    osMutexWait(g_state.spi_mutex, osWaitForever);
    TFT_FillScreen(BLACK);
    TFT_DrawMenu();
    TFT_DrawString(10, 170, "CHO XOA THE!",
                   &Font_11x16_times, RED, BLACK);
    osMutexRelease(g_state.spi_mutex);
    return 0;   /* skip generic redraw */
}

/* --- DOI MAT KHAU (Change password) --- */
static uint8_t handle_change_pass_enter(void)
{
    /* Verify old password first */
    osMutexWait(g_state.spi_mutex, osWaitForever);
    TFT_FillScreen(BLACK);
    TFT_DrawString(10, 50, "MAT KHAU CU:", &Font_11x16_times, WHITE, BLACK);
    osMutexRelease(g_state.spi_mutex);

    if (!CheckPassword()) {
        osMutexWait(g_state.spi_mutex, osWaitForever);
        TFT_DrawString(10, 100, "SAI MAT KHAU!", &Font_11x16_times, RED, BLACK);
        osMutexRelease(g_state.spi_mutex);
        osDelay(1000);
        return 1;
    }

    /* Prompt for new password */
    osMutexWait(g_state.spi_mutex, osWaitForever);
    TFT_FillScreen(BLACK);
    TFT_DrawString(10, 50, "NHAP MAT KHAU MOI:", &Font_11x16_times, WHITE, BLACK);
    osMutexRelease(g_state.spi_mutex);

    int  idx = 0;
    char k;
    while (idx < (int)PASSWORD_LEN) {
        k = Keypad_GetKey();
        if (k >= '0' && k <= '9') {
            g_state.password[idx++] = k;
            osMutexWait(g_state.spi_mutex, osWaitForever);
            TFT_DrawString(10 + idx * 10, 120, "*",
                           &Font_11x16_times, WHITE, BLACK);
            osMutexRelease(g_state.spi_mutex);
        }
    }
    g_state.password[PASSWORD_LEN] = '\0';
    Flash_Write();

    osMutexWait(g_state.spi_mutex, osWaitForever);
    TFT_DrawString(10, 160, "DOI MAT KHAU XONG!",
                   &Font_11x16_times, GREEN, BLACK);
    osMutexRelease(g_state.spi_mutex);

    Send_Event("PASSWORD_CHANGED", "PASSWORD", NULL);
    osDelay(1000);
    return 1;
}

/* =======================================================================
 *  RFID ACTION HANDLERS (called from RFID_Task)
 * ====================================================================== */

static void handle_scan_rfid(uint8_t *uid, int index)
{
    char buf_uid[30];
    snprintf(buf_uid, sizeof(buf_uid), "%02X %02X %02X %02X",
             uid[0], uid[1], uid[2], uid[3]);

    if (index != -1) {
        /* Access granted */
        osMutexWait(g_state.spi_mutex, osWaitForever);
        TFT_DrawRect(0, 170, 240, 60, BLACK);
        TFT_DrawString(10, 170, "THE HOP LE, CUA MO!", &Font_11x16_times, GREEN, BLACK);
        TFT_DrawString(10, 200, buf_uid,               &Font_11x16_times, WHITE, BLACK);
        osMutexRelease(g_state.spi_mutex);

        Send_Event("ACCESS_GRANTED", "RFID", uid);
        osDelay(1000);
        Door_Open();
    } else {
        /* Access denied */
        osMutexWait(g_state.spi_mutex, osWaitForever);
        TFT_DrawRect(0, 170, 240, 60, BLACK);
        TFT_DrawString(10, 170, "THE KHONG HOP LE!", &Font_11x16_times, RED,  BLACK);
        TFT_DrawString(10, 200, buf_uid,             &Font_11x16_times, WHITE, BLACK);
        osMutexRelease(g_state.spi_mutex);

        Send_Event("ACCESS_DENIED", "RFID", uid);
        osDelay(1000);

        /* Restore scan prompt */
        osMutexWait(g_state.spi_mutex, osWaitForever);
        TFT_DrawRect(0, 170, 240, 60, BLACK);
        TFT_DrawString(10, 170, "VUI LONG QUET THE!", &Font_11x16_times, CYAN, BLACK);
        osMutexRelease(g_state.spi_mutex);
    }
}

static void handle_add_rfid(uint8_t *uid, int index)
{
    char buf_uid[30];
    snprintf(buf_uid, sizeof(buf_uid), "%02X %02X %02X %02X",
             uid[0], uid[1], uid[2], uid[3]);

    if (index == -1) {
        add_card(uid);
        Flash_Write();

        osMutexWait(g_state.spi_mutex, osWaitForever);
        TFT_DrawRect(0, 170, 240, 60, BLACK);
        TFT_DrawString(10, 170, "DA THEM THE",  &Font_11x16_times, GREEN, BLACK);
        TFT_DrawString(10, 200, buf_uid,        &Font_11x16_times, WHITE, BLACK);
        osMutexRelease(g_state.spi_mutex);

        Send_Event("CARD_ADDED", "RFID", uid);
        osDelay(1000);
    } else {
        osMutexWait(g_state.spi_mutex, osWaitForever);
        TFT_DrawRect(0, 170, 240, 60, BLACK);
        TFT_DrawString(10, 170, "THE DA THEM ROI!", &Font_11x16_times, YELLOW, BLACK);
        TFT_DrawString(10, 200, buf_uid,            &Font_11x16_times, WHITE,  BLACK);
        osMutexRelease(g_state.spi_mutex);
        osDelay(1000);
    }

    /* Restore add prompt */
    osMutexWait(g_state.spi_mutex, osWaitForever);
    TFT_DrawRect(0, 170, 240, 60, BLACK);
    TFT_DrawString(10, 170, "CHO THEM THE!", &Font_11x16_times, CYAN, BLACK);
    osMutexRelease(g_state.spi_mutex);
}

static void handle_delete_rfid(uint8_t *uid, int index)
{
    char buf_uid[30];
    snprintf(buf_uid, sizeof(buf_uid), "%02X %02X %02X %02X",
             uid[0], uid[1], uid[2], uid[3]);

    if (index != -1) {
        delete_card(uid);
        Flash_Write();

        osMutexWait(g_state.spi_mutex, osWaitForever);
        TFT_DrawRect(0, 170, 240, 60, BLACK);
        TFT_DrawString(10, 170, "DA XOA THE!",  &Font_11x16_times, RED,   BLACK);
        TFT_DrawString(10, 200, buf_uid,        &Font_11x16_times, WHITE,  BLACK);
        osMutexRelease(g_state.spi_mutex);

        Send_Event("CARD_DELETED", "RFID", uid);
        osDelay(1000);
    } else {
        osMutexWait(g_state.spi_mutex, osWaitForever);
        TFT_DrawRect(0, 170, 240, 60, BLACK);
        TFT_DrawString(10, 170, "THE CHUA THEM!", &Font_11x16_times, YELLOW, BLACK);
        TFT_DrawString(10, 200, buf_uid,          &Font_11x16_times, WHITE,  BLACK);
        osMutexRelease(g_state.spi_mutex);
        osDelay(1000);
    }

    /* Restore delete prompt */
    osMutexWait(g_state.spi_mutex, osWaitForever);
    TFT_DrawRect(0, 170, 240, 60, BLACK);
    TFT_DrawString(10, 170, "CHO XOA THE!", &Font_11x16_times, RED, BLACK);
    osMutexRelease(g_state.spi_mutex);
}

/* =====================================================================
 *  KEYPAD TASK
 * ==================================================================== */
void Keypad_Task(void const *argument)
{
    char key;

    while (1) {
        key = Keypad_GetKey();

        if (key) {
            uint8_t need_redraw = 1u;

            /* Navigation keys */
            if      (key == 'D') Menu_Next();
            else if (key == 'C') Menu_Prev();
            else if (key == 'B') Menu_Back();

            /* Enter key: dispatch via function pointer */
            else if (key == 'A') {
                if (selected_item && selected_item->on_enter) {
                    need_redraw = selected_item->on_enter();
                } else {
                    Menu_Enter();   /* default: navigate into submenu */
                }
            }

            if (need_redraw) {
                osMutexWait(g_state.spi_mutex, osWaitForever);
                TFT_FillScreen(BLACK);
                TFT_DrawMenu();
                osMutexRelease(g_state.spi_mutex);
            }
        }

        /* Auto-close door after timeout */
        if (g_state.door_open &&
            (osKernelSysTick() - g_state.door_time > DOOR_OPEN_TIMEOUT_MS)) {

            Door_Close();

            osMutexWait(g_state.spi_mutex, osWaitForever);
            TFT_FillScreen(BLACK);
            TFT_DrawMenu();
            /* Restore scan prompt if still in scan mode */
            if (selected_item && selected_item->on_rfid == handle_scan_rfid) {
                TFT_DrawString(10, 170, "VUI LONG QUET THE!",
                               &Font_11x16_times, CYAN, BLACK);
            }
            osMutexRelease(g_state.spi_mutex);
        }

        osDelay(50);
    }
}

/* =====================================================================
 *  RFID TASK  (interrupt-driven via RC522 IRQ pin)
 * ====================================================================
 *
 *  Flow:
 *    1. RC522 IRQ pin goes LOW (falling edge) when a card is detected.
 *    2. HAL_GPIO_EXTI_Callback (stm32f4xx_it.c USER CODE) gives rfidIrqSemaphore.
 *    3. This task unblocks, takes the SPI mutex, reads the UID, dispatches.
 *
 *  Timeout (DOOR_OPEN_TIMEOUT_MS ms):
 *    - Keeps the auto-close watchdog running even if no card is present.
 *    - Acts as a safety fallback in case the IRQ pin is not yet connected
 *      (task wakes every 5 s and calls RC522_Check — no card → skip).
 * ==================================================================== */
void RFID_Task(void const *argument)
{
    uint8_t local_uid[5];

    for (;;) {
        /* Block until RC522 IRQ fires OR timeout for auto-close watchdog */
        osSemaphoreWait(rfidIrqSemaphore, DOOR_OPEN_TIMEOUT_MS);

        /* Auto-close door if timeout elapsed */
        if (g_state.door_open &&
            (osKernelSysTick() - g_state.door_time > DOOR_OPEN_TIMEOUT_MS)) {

            Door_Close();

            osMutexWait(g_state.spi_mutex, osWaitForever);
            TFT_FillScreen(BLACK);
            TFT_DrawMenu();
            if (selected_item && selected_item->on_rfid == handle_scan_rfid) {
                TFT_DrawString(10, 170, "VUI LONG QUET THE!",
                               &Font_11x16_times, CYAN, BLACK);
            }
            osMutexRelease(g_state.spi_mutex);
        }

        /* Skip if current menu item does not accept RFID */
        if (!selected_item || !selected_item->on_rfid) {
            continue;
        }

        /* Read card UID — protected by SPI mutex (shared with TFT) */
        osMutexWait(g_state.spi_mutex, osWaitForever);
        uint8_t result = RC522_Check(local_uid);
        /* Clear RC522 ComIrqReg so IRQ pin returns HIGH (ready for next card) */
        RC522_WriteRegister(RC522_ComIrqReg, 0x7F);
        osMutexRelease(g_state.spi_mutex);

        if (result == MI_OK) {
            int index = find_card(local_uid);
            selected_item->on_rfid(local_uid, index);   /* dispatch via function ptr */
        }
    }
}