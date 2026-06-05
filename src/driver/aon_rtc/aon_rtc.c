/**
****************************************************************************************
* @addtogroup RTC
* @ingroup beken corp
* @brief RTC
* @author Alen
*
* This is the driver block for RTC
* @{
****************************************************************************************
*/


#include <stdint.h>        // standard integer definition
#include <string.h>        // string manipulation
#include <stddef.h>        // standard definition
#include "aon_rtc.h"
#include "user_config.h"
#include "BK3633_RegList.h"
#include "uart2.h"

#include "gpio.h"
#include "system.h"

extern void pwm_mode_pwm_demo_fn(uint16_t , uint8_t , uint8_t );

extern uint8_t recording_flag,
							 dev_battlow_flag,
							 polar_connected_flag,
							 polar_info_rd_flag,
							 dev_batlvl_rd_flag,
							 dev_pwroff_flag,
							 cgpsinfo_rd_flag,
							 system_ready_flag,
							 cgps_update_auto_flag,
							 sensor_rd_flag,
							 all_file_upload_flag,
							 file_upload_flag,
							 button_debounce_cnt,
							 button1_pressed_flag,
							 button2_pressed_flag,
							 btn1_shortpress_flag,
							 btn1_longpress_flag,
							 btn2_longpress_flag,
							 servrsp_parsing_flag;
extern volatile uint8_t statled1_cnt,
												tmrdelay_gen_cnt;

uint8_t	button1_press_hold_sec_count,
				button2_press_hold_sec_count;

static void (*btn1_longpress_action_cb)(void) = NULL;

void btn1_longpress_cb_register(void (*cb)(void))
{
	btn1_longpress_action_cb = cb;
}

/* One-shot buzzer countdown driven by the 100ms RTC tick.
 * Set by buzz_request(), decremented in aon_rtc_isr(). */
static uint8_t s_buzz_on_cnt = 0;

void buzz_request(uint8_t ticks_100ms)
{
	s_buzz_on_cnt = ticks_100ms;
	buzz_ctrl(1);   /* start immediately; ISR will turn off after countdown */
}
uint16_t	rec_timestamp = 0,
					polar_rd_sec_count = POLAR_BATLVL_UPD_TIME_PER -60,	//first reading, 5 sec after connected
					dev_batlvl_rd_sec_count = DEV_BATLVL_UPD_TIME_PER;

#if(AON_RTC_DRIVER)

void aon_rtc_init(void)
{
    setf_rtc_aon_Reg0x0_rtc_clk_en ;  //enable rtc clk
#ifdef __HID_TSET__
    addrtc_aon_Reg0x1 = AON_RTC_8MS;//AON_RTC_1000MS;//AON_RTC_UP_VALUE;// set up_val
    addrtc_aon_Reg0x2 = AON_RTC_8MS;//AON_RTC_1000MS;//set  tick_val
#else
//    addrtc_aon_Reg0x1 = AON_RTC_1000MS;//AON_RTC_UP_VALUE;// set up_val
//    addrtc_aon_Reg0x2 = AON_RTC_1000MS;//set  tick_val
      addrtc_aon_Reg0x1 = AON_RTC_10MS;//AON_RTC_UP_VALUE;// set up_val
			addrtc_aon_Reg0x2 = AON_RTC_10MS;//set  tick_val
#endif
    setf_rtc_aon_Reg0x0_rtc_aon_int  ;  // clear aon int
    setf_rtc_aon_Reg0x0_rtc_tick_int ;  //clear tick int
    setf_rtc_aon_Reg0x0_rtc_tick_int_en  ;       //rtc tick_int_enable
    setf_rtc_aon_Reg0x0_rtc_aon_int_en	 ;		   // rtc aon_int_enable

    setf_SYS_Reg0x10_int_aon_rtc_en  ;   // rtc int enable

}

unsigned int rtc_cnt=0;

