/**
****************************************************************************************
*
* @file gpio.c
*
* @brief icu initialization and specific functions
*
* Copyright (C) Beken 2009-2016
*
* $Rev: $
*
****************************************************************************************
*/

#include <string.h>        // string manipulation
#include "gpio.h"
#include "icu.h"
#include "user_config.h"
#include "BK3633_RegList.h"
#include "system.h"

extern void app_gpio_sleep(void);
extern uint8_t  btn1_shortpress_flag,
								btn2_shortpress_flag, 
								button1_press_hold_sec_count,
								button2_press_hold_sec_count;

static GPIO_INT_CALLBACK_T gpio_int_cb = NULL;
static BTN_EVENT_CB_T btn1_shortpress_action_cb = NULL;

void btn1_shortpress_cb_register(BTN_EVENT_CB_T cb)
{
	btn1_shortpress_action_cb = cb;
}

uint8_t button1_pressed_flag = 0,
				button2_pressed_flag = 0,
				button_debounce_cnt = 0;

void btn_nop_cb(void)
{
}

void btn_cb(void)
{
	//Pushbutton interrupt callback
//	extern uint8_t dev_pwroff_flag;
//	if(0 == dev_pwroff_flag)
	{
		if(0 == button_debounce_cnt)
		{
			#ifdef BTN1_PIN
			uint8_t port = ((BTN1_PIN&0xf0)>>4);
			uint8_t  pin = (BTN1_PIN&0xf);

			if(REG_GPIO_WUATOD_STATUS & (1<<(port*8+pin)))
			{
				REG_GPIO_WUATOD_STATUS |= 1<<(port*8+pin);
				
				if(gpio_get_input(BTN1_PIN))	//RISing edge
				{
					button_debounce_cnt = BTN_DEBOUNCE_10MS_PER;
					button1_pressed_flag = 1;
					gpio_set_int_mode(BTN1_PIN,FALL_EDGE);
					}
				else
				{
					button1_pressed_flag = 0;
					button_debounce_cnt = BTN_DEBOUNCE_10MS_PER;
					gpio_set_int_mode(BTN1_PIN,RISE_EDGE);
					if(button1_press_hold_sec_count<=BTN1_SHRT_PRESS_100MS_PER_MAX)
					{
						if(btn1_shortpress_action_cb)
							btn1_shortpress_action_cb();
						else
							btn1_shortpress_flag = 1;
					}
					button1_press_hold_sec_count = 0;
				}

			}
			#endif
			
			#ifdef BTN2_PIN
			port = ((BTN2_PIN&0xf0)>>4);
			pin = (BTN2_PIN&0xf);
			
			if(REG_GPIO_WUATOD_STATUS & (1<<(port*8+pin)))
			{
				REG_GPIO_WUATOD_STATUS |= 1<<(port*8+pin);
				if(0 == gpio_get_input(BTN2_PIN)) //FAILing edge
				{
					button_debounce_cnt = BTN_DEBOUNCE_10MS_PER;
					button2_pressed_flag = 1;
					gpio_set_int_mode(BTN2_PIN,RISE_EDGE);			
				}
				else
				{
					button2_pressed_flag = 0;
					button2_press_hold_sec_count = 0;
					button_debounce_cnt = BTN_DEBOUNCE_10MS_PER;
					gpio_set_int_mode(BTN2_PIN,FALL_EDGE);
					btn2_shortpress_flag = 1;
				}
			}
			#endif
		}
	}
}

