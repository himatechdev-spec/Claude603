/**
 ****************************************************************************************
 *
 * @file app_key.c
 *
 * @brief Application Key (GPIO Interrupt) handling implementation
 *
 * Copyright (C) Beken 2023
 *
 * INTEGRATION NOTES:
 * ==================
 * 
 * The GPIO interrupt handler must be called from the GPIO ISR.
 * To integrate this module with the existing GPIO driver:
 * 
 * 1. In your gpio_isr() function (typically in driver/gpio/gpio.c), add:
 * 
 *    extern void app_key_gpio_interrupt_handler(void);
 * 
 *    In gpio_isr():
 *    if (/* Check if GPIO_KEY_PIN interrupted */)
 *    {
 *        app_key_gpio_interrupt_handler();
 *    }
 * 
 * 2. Or use the existing gpio_cb_register() to register the callback:
 * 
 *    gpio_cb_register(app_key_gpio_interrupt_handler);
 * 
 * 3. Make sure the interrupt handler is declared as static void
 *    and exported as extern void app_key_get_handler() if needed.
 *
 ****************************************************************************************
 */

#include "rwip_config.h"
#include "app_key.h"
#include "gpio.h"
#include "uart.h"
#include "ke_timer.h"

/**
 ****************************************************************************************
 * Key handling definitions
 ****************************************************************************************
 */

/// Debounce time in milliseconds
#define KEY_DEBOUNCE_TIME_MS        20

/// Long press threshold in milliseconds
#define KEY_LONG_PRESS_TIME_MS      1000

/// Key state machine states
typedef enum {
    KEY_STATE_IDLE = 0,             // Key is not pressed
    KEY_STATE_DEBOUNCE,             // Key pressed, waiting for debounce
    KEY_STATE_PRESSED,              // Key confirmed pressed
    KEY_STATE_LONG_PRESS,           // Long press detected
} key_state_t;

/**
 ****************************************************************************************
 * Static variables
 ****************************************************************************************
 */

/// Current key state
static key_state_t key_state = KEY_STATE_IDLE;

/// Key press start time (in system ticks)
static uint32_t key_press_time = 0;

/// Key callback function pointer
static key_callback_t key_callback = NULL;

/// Key press duration
static uint32_t key_press_duration = 0;

/// Timer id for debounce
static uint8_t key_debounce_timer_id = 0xFF;

/// Flag to indicate if interrupt handler is installed
static uint8_t key_int_handler_installed = 0;

/**
 ****************************************************************************************
 * Local functions
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Key debounce timer callback
 *
 * This function is called when the debounce timer expires.
 * It confirms the key state and transitions to the appropriate state.
 ****************************************************************************************
 */
static void app_key_debounce_timer_handler(void)
{
    uart_printf("[KEY] Debounce timer triggered, state=%d\r\n", key_state);
    
    // Read current GPIO level
    uint8_t gpio_level = gpio_get_input(GPIO_KEY_PIN);
    
    if (key_state == KEY_STATE_DEBOUNCE)
    {
        if (gpio_level == 0)  // Key still pressed after debounce
        {
            key_state = KEY_STATE_PRESSED;
            key_press_time = 0;
            uart_printf("[KEY] Key confirmed pressed\r\n");
            
            // Set a timer to detect long press
            ke_timer_set(0xFFFF, TASK_APP, KEY_LONG_PRESS_TIME_MS);
        }
        else  // False alarm, GPIO went back high
        {
            key_state = KEY_STATE_IDLE;
            uart_printf("[KEY] False alarm, returning to idle\r\n");
        }
    }
}

/**
 ****************************************************************************************
 * @brief Long press detection timeout handler
 ****************************************************************************************
 */