void aon_rtc_isr(void)
{   
		static uint8_t tick_to_sec = 0,
									 tick_to_100msec = 0,
									 led_cnt = 0,err_cnt = 0,buz_cnt = 0;
		static bool led_flg = 0;
	
    setf_rtc_aon_Reg0x0_rtc_tick_int ;     
//    rtc_cnt++;

		tick_to_sec += 1;
		if(tick_to_sec >= 100)		//second
		{
			tick_to_sec -= 100;
//			uart_printf("rtc_cnt=%d\n",rtc_cnt++);
			
			dev_batlvl_rd_sec_count += 1;
			if(dev_batlvl_rd_sec_count >= DEV_BATLVL_UPD_TIME_PER)
			{
				dev_batlvl_rd_flag = 1;
				dev_batlvl_rd_sec_count -= DEV_BATLVL_UPD_TIME_PER;
			}
			
			if(polar_connected_flag)
			{
				polar_rd_sec_count += 1;
				if(polar_rd_sec_count >= POLAR_BATLVL_UPD_TIME_PER)
				{
					polar_info_rd_flag = 1;
					polar_rd_sec_count -= POLAR_BATLVL_UPD_TIME_PER;
				}
			}
//			}
		
//		extern uint8_t dev_batlvl,bat_lvl;
//		uart_printf("Device: %d,Polar: %d\r\n",dev_batlvl,bat_lvl);
		}
		
		tick_to_100msec += 1;
		if(tick_to_100msec >= 10)	//100msec
		{
			tick_to_100msec -= 10;

			/* One-shot buzzer — takes priority over all other buzz patterns */
			uint8_t buzz_held = 0;
			if(s_buzz_on_cnt > 0)
			{
				s_buzz_on_cnt--;
				if(s_buzz_on_cnt == 0)
					buzz_ctrl(0);
				buzz_held = 1;   /* suppress other patterns this tick */
			}

			//Device Btn control
			if(button1_pressed_flag)
			{
				button1_press_hold_sec_count += 1;
				if(button1_press_hold_sec_count>=BTN1_PRESS_HOLD_FUNC_100MS_PER)
				{
					button1_pressed_flag = 0;
				gpio_set_int_mode(BTN1_PIN,RISE_EDGE);
					if(btn1_longpress_action_cb)
					btn1_longpress_action_cb();
				else
					btn1_longpress_flag = 1;
					button1_press_hold_sec_count -= BTN1_PRESS_HOLD_FUNC_100MS_PER;
				}				
			}
			
			if(!buzz_held)   /* skip regular buzz patterns while one-shot is active */
			{
				if(dev_battlow_flag
			 && (recording_flag == 0)
			 && (all_file_upload_flag == 0)
			 && (dev_pwroff_flag == 0))
				{
					buz_cnt += 1;
					if(buz_cnt == BATTLOW_BZ_INTER - 1)
						buzz_ctrl(1);
					else if(buz_cnt >= BATTLOW_BZ_INTER)
					{
						buz_cnt -= BATTLOW_BZ_INTER;
						buzz_ctrl(0);
					}
				}
			}

		//Device LEDs control
		if(statled1_cnt)												//ERROR
		{
//			if(tmrdelay_gen_cnt == 0)
			{
				if(err_cnt == 0)
					err_cnt = statled1_cnt *3 +15;
				if(!buzz_held && err_cnt <= statled1_cnt *3)
					buzz_ctrl(!(err_cnt%3));
				err_cnt -= 1;
				if(err_cnt == 0)
					statled1_cnt = 0;
			}
		}
		else																		//NO ERROR
		{
			if(recording_flag)										//RECORDING
			{
				led_cnt += 1;
				if(led_cnt >= 5)
				{
					led_cnt -= 5;
					gpio_set(STATLED2_PIN,!led_flg);
					led_flg = !led_flg;
				}
			}
			else																		//NOT REC
			{
				if(file_upload_flag || all_file_upload_flag)	//UPLOADing
				{
					;
				}
				else																					//NOT UPLOADing
				{
					if(system_ready_flag)
					{
						;
					}
					else																				//System not ready
					{
						if(!buzz_held)
						{
							buz_cnt += 1;
							if(buz_cnt == STARTUP_BZ_INTER - 1)
								buzz_ctrl(1);
							else if(buz_cnt >= STARTUP_BZ_INTER)
							{
								buz_cnt -= STARTUP_BZ_INTER;
								buzz_ctrl(0);
							}
						}
					}
				}
			}
		}
	}
		
		//Acc & Gyro read ctrl
			if(recording_flag && (sensor_rd_flag < 2))	//generating 50hz 20ms reading intervals
			{
				sensor_rd_flag += 1;
			}

		//10msec base unit
		if(button_debounce_cnt)
			button_debounce_cnt -= 1;

		//    uart_printf("rtc_cnt=%d\n",rtc_cnt++);
    //uart_printf("rtc_cnt=%d\n",ip_slotclk_sclk_getf());
    //ip_slotclk_sclk_setf(0x10000);   
    //uart_printf("rtc_cnt=%d\n",ip_slotclk_sclk_getf());
}

#endif