void gpio_config(uint8_t gpio, Dir_Type dir, Pull_Type pull)
{
    uint32_t  gpio_temp=0;
    uint8_t port = ((gpio&0xf0)>>4);
    uint8_t  pin = (gpio&0xf);

    switch(dir)
    {
        case OUTPUT:	       
            gpio_temp &= ~(1<<GPIO_INPUT_EN);
            gpio_temp &= ~(1<<GPIO_OUTPUT_EN);
            break;        
        case INPUT:
            gpio_temp |= (1<<GPIO_OUTPUT_EN);
            gpio_temp |= (1<<GPIO_INPUT_EN);
            break;
    	case FLOAT:		
    		gpio_temp &= ~(1<<GPIO_INPUT_EN);
            gpio_temp |= (1<<GPIO_OUTPUT_EN);
            break;
        case SC_FUN:		
    		gpio_temp |= (1<<GPIO_2FUN_EN);
            break;
    }

    switch(pull)
    {
    case PULL_HIGH:        
        gpio_temp |= (1<<GPIO_PULL_EN);
        gpio_temp |= (1<<GPIO_PULL_MODE);
        break;
    case PULL_LOW:
        gpio_temp |= (1<<GPIO_PULL_EN);
        gpio_temp &= ~(1<<GPIO_PULL_MODE);
        break;
    case PULL_NONE:
        gpio_temp &= ~(1<<GPIO_PULL_EN);
        break;
    }
    *((volatile unsigned long *) (BASEADDR_GPIO+4*(port*8+pin)))=gpio_temp;
    
}

uint8_t gpio_get_input(uint8_t gpio)
{
    uint32_t temp=0;
    uint8_t port = ((gpio&0xf0)>>4);
    uint8_t  pin = (gpio&0xf);

    temp = *((volatile unsigned long *) (BASEADDR_GPIO+4*(port*8+pin)));
	
    return (temp&(1<<GPIO_INPUT_VA));
}

void gpio_set(uint8_t gpio, uint8_t val)
{
    uint32_t temp=0;
    uint8_t port = ((gpio&0xf0)>>4);
    uint8_t  pin = (gpio&0xf);

    temp = *((volatile unsigned long *) (BASEADDR_GPIO+4*(port*8+pin)));
    if(val)
    {
        temp |= (1<<GPIO_OUTPUT_VA);
    }
    else
    {
        temp &= ~(1<<GPIO_OUTPUT_VA);
    }
    *((volatile unsigned long *) (BASEADDR_GPIO+4*(port*8+pin))) = temp;
    
}

void gpio_set_neg(uint8_t gpio)
{
    uint32_t temp=0;
    uint8_t port = ((gpio&0xf0)>>4);
    uint8_t  pin = (gpio&0xf);

    temp = *((volatile unsigned long *) (BASEADDR_GPIO+4*(port*8+pin)));
    temp ^= (1<<GPIO_OUTPUT_VA);
    *((volatile unsigned long *) (BASEADDR_GPIO+4*(port*8+pin))) = temp;

}

void gpio_set_int_mode(uint8_t gpio,uint8_t mode)
{
  //  uint32_t temp=0;
    uint8_t port = ((gpio&0xf0)>>4);
    uint8_t  pin = (gpio&0xf);
    if((port*8+pin)<16)
    {
        REG_GPIO_WUATOD_TYPE &= ~(3<<(2*(port*8+pin)));
        REG_GPIO_WUATOD_TYPE |= mode<<(2*(port*8+pin));
    }
    else
    {
        REG_GPIO_WUATOD_TYPE1 &= ~(3<<(2*((port*8+pin)-16)));
        REG_GPIO_WUATOD_TYPE1 |= mode<<(2*((port*8+pin)-16));
    }
    REG_GPIO_WUATOD_ENABLE |= 1<<(port*8+pin);
    REG_GPIO_WUATOD_STATUS |= 1<<(port*8+pin);
    addPMU_Reg0x3 |= 1<<(port*8+pin);
}