static void app_key_long_press_timeout(void)
{
    if (key_state == KEY_STATE_PRESSED)
    {
        uint8_t gpio_level = gpio_get_input(GPIO_KEY_PIN);
        
        if (gpio_level == 0)  // Key still pressed after long press time
        {
            key_state = KEY_STATE_LONG_PRESS;
            uart_printf("[KEY] Long press detected (>%dms)\r\n", KEY_LONG_PRESS_TIME_MS);
            
            // Call the callback with long press event
            if (key_callback != NULL)
            {
                key_callback(KEY_EVENT_LONG_PRESS);
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief GPIO interrupt handler for key pin
 *
 * This function is called when the GPIO interrupt triggers.
 * It implements a state machine with debouncing.
 * 
 * Note: This is called from the gpio_isr() context
 ****************************************************************************************
 */
static void app_key_gpio_interrupt_handler(void)
{
    uint8_t gpio_level = gpio_get_input(GPIO_KEY_PIN);
    
    uart_printf("[KEY] GPIO interrupt triggered, level=%d, state=%d\r\n", gpio_level, key_state);
    
    switch (key_state)
    {
        case KEY_STATE_IDLE:
        {
            if (gpio_level == 0)  // Key pressed (active low)
            {
                key_state = KEY_STATE_DEBOUNCE;
                key_press_time = 0;
                
                // Start debounce timer
                ke_timer_set(0xFFFE, TASK_APP, KEY_DEBOUNCE_TIME_MS);
                
                uart_printf("[KEY] Key pressed, starting debounce timer\r\n");
            }
            break;
        }
        
        case KEY_STATE_PRESSED:
        case KEY_STATE_LONG_PRESS:
        {
            if (gpio_level == 1)  // Key released (active low)
            {
                // Calculate press duration (approximation based on state)
                if (key_state == KEY_STATE_PRESSED)
                {
                    uart_printf("[KEY] Short press detected (<%dms)\r\n", KEY_LONG_PRESS_TIME_MS);
                    
                    // Call the callback with short press event
                    if (key_callback != NULL)
                    {
                        key_callback(KEY_EVENT_SHORT_PRESS);
                    }
                }
                
                // Call release callback
                if (key_callback != NULL)
                {
                    key_callback(KEY_EVENT_RELEASE);
                }
                
                // Clear any pending timers
                ke_timer_clear(0xFFFE, TASK_APP);
                ke_timer_clear(0xFFFF, TASK_APP);
                
                key_state = KEY_STATE_IDLE;
                uart_printf("[KEY] Key released, returning to idle\r\n");
            }
            break;
        }
        
        case KEY_STATE_DEBOUNCE:
        default:
            break;
    }
}

/**
 ****************************************************************************************
 * Global functions
 ****************************************************************************************
 */

void app_key_init(key_callback_t callback)
{
    uart_printf("[KEY] Initializing key interrupt handling\r\n");
    
    // Register the callback
    key_callback = callback;
    
    // Configure GPIO pin as input with pull-up
    // GPIO_KEY_PIN = 0x32 = GPIO50 (P5.2)
    gpio_config(GPIO_KEY_PIN, INPUT, PULL_HIGH);
    
    // Register global GPIO interrupt callback
    // Note: The BK3633 GPIO driver uses a global callback registered via gpio_cb_register()
    // We'll modify this to support per-pin callbacks if needed
    // For now, we need to integrate with the existing GPIO ISR
    
    // Set the GPIO interrupt mode for falling edge (key press)
    // FALL_EDGE = 3 (from gpio.h int_mode enum)
    gpio_set_int_mode(GPIO_KEY_PIN, FALL_EDGE);
    
    // Enable GPIO monitoring on this pin
    // This typically enables the GPIO interrupt
    gpio_set_monitor(GPIO_KEY_PIN);
    
    // Initialize state
    key_state = KEY_STATE_IDLE;
    key_int_handler_installed = 1;
    
    uart_printf("[KEY] Key interrupt initialization complete\r\n");
}

void app_key_enable_interrupt(void)
{
    uart_printf("[KEY] Enabling key interrupt\r\n");
    gpio_set_monitor(GPIO_KEY_PIN);
}

void app_key_disable_interrupt(void)
{
    uart_printf("[KEY] Disabling key interrupt\r\n");
    // Note: The GPIO driver may not support disabling individual GPIO interrupts
    // This is a placeholder for future enhancement
}

void app_key_register_callback(key_callback_t callback)
{
    uart_printf("[KEY] Registering new key callback\r\n");
    key_callback = callback;
}

/**
 ****************************************************************************************
 * Example callback function (can be removed in production)
 ****************************************************************************************
 */

#if 0  // Set to 1 to test the key handler

static void app_key_event_callback(key_event_t event)
{
    switch (event)
    {
        case KEY_EVENT_SHORT_PRESS:
            uart_printf("[KEY_CALLBACK] Short press event\r\n");
            // Handle short press - e.g., toggle BLE advertising
            break;
            
        case KEY_EVENT_LONG_PRESS:
            uart_printf("[KEY_CALLBACK] Long press event\r\n");
            // Handle long press - e.g., enter pairing mode
            break;
            
        case KEY_EVENT_RELEASE:
            uart_printf("[KEY_CALLBACK] Key release event\r\n");
            // Handle key release
            break;
            
        default:
            break;
    }
}

// In main initialization:
// app_key_init(app_key_event_callback);

#endif
