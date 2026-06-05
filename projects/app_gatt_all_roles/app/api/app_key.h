/**
 ****************************************************************************************
 *
 * @file app_key.h
 *
 * @brief Application Key (GPIO Interrupt) handling header file
 *
 * Copyright (C) Beken 2023
 *
 ****************************************************************************************
 */

#ifndef APP_KEY_H_
#define APP_KEY_H_

/**
 ****************************************************************************************
 * @addtogroup APP
 * @{
 ****************************************************************************************
 */

#include <stdint.h>
#include <stdbool.h>

/// GPIO key pin definition
#define GPIO_KEY_PIN        0x32    // GPIO50 (P5.2)

/// Key event types
typedef enum {
    KEY_EVENT_SHORT_PRESS = 0,      // Short press (< 1 second)
    KEY_EVENT_LONG_PRESS,           // Long press (>= 1 second)
    KEY_EVENT_RELEASE,              // Key release
} key_event_t;

/// Key callback function type
typedef void (*key_callback_t)(key_event_t event);

/**
 ****************************************************************************************
 * @brief Initialize GPIO key interrupt handling
 *
 * This function configures the GPIO pin as input with interrupt enabled,
 * and sets up the interrupt handler for key detection.
 *
 * @param callback  Callback function to be called when key events occur
 ****************************************************************************************
 */
void app_key_init(key_callback_t callback);

/**
 ****************************************************************************************
 * @brief Enable key interrupt
 ****************************************************************************************
 */
void app_key_enable_interrupt(void);

/**
 ****************************************************************************************
 * @brief Disable key interrupt
 ****************************************************************************************
 */
void app_key_disable_interrupt(void);

/**
 ****************************************************************************************
 * @brief Register a new key callback function
 *
 * @param callback  Callback function to be called when key events occur
 ****************************************************************************************
 */
void app_key_register_callback(key_callback_t callback);

/**
 *** @}
 ****************************************************************************************
 */

#endif // APP_KEY_H_