void gpio_init(void)
{
#if DEBUG_HW
#if(DEBUG_HW_DIGITAL)
    SYS_REG0X0C = (0x01 << 5) + (0x01 << 4) + (4);
#else
    SYS_REG0X0C |= (0x01 << 4);
    SYS_REG0X0C |= (0x01 << 5);
#endif    
    gpio_config(0x20,SC_FUN,PULL_NONE);
    gpio_config(0x21,SC_FUN,PULL_NONE);
    gpio_config(0x22,SC_FUN,PULL_NONE);
    gpio_config(0x23,SC_FUN,PULL_NONE);
    gpio_config(0x24,SC_FUN,PULL_NONE);
    gpio_config(0x25,SC_FUN,PULL_NONE);
    gpio_config(0x26,SC_FUN,PULL_NONE);
    gpio_config(0x27,SC_FUN,PULL_NONE);
#if(!DEBUG_HW_DIGITAL)    
    SYS_REG0X0C |= (0x01 << 3);
    SYS_REG0X0C &= ~(0x07 << 0);
    SYS_REG0X0C |= (0x07 << 0);
#endif
#endif

    gpio_config(0x04,OUTPUT,PULL_NONE);
    gpio_config(0x05,OUTPUT,PULL_NONE);
    gpio_config(0x06,OUTPUT,PULL_NONE);
    gpio_config(0x07,OUTPUT,PULL_NONE);


#if GPIO_DBG_MSG
    gpio_config(0x30,OUTPUT,PULL_NONE);
    gpio_config(0x31,OUTPUT,PULL_NONE);
    gpio_config(0x32,OUTPUT,PULL_NONE);
    gpio_config(0x33,OUTPUT,PULL_NONE);
    gpio_config(0x34,OUTPUT,PULL_NONE);
    gpio_config(0x35,OUTPUT,PULL_NONE);
    gpio_config(0x36,OUTPUT,PULL_NONE);
    gpio_config(0x37,OUTPUT,PULL_NONE);
    gpio_config(0x13,OUTPUT,PULL_NONE);
#endif

		//gpio init
//		gpio_config(STATLED1_PIN,OUTPUT,PULL_NONE);				//status led 1 pin; error status
		gpio_config(STATLED2_PIN,OUTPUT,PULL_NONE);				//status led 2 pin; work status
//		gpio_set(STATLED1_PIN,0);					//initial status
		gpio_set(STATLED2_PIN,0);
		
		gpio_config(MCU_PWREN_PIN,OUTPUT,PULL_NONE);
		gpio_config(SIM_PWREN_PIN,OUTPUT,PULL_NONE);
		gpio_set(MCU_PWREN_PIN,1);
//		gpio_set(SIM_PWREN_PIN,1);

		gpio_config(0x33,OUTPUT,PULL_NONE);				//SD cs pin
		gpio_config(BTN1_PIN,INPUT,PULL_NONE);				//bt1 sig, internal pullup
//		gpio_config(BTN2_PIN,INPUT,PULL_NONE); 		//bt2 sig, internal pulldown
		
		gpio_cb_register(btn_cb);
		gpio_set_int_mode(BTN1_PIN,RISE_EDGE);
//		gpio_set_int_mode(BTN2_PIN,FALL_EDGE);
}


void gpio_triger(uint8_t gpio)
{
	gpio_set(gpio, 1);
	gpio_set(gpio, 0);
}


void gpio_cb_register(GPIO_INT_CALLBACK_T cb)
{
	if(cb)
	{
		gpio_int_cb = cb;
	}
}

void gpio_isr(void)
{
    SYS_REG0X10_INT_EN &= ~(0x01 << POS_SYS_REG0X10_INT_EN_GPIO);
    if(gpio_int_cb)
    {
        (*gpio_int_cb)();
    }
		setf_SYS_Reg0x10_int_aon_gpio_en;
}



void gpio_wakeup_config(uint8_t gpio)
{
    gpio_set_int_mode(gpio,FALL_EDGE);  
}

void gpio_wakeup(uint8_t gpio)
{
     uint8_t port = ((gpio&0xf0)>>4);
    uint8_t  pin = (gpio&0xf);

    REG_GPIO_WUATOD_ENABLE &= ~(1<<(port*8+pin));
    REG_GPIO_WUATOD_STATUS=0xffffffff;
}



void DEBUG_MSG(uint8_t x)
{
#if GPIO_DBG_MSG
    gpio_set(0x13,0);

    gpio_set(0x30,(x&0x01));
    gpio_set(0x31,(x&0x02));
    gpio_set(0x32,(x&0x04));
    gpio_set(0x33,(x&0x08));
    gpio_set(0x34,(x&0x10));
    gpio_set(0x35,(x&0x20));
    gpio_set(0x36,(x&0x40));
    gpio_set(0x37,(x&0x80));
    
    gpio_set(0x13,1);
#endif
}










