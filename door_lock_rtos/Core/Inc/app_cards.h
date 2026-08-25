/*
 * app_cards.h
 *
 * Card-list management (RAM) and Flash persistence.
 *
 * Created: 2026
 */

#ifndef INC_APP_CARDS_H_
#define INC_APP_CARDS_H_

#include "app_state.h"

/* ===== Card list operations ===== */
uint8_t           compare_uid(const uint8_t *a, const uint8_t *b);
int               find_card  (const uint8_t *uid);
void              add_card   (const uint8_t *uid);
void              delete_card(const uint8_t *uid);

/* ===== Flash persistence ===== */
/** @return HAL_OK on success, HAL_ERROR / HAL_TIMEOUT on failure */
HAL_StatusTypeDef Flash_Write(void);
void              Flash_Read (void);

#endif /* INC_APP_CARDS_H_ */