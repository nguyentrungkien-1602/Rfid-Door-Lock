/*
 * app_menu.c
 *
 * Menu navigation (Next/Prev/Enter/Back) and TFT display logic.
 * Action handlers and menu tree initialisation live in app_tasks.c.
 *
 * Created: 2026
 */

#include "app_menu.h"
#include <stdio.h>

/* ===== Active navigation pointers ===== */
MenuItem *current_menu  = NULL;
MenuItem *selected_item = NULL;

/* ===== Navigation ===== */

void Menu_Next(void)
{
    if (selected_item && selected_item->next)
        selected_item = selected_item->next;
}

void Menu_Prev(void)
{
    if (!current_menu || !current_menu->child) return;

    MenuItem *tmp = current_menu->child;
    if (tmp == selected_item) return;   /* already at first item */

    while (tmp->next && tmp->next != selected_item)
        tmp = tmp->next;

    selected_item = tmp;
}

void Menu_Enter(void)
{
    if (selected_item && selected_item->child) {
        current_menu  = selected_item;
        selected_item = current_menu->child;
    }
}

void Menu_Back(void)
{
    if (current_menu && current_menu->parent) {
        selected_item = current_menu;
        current_menu  = current_menu->parent;
    }
}

/* ===== Display ===== */

void TFT_DrawMenu(void)
{
    if (!current_menu) return;

    TFT_DrawString(10, 10, (char *)current_menu->name,
                   &Font_11x16_times, CYAN, BLACK);

    MenuItem *item = current_menu->child;
    int y = 40;

    while (item) {
        if (item == selected_item) {
            TFT_DrawString(10, y, ">",              &Font_11x16_times, GREEN, BLACK);
            TFT_DrawString(30, y, (char *)item->name, &Font_11x16_times, GREEN, BLACK);
        } else {
            TFT_DrawString(10, y, " ",              &Font_11x16_times, BLACK, BLACK);
            TFT_DrawString(30, y, (char *)item->name, &Font_11x16_times, WHITE, BLACK);
        }
        item = item->next;
        y   += 30;
    }

    /* Show card count inside the Settings submenu */
    if (current_menu == &menu_setting) {
        char buf[40];
        snprintf(buf, sizeof(buf), "So the da luu: %d", g_state.card_count);
        TFT_DrawString(10, 200, buf, &Font_11x16_times, YELLOW, BLACK);
    }
}