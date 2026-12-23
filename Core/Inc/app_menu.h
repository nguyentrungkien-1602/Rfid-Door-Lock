/*
 * app_menu.h
 *
 * Menu tree node definition with function pointers.
 *
 * Each MenuItem carries two optional callbacks:
 *   on_enter  -- called by Keypad_Task when user presses Enter (A key).
 *                Returns 1 to request a menu redraw, 0 to skip (handler
 *                has already set up its own display).
 *   on_rfid   -- called by RFID_Task when a card is presented and this
 *                item is currently selected.  NULL means "ignore RFID".
 *
 * Created: 2026
 */

#ifndef INC_APP_MENU_H_
#define INC_APP_MENU_H_

#include "app_state.h"
#include "tft_ili9341.h"
#include "font.h"

/* ===== Function pointer types ===== */

/** Returns 1 = redraw menu after handler, 0 = skip (handler drew its own UI) */
typedef uint8_t (*KeypadEnterFn)(void);

/** uid[4] = card UID; index = position in card_list (-1 if not found) */
typedef void    (*RfidActionFn )(uint8_t *uid, int index);

/* ===== Menu node ===== */
typedef struct MenuItem {
    const char      *name;
    struct MenuItem *parent;
    struct MenuItem *child;
    struct MenuItem *next;
    KeypadEnterFn    on_enter;  /**< Keypad handler (NULL = default navigate) */
    RfidActionFn     on_rfid;   /**< RFID handler   (NULL = ignore RFID)      */
} MenuItem;

/* ===== Active navigation state ===== */
extern MenuItem *current_menu;
extern MenuItem *selected_item;

/* ===== Menu nodes (defined in app_tasks.c) ===== */
extern MenuItem menu_root;
extern MenuItem menu_scan;
extern MenuItem menu_pass;
extern MenuItem menu_setting;
extern MenuItem menu_add;
extern MenuItem menu_delete;
extern MenuItem menu_change;

/* ===== Navigation ===== */
void Menu_Next (void);
void Menu_Prev (void);
void Menu_Enter(void);
void Menu_Back (void);

/* ===== Display ===== */
void TFT_DrawMenu(void);

/* ===== Init (call once before osKernelStart) ===== */
void Menu_Init(void);

#endif /* INC_APP_MENU_H_ */