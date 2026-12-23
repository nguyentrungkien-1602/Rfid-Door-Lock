/*
 * app_cards.c
 *
 * Card-list operations (RAM) and Flash read/write with error checking.
 *
 * Created: 2026
 */

#include "app_cards.h"
#include <string.h>

/* ===== Card List ===== */

uint8_t compare_uid(const uint8_t *a, const uint8_t *b)
{
    for (int i = 0; i < 4; i++) {
        if (a[i] != b[i]) return 0;
    }
    return 1;
}

int find_card(const uint8_t *uid)
{
    for (int i = 0; i < g_state.card_count; i++) {
        if (compare_uid(uid, g_state.card_list[i])) return i;
    }
    return -1;
}

void add_card(const uint8_t *uid)
{
    if (g_state.card_count >= MAX_CARDS) return;
    if (find_card(uid) == -1) {
        memcpy(g_state.card_list[g_state.card_count], uid, 4);
        g_state.card_count++;
    }
}

void delete_card(const uint8_t *uid)
{
    int idx = find_card(uid);
    if (idx == -1) return;
    for (int i = idx; i < g_state.card_count - 1; i++) {
        memcpy(g_state.card_list[i], g_state.card_list[i + 1], 4);
    }
    g_state.card_count--;
}

/* ===== Flash Persistence ===== */

HAL_StatusTypeDef Flash_Write(void)
{
    HAL_StatusTypeDef status;

    status = HAL_FLASH_Unlock();
    if (status != HAL_OK) return status;

    /* Erase sector */
    FLASH_EraseInitTypeDef erase = {
        .TypeErase    = FLASH_TYPEERASE_SECTORS,
        .Sector       = FLASH_USER_SECTOR,
        .NbSectors    = 1,
        .VoltageRange = FLASH_VOLTAGE_RANGE_3,
    };
    uint32_t sector_error;
    status = HAL_FLASHEx_Erase(&erase, &sector_error);
    if (status != HAL_OK) { HAL_FLASH_Lock(); return status; }

    /* Pack into FlashData */
    FlashData fdata;
    fdata.count = g_state.card_count;
    memcpy(fdata.cards,    g_state.card_list, sizeof(g_state.card_list));
    memcpy(fdata.password, g_state.password,  PASSWORD_LEN + 1);

    /* Write byte by byte */
    uint32_t addr = FLASH_USER_START_ADDR;
    uint8_t *ptr  = (uint8_t *)&fdata;
    for (uint32_t i = 0; i < sizeof(FlashData); i++) {
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE, addr++, ptr[i]);
        if (status != HAL_OK) { HAL_FLASH_Lock(); return status; }
    }

    return HAL_FLASH_Lock();
}

void Flash_Read(void)
{
    FlashData fdata;
    uint32_t  addr = FLASH_USER_START_ADDR;
    uint8_t  *ptr  = (uint8_t *)&fdata;

    for (uint32_t i = 0; i < sizeof(FlashData); i++) {
        ptr[i] = *(uint8_t *)addr++;
    }

    /* Validate — first write sets defaults if Flash was never programmed */
    if (fdata.count > MAX_CARDS || (uint8_t)fdata.password[0] == 0xFF) {
        g_state.card_count = 0;
        memcpy(g_state.password, DEFAULT_PASSWORD, PASSWORD_LEN + 1);
        Flash_Write();
        return;
    }

    g_state.card_count = fdata.count;
    memcpy(g_state.card_list, fdata.cards,    sizeof(g_state.card_list));
    memcpy(g_state.password,  fdata.password, PASSWORD_LEN + 1);
}