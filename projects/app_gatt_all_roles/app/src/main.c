/**
 ****************************************************************************************
 *
 * @file arch_main.c
 *
 * @brief Main loop of the application.
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 *
 ****************************************************************************************
 */
#include "rwip_config.h" // RW SW configuration
#include "arch.h"      // architectural platform definitions
#include <stdio.h>
#include <stdlib.h>    // standard lib functions
#include <stddef.h>    // standard definitions
#include <stdint.h>    // standard integer definition
#include <stdbool.h>   // boolean definition
#include <string.h>   // boolean definition
#include <ctype.h>
#include "rwip.h"      // RW SW initialization
#include "prf.h"      // RW SW initialization
#include "rwble.h"

#include "intc.h"      // Interrupt initialization
#if PLF_UART
#include "uart.h"      // UART initialization
#if PLF_UART2
#include "uart2.h"      // UART2 initialization
#endif // PLF_UART2
#endif //PLF_UART
#include "flash.h"     // Flash initialization
#include "led.h"       // Led initialization
#if (BLE_EMB_PRESENT || BT_EMB_PRESENT)
//#include "rf.h"        // RF initialization
#endif // BLE_EMB_PRESENT || BT_EMB_PRESENT

#if (BLE_APP_PRESENT)
#include "app.h"       // application functions
#endif

#if (NVDS_SUPPORT)
#include "nvds.h"         // NVDS definitions
#endif
#if(USB_DRIVER)
#include "driver_usb.h"
#endif
#include "reg_access.h"
#include "boot.h"
#include "dbg.h"
#include "icu.h"
#include "user_config.h"
#include "co_utils.h" 
#include "gpio.h"
#include "icu.h"
#include "wdt.h"
#include "spi.h"
#include "adc.h"
#include "uart2.h"
#include "aon_rtc.h"
#include "lcd360g.h"
#include "oads.h"
#include "rf.h"
#include "pwm.h"

#if(TIMER0_DRIVER)
#include "timer0.h" 
#endif

#if(TIMER_DRIVER)
#include "driver_timer.h" 
#endif

#include "i2c.h"
#include "sd.h"
#include "ff.h"
#include "system.h"

static void stack_integrity_check(void)
{
	if ((REG_PL_RD(STACK_BASE_UNUSED)!= BOOT_PATTERN_UNUSED))
	{
		while(1)
		{
			uart_printf("Stack_Integrity_Check STACK_BASE_UNUSED fail!\r\n");
		}
	}

	if ((REG_PL_RD(STACK_BASE_SVC)!= BOOT_PATTERN_SVC))
	{
		while(1)
		{
			uart_printf("Stack_Integrity_Check STACK_BASE_SVC fail!\r\n");
		}
	}

	if ((REG_PL_RD(STACK_BASE_FIQ)!= BOOT_PATTERN_FIQ))
	{
		while(1)
		{
			uart_printf("Stack_Integrity_Check STACK_BASE_FIQ fail!\r\n");
		}
	}

	if ((REG_PL_RD(STACK_BASE_IRQ)!= BOOT_PATTERN_IRQ))
	{
		while(1)
		{
			uart_printf("Stack_Integrity_Check STACK_BASE_IRQ fail!\r\n");
		}
	}
}

static void rom_env_init(struct rom_env_tag *api)
{
	memset(&rom_env,0,sizeof(struct rom_env_tag));
	rom_env.prf_get_id_from_task = prf_get_id_from_task;
	rom_env.prf_get_task_from_id = prf_get_task_from_id;
	rom_env.prf_init = prf_init;
	rom_env.prf_create = prf_create;
	rom_env.prf_cleanup = prf_cleanup;
	rom_env.prf_add_profile = prf_add_profile;
	
	rom_env.rwip_reset = rwip_reset;
	rom_env.platform_reset = platform_reset;
    rom_env.rwble_sleep_wakeup_end = rwble_sleep_wakeup_end;
    rom_env.stack_printf=uart2_printf;
	//rom_env.assert_err = assert_err;
	//rom_env.assert_param = assert_param;
	//rom_env.Read_Uart_Buf = Read_Uart_Buf;
	//rom_env.uart_clear_rxfifo = uart_clear_rxfifo;
}

/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */
#if PLF_UART		////Added
// Creation of uart external interface api
const struct rwip_eif_api uart_api =
{
    uart_read,
    uart_write,
    uart_flow_on,
    uart_flow_off,
};
#endif

void bdaddr_env_init(void)
{
	struct bd_addr co_bdaddr;
	flash_read_data(&co_bdaddr.addr[0],0x7E000,6);
	if(co_bdaddr.addr[0]!=0xff ||co_bdaddr.addr[1]!=0xff||
	        co_bdaddr.addr[2]!=0xff||co_bdaddr.addr[3]!=0xff||
	        co_bdaddr.addr[4]!=0xff||co_bdaddr.addr[5]!=0xff )
	{
		memcpy(&co_default_bdaddr,&co_bdaddr,6);
	}        
}

#if (PLF_DEBUG)
void assert_err(const char *condition, const char * file, int line)
{
	uart_printf("%s,condition %s,file %s,line = %d\r\n",__func__,condition,file,line);
}

void assert_param(int param0, int param1, const char * file, int line)
{
	uart_printf("%s,param0 = %d,param1 = %d,file = %s,line = %d\r\n",__func__,param0,param1,file,line);
}

void assert_warn(int param0, int param1, const char * file, int line)
{
	uart_printf("%s,param0 = %d,param1 = %d,file = %s,line = %d\r\n",__func__,param0,param1,file,line);
}

void dump_data(uint8_t* data, uint16_t length)
{
	uart_printf("%s,data = %d,length = %d,file = %s,line = %d\r\n",__func__,data,length);
}

#endif //PLF_DEBUG



void platform_reset(uint32_t error)
{   
    uart_printf("reset error = %x\r\n", error);
    // Disable interrupts
    GLOBAL_INT_STOP();
    
    // Restart FW
    cpu_reset();    
}

uint8_t system_mode;
void sys_mode_init(uint8_t mode)
{
	system_mode = mode;
}
uint8_t get_sys_mode(void)
{
	return system_mode;
}
void enter_dut_fcc_mode(void)
{
	while(1)
	{
		// schedule all pending events
		rwip_schedule();
        #if (VIRTUAL_UART_H4TL == 1)
		uart_h4tl_data_switch();
	    #endif
	}
}

/*****/

FRESULT lsdir(char* path)
{
	FRESULT res;
	DIR dir;
//	UINT i;
	static FILINFO fno;
	
	res = f_opendir(&dir, path);														/* Open the directory */
	if (res == FR_OK) {
			for (;;) {
					res = f_readdir(&dir, &fno);										/* Read a directory item */
					if (res != FR_OK || fno.fname[0] == 0) break;		/* Break on error or end of dir */
					if (fno.fattrib & AM_DIR) 
					{                    /* It is a directory */
//							uart_printf("[DIR] %s/%s\n", path, fno.fname);
							uart_printf("[DIR] %s\n", fno.fname);

//							i = strlen(path);
//							sprintf(&path[i], "/%s", fno.fname);
//							res = lsdir(path);												/* Enter the directory */
//							if (res != FR_OK) break;
//							path[i] = 0;
					} else {																				/* It is a file. */
//							uart_printf("[FILE] %s/%s (%ul bytes)\n", path, fno.fname, fno.fsize);
							uart_printf("[FIL] %s (%u byte)\n", fno.fname, fno.fsize);

					}
			}
			f_closedir(&dir);
	}

	return res;
}

extern uint8_t 	hrm_val,
								bat_lvl;

volatile uint8_t statled1_cnt = 0,
								 tmrdelay_gen_cnt = 0;
uint8_t dev_batlvl = 0;

uint16_t timestamp_cnt = 0,
				 device_status = 0;
uint8_t recording_flag = 0,
				final_packet_flag = 0,
				sensor_rd_flag = 0,
				polar_statupd_flg = 0,
				polar_connected_flag = 0,
				polar_info_rd_flag = 0,
				system_ready_flag = 0,
				dev_batlvl_rd_flag = 0,
				dev_battlow_flag = 0,
				dev_pwroff_flag = 0,
				cgps_update_auto_flag = 0,
				card_mem_lo_flag = 0,
				file_upload_flag = 0,all_file_upload_flag = 0,
				card_access_err_flag = 0,
				http_rsperr_flag = 0,
				btn1_shortpress_flag = 0,
				btn2_shortpress_flag = 0,
				btn1_longpress_flag = 0,
				btn2_longpress_flag = 0;

uint8_t motion_sensor_data_count = 0;

/* Shared state for recording and file operations, accessed by button action handlers */
static FATFS	s_fat_fs;
static FIL		s_rec_file;
static uint16_t	s_file_idx_cnt = FILENAME_START_IDX;
static char		s_filename[12];
static uint8_t	s_dev_mac[6];

/* SD write deferral — set inside sensor block, executed outside it so sensor
 * reads are never delayed by f_write() latency (typically 1-20ms per 512 B). */
static uint8_t s_sd_wr_pending = 0;   /* 1 = a 512-byte block is waiting to be written */
static uint8_t s_sd_wr_blk    = 0;   /* which 512-byte block in dat_buff (0-3) */
#define SD_SYNC_PERIOD         10     /* call f_sync() every N completed packets (~10 sec) */
static uint8_t s_sync_ctr     = 0;
								
uint8_t dat_buff[PACKET_TOL_LEN];		//512x5
uint8_t dat_tmp[512];
char ccid[30];
char imei[25];
char rfid[8];
char polarname[8];	// = "829CF024";

uint8_t i2c_test_flg = 0;
uint8_t cmd[2] = {0x0,0x0};

/* ============================================================
 * Button action handlers — called from main loop when flags are set.
 * Heavy operations (file I/O, delays, AT commands) belong here,
 * NOT in interrupt context.
 * ============================================================ */

static void btn1_shortpress_action(void)
{
	FILINFO fsinfo;
	FRESULT res;

	if(0 == dev_battlow_flag)
	{
		if(recording_flag == 0)		/* start recording */
		{
			buzz_request(10);   /* 10 × 100ms = 1s confirmation beep, non-blocking */

			f_mount(&s_fat_fs, "", 0);
			lsdir("");

			while(s_file_idx_cnt <= FILE_NUMBER_MAX)
			{
				sprintf(s_filename, "rec%03d.dat", s_file_idx_cnt);

				res = f_stat(s_filename, &fsinfo);
				if(res == FR_OK)
				{
					uart_printf("File %s already exists..\r\n", s_filename);
					s_file_idx_cnt += 1;
					continue;
				}
				else if(res == FR_NO_FILE)
				{
					uart_printf("File name %s available.\r\n", s_filename);
					break;
				}
				else
				{
					statled1_cnt = 3;
					uart_printf("File name allocating error: %d \r\n", res);
					goto shortpress_end;
				}
			}

			if(s_file_idx_cnt > FILE_NUMBER_MAX)
			{
				statled1_cnt = 3;
				uart_printf("Too many files on card.\r\n");
				s_file_idx_cnt = FILENAME_START_IDX;
			}
			else
			{
				if(cgps_update_auto())
				{
					statled1_cnt = 6;
					uart_printf("Unable to start GPS. Recording aborted..\r\n");
				}
				else
				{
					res = f_open(&s_rec_file, s_filename, FA_CREATE_NEW | FA_WRITE);
					if(res == FR_OK)
					{
						uart_printf("File %s created on sd.\r\n", s_filename);
						memcpy(dat_buff + RFID_IDX, rfid, sizeof(rfid));
						timestamp_cnt = 0;
						uart_printf("Recording started .. \r\n");
						recording_flag = 1;
						clear_uart_buffer();
					}
					else
					{
						statled1_cnt = 3;
						uart_printf("Unable to create new file name: %d\r\n", res);
						cgps_update_stop();
					}
				}
			}
			shortpress_end:;
		}
		else		/* stop recording */
			final_packet_flag = 1;
	}
}

static void btn1_longpress_action(void)
{
	FRESULT res;
	FILINFO fsinfo;
	uint8_t http_upd_rsp = 0;

	if(recording_flag == 0)
	{
		buzz_request(10);   /* 1s confirmation beep, non-blocking */
		all_file_upload_flag = 1;

		gpio_set(STATLED2_PIN, !0);

		at_command_send("at+cgsetv=43,0\r\n", "OK", 100);
		at_command_send("at+cgsetv=41,1\r\n", "OK", 100);

		if(ATCMD_OK == at_command_send("at+ipr=2000000\r\n", "OK", 100))
		{
			uart2_init(2000000);
			uart_printf("uart2 baud rate is now changed to 2000000.\r\n");
		}

		do
		{
			if(cgps_update_auto_flag)
				if(cgps_update_stop())
				{
					uart_printf("Uploading aborted: GPS running in background..\r\n");
					break;
				}

			if(http_config())
			{
				uart_printf("Uploading aborted: HTTP config error..\r\n");
				break;
			}

			f_mount(&s_fat_fs, "", 0);
			lsdir("");

			uart_printf("Uploading all files...\r\n");
			s_file_idx_cnt = 1;
			while(s_file_idx_cnt <= FILE_NUMBER_MAX)
			{
				sprintf(s_filename, "rec%03d.dat", s_file_idx_cnt);
				uart_printf("Uploading %s...\r\n", s_filename);

				res = f_stat(s_filename, &fsinfo);
				if(FR_NO_FILE == res)
				{
					uart_printf("%s: NOT exists\r\n", s_filename);
					s_file_idx_cnt += 1;
				}
				else if(FR_OK == res)
				{
					http_upd_rsp = http_upload(&s_rec_file, s_filename, s_dev_mac);
					if(0x64 < http_upd_rsp)
					{
						res = http_upd_rsp - 0x64;
						card_access_err_flag = 1;
						break;
					}
					else
					{
						if(RSP_OK == http_upd_rsp)
						{
							f_unlink(s_filename);
							s_file_idx_cnt += 1;
						}
						else
						{
							http_rsperr_flag = 1;
							s_file_idx_cnt += 1;
							continue;
//							break;
						}
					}
				}
				else
				{
					card_access_err_flag = 1;
					break;
				}
			}

			if(http_rsperr_flag)
			{
				statled1_cnt = 10;
				uart_printf("Uploading completed with HTTP server rsp error.. %d\r\n", http_upd_rsp);
				break;
			}

			if(card_access_err_flag)
			{
				statled1_cnt = 3;
				uart_printf("Uploading aborted: Card access err.. %d\r\n", res);
				break;
			}

			uart_printf("Uploading completed with NO err.\r\n");
		} while(0);

		while(statled1_cnt) continue;

		at_command_send("at+cgsetv=41,0\r\n", "OK", 100);
		dev_pwroff_flag = 1;

		if(ATCMD_OK != at_command_send("AT\r\n", "OK", 2000))
			goto POWERDWN;
		simcom_module_pwroff();
		delay_msec(30000);
		POWERDWN:
		gpio_set(MCU_PWREN_PIN, 0);
		while(1);
	}
}

/* Lightweight ISR-safe callbacks: only set deferred flags, no blocking ops */
static void on_btn1_shortpress(void)
{
	btn1_shortpress_flag = 1;
}

static void on_btn1_longpress(void)
{
	btn1_longpress_flag = 1;
}

/* ============================================================ */

void enter_normal_app_mode(void)
{
	FRESULT res;
	UINT nbyte;
	const char *polar_config_file_name = "polarid.txt";

	/* Register ISR callbacks — lightweight, just set action flags */
	btn1_shortpress_cb_register(on_btn1_shortpress);
	btn1_longpress_cb_register(on_btn1_longpress);

	//simcom module pwron init
	simcom_module_init();

	flash_read_data(&s_dev_mac[0],0x7E000,6);
	uart_printf("mac: %x ",s_dev_mac[0]);
	uart_printf("%x ",s_dev_mac[1]);
	uart_printf("%x ",s_dev_mac[2]);
	uart_printf("%x ",s_dev_mac[3]);
	uart_printf("%x ",s_dev_mac[4]);
	uart_printf("%x\r\n",s_dev_mac[5]);

	//Buffer mem structure init
	memset(dat_buff,0x0,sizeof(dat_buff));
	memset(s_filename,0,sizeof(s_filename));

	get_ccid(ccid);
	get_imei(imei);

	*(dat_buff +PACKET_START_IDX) 		= PACKET_START >>8;
	*(dat_buff +PACKET_START_IDX +1)	= PACKET_START &0xff;
	memcpy(dat_buff +PACKET_MAC_IDX,s_dev_mac,6);
	memcpy(dat_buff +CCID_IDX, ccid,sizeof(ccid));
	memcpy(dat_buff +IMEI_IDX, imei,sizeof(imei));

	//icm sensors initialisation
	icm_sens_config_all();
	uart_printf("device_status = %x\r\n",device_status);

	//file sys init
	f_mount(&s_fat_fs,"",0);
	lsdir("");

	/* Get volume information and free clusters of default drive 0 */
//	res = f_getfree("", &fre_clust, &fs);
////    if (res) die(res);
//	if(res)
//		uart_printf("Error getting vol info: %d\r\n",res);
//	else
//	{
//		/* Get total sectors and free sectors */
//		tot_sect = (fs->n_fatent - 2) * fs->csize;
//		fre_sect = fre_clust * fs->csize;
//		
//		/* Print the free space (assuming 512 bytes/sector) */
//		uart_printf("%10lu KiB total drive space.\n%10lu KiB available.\n", tot_sect / 2, fre_sect / 2);

//		if((fre_sect >> 11) < CARD_LO_MEM_IN_MB)
//		{
//			uart_printf("Not enough memory on card.\r\n");
//			card_mem_lo_flag = 1;	/////
//		}
//	}
	
		do
	{
		res = f_open(&s_rec_file,polar_config_file_name,FA_OPEN_EXISTING | FA_READ);
		if(res != FR_OK)
		{
			uart_printf("Polarid file open error.. %d\r\n",res);
			break;
		}

		res = f_read(&s_rec_file,polarname,POLAR_ID_LEN,&nbyte);
		if((res != FR_OK) || (nbyte != POLAR_ID_LEN))
		{
			uart_printf("Polar ID read failed.. %d - %d\r\n",res,nbyte);
			f_close(&s_rec_file);
			break;
		}

		f_close(&s_rec_file);
		uart_printf("%s\r\n",polarname);

	}while(0);
								
	//RFID init
		extern volatile uint8_t uart_rx_done;
		extern uint8_t uart_rx_buf[];
		extern void clear_uart_buffer(void);

	 char * pch_fr, * pch_ed;
			uint16_t rfid_crc = 0x0;

//	uart_send("$O#",3);
	
	while(1)
	{
			/* ===== Button event processing — highest priority in loop ===== */
			if(btn1_shortpress_flag)
			{
				btn1_shortpress_flag = 0;
				btn1_shortpress_action();
			}
			if(btn1_longpress_flag)
			{
				btn1_longpress_flag = 0;
				btn1_longpress_action();
			}
			/* ============================================================== */

			if(dev_batlvl_rd_flag)
			{
				dev_batlvl_rd_flag = 0;
				bat_fuel_gauge_soc_read();
			}
			
			if(polar_statupd_flg)
			{
				polar_statupd_flg = 0;
				if(polar_connected_flag)
					uart2_send("at+cgsetv=43,1\r\n",16);
				else
					uart2_send("at+cgsetv=43,0\r\n",16);
			}
				
			
			//Polar device battlvl
			if(polar_info_rd_flag)
			{
				polar_info_rd_flag = 0;
				polar_info_rd();
			}		
			
			if(recording_flag == 0)
			{
				if(uart_rx_done)
				{
//					uart_printf("\r\n----\r\n%s\r\n----\r\n",uart_rx_buf);
						memset(rfid,0x0,sizeof(rfid));

					do
					{
						uart_printf("%s\n",uart_rx_buf);
						pch_fr = strstr((const char *)uart_rx_buf,"$F");
						if(pch_fr == NULL)
							break;
						pch_ed = strstr(pch_fr,"#");
						if(pch_ed == NULL)
							break;
						if(*(pch_fr +RFID_PAKLEN -1) != *pch_ed)
							break;
						
						rfid_crc = *(pch_fr +1);
						for(int i=2;i<17;++i)
							rfid_crc ^= *(pch_fr +i);
						if(rfid_crc != ( (*(pch_fr +17) - (isdigit(*(pch_fr +17))?48:55)) *16 
														+(*(pch_fr +18) - (isdigit(*(pch_fr +18))?48:55))		))
							break;
					
						rfid[0] =  ((*(pch_fr +2) -48)*100 +(*(pch_fr +3) -48)*10 +(*(pch_fr +4) -48)) & 0xff;
						rfid[1] = (((*(pch_fr +2) -48)*100 +(*(pch_fr +3) -48)*10 +(*(pch_fr +4) -48)) >>8*1) &0xff;
						
//						memcpy(pch_fr +5,"999999999999",12);
						rfid[2] =	0xff&
											((*(pch_fr + 7) -48)*1000000000
											+(*(pch_fr + 8) -48)*100000000
											+(*(pch_fr + 9) -48)*10000000
											+(*(pch_fr +10) -48)*1000000
											+(*(pch_fr +11) -48)*100000
											+(*(pch_fr +12) -48)*10000
											+(*(pch_fr +13) -48)*1000
											+(*(pch_fr +14) -48)*100
											+(*(pch_fr +15) -48)*10
											+(*(pch_fr +16) -48)*1);
						
						rfid[3] =	0xff&
											(((*(pch_fr + 5) -48)*100000000000 >>8) + ((*(pch_fr + 6) -48)*10000000000 >>8) +
											(((*(pch_fr + 7) -48)*1000000000
												+(*(pch_fr + 8) -48)*100000000
												+(*(pch_fr + 9) -48)*10000000
												+(*(pch_fr +10) -48)*1000000
												+(*(pch_fr +11) -48)*100000
												+(*(pch_fr +12) -48)*10000
												+(*(pch_fr +13) -48)*1000
												+(*(pch_fr +14) -48)*100
												+(*(pch_fr +15) -48)*10
												+(*(pch_fr +16) -48)*1) >>8));									

						rfid[4] =	0xff&
											((((*(pch_fr + 5) -48)*100000000000 >>8) + ((*(pch_fr + 6) -48)*10000000000 >>8) +
											(((*(pch_fr + 7) -48)*1000000000
												+(*(pch_fr + 8) -48)*100000000
												+(*(pch_fr + 9) -48)*10000000
												+(*(pch_fr +10) -48)*1000000
												+(*(pch_fr +11) -48)*100000
												+(*(pch_fr +12) -48)*10000
												+(*(pch_fr +13) -48)*1000
												+(*(pch_fr +14) -48)*100
												+(*(pch_fr +15) -48)*10
												+(*(pch_fr +16) -48)*1) >>8))>>8);					
													 
						rfid[5] = 0xff&
											(
											(
											((*(pch_fr + 5) -48)*(100000000000	>>8)
											+(*(pch_fr + 6) -48)*(10000000000	>>8)	
											+(*(pch_fr + 7) -48)*(1000000000		>>8))
											+(*(pch_fr + 8) -48)*(100000000	>>8)
											+(*(pch_fr + 9) -48)*(10000000	>>8)
											+(*(pch_fr +10) -48)*(1000000		>>8)
											+(*(pch_fr +11) -48)*(100000		>>8)
											+(*(pch_fr +12) -48)*(10000			>>8)
											+(*(pch_fr +13) -48)*(1000			>>8)
											+(*(pch_fr +14) -48)*(100				>>8)
											+(*(pch_fr +15) -48)*(10				>>8)
											+(*(pch_fr +16) -48)*(1					>>8))	>>16);
													 
						rfid[6] =	 0xff&
											(
											(
											((*(pch_fr + 5) -48)*(100000000000	>>16) 
											+(*(pch_fr + 6) -48)*(10000000000	>>16)
											+(*(pch_fr + 7) -48)*(1000000000		>>16))
											+(*(pch_fr + 8) -48)*(100000000	>>16)
											+(*(pch_fr + 9) -48)*(10000000	>>16)
											+(*(pch_fr +10) -48)*(1000000		>>16)
											+(*(pch_fr +11) -48)*(100000		>>16)
											+(*(pch_fr +12) -48)*(10000			>>16)
											+(*(pch_fr +13) -48)*(1000			>>16)
											+(*(pch_fr +14) -48)*(100				>>16)
											+(*(pch_fr +15) -48)*(10				>>16)
											+(*(pch_fr +16) -48)*(1					>>16))	>>16);						
											
//						rfid[7] = 0x00;

						btn1_shortpress_flag = 1;						
						
						for(uint8_t i=0;i<8;++i)
							uart_printf("%02x ",rfid[i]);
						uart_printf("\r\n");
					}while(0);
					
					clear_uart_buffer();
				}
			}
			else
			{
			//Recording data
					if(2 == sensor_rd_flag)
					{
						sensor_rd_flag = 0;
						icm_sens_read_all(motion_sensor_data_count);
						motion_sensor_data_count += 1;
						
						if(1 == motion_sensor_data_count)
						{
							*(dat_buff +PACKET_TIMESTAMP_IDX) 		= timestamp_cnt >>8;
							*(dat_buff +PACKET_TIMESTAMP_IDX +1) 	= timestamp_cnt &0xff;				
							*(dat_buff +DEVICE_STATUS_IDX) 		= device_status >>8;
							*(dat_buff +DEVICE_STATUS_IDX +1) = device_status &0xff;
							*(dat_buff +DEVICE_BATT_IDX) 			= dev_batlvl;
							*(dat_buff +POLAR_STATUS_IDX) 		= polar_connected_flag;
							*(dat_buff +POLAR_BATT_IDX) 			= bat_lvl;
							*(dat_buff +POLAR_HRM_IDX) 				= hrm_val;					
			
							/* Copy latest GPS line captured by UART2 ISR into packet.
							 * cgps_data_fresh is set to 1 by uart2_isr() when a complete
							 * +CGPSINFO: line has been received; cleared here after use. */
							if(cgps_data_fresh)
							{
								memcpy(dat_buff +CGPS_INFO_HEAD_IDX, cgps_line_buf, CGPSINFO_BUF_SIZE);
								cgps_data_fresh = 0;
								
								uart_printf("dbg - %s \n",cgps_line_buf);		
							}
						}
						/* Schedule each 512-byte block for deferred write as soon as
						 * the block is fully populated. Trigger counts are derived from
						 * the last sample that writes into each 512-byte region:
						 *   block 0 (bytes    0-511): header + samples 0-8   → count 10
						 *   block 1 (bytes  512-1023): samples 9-19          → count 20
						 *   block 2 (bytes 1024-1535): samples 20-29         → count 30
						 *   block 3 (bytes 1536-2047): samples 30-40         → count 41
						 * Block 4 is written inline at count 50 so the end-of-recording
						 * close/cleanup can follow immediately without extra deferral. */
						else if(10 == motion_sensor_data_count)
						{
							s_sd_wr_blk = 0;  s_sd_wr_pending = 1;
						}
						else if(20 == motion_sensor_data_count)
						{
							s_sd_wr_blk = 1;  s_sd_wr_pending = 1;
						}
						else if(30 == motion_sensor_data_count)
						{
							s_sd_wr_blk = 2;  s_sd_wr_pending = 1;
						}
						else if(41 == motion_sensor_data_count)
						{
							s_sd_wr_blk = 3;  s_sd_wr_pending = 1;
							uart_printf("Dbgcnt:%04d\r\n", timestamp_cnt);
						}
						else if(50 == motion_sensor_data_count)
						{
							/* Last block written inline so f_close() can follow without
							 * waiting for an extra deferred-write loop iteration. */
							memcpy(dat_tmp, dat_buff + 512*4, 512);
							res = f_write(&s_rec_file, dat_tmp, 512, &nbyte);
							if(res != FR_OK)
								uart_printf("Failed to write. %d\r\n", res);

							motion_sensor_data_count = 0;
							timestamp_cnt += 1;

							/* Periodic sync — every SD_SYNC_PERIOD packets (~10 sec) */
							s_sync_ctr += 1;
							if(s_sync_ctr >= SD_SYNC_PERIOD)
							{
								s_sync_ctr = 0;
								f_sync(&s_rec_file);
							}

							if((timestamp_cnt >= FILE_MAX_LEN) || (final_packet_flag))
							/* *** RECORDING STOPPED *** */
							{
								f_close(&s_rec_file);
								cgps_update_stop();
								final_packet_flag = 0;
								recording_flag    = 0;
								s_sync_ctr        = 0;
								memset(rfid, 0x0, sizeof(rfid));
								gpio_set(STATLED2_PIN, 0);
								clear_uart_buffer();
								uart_printf("Recording ended .. \r\n");
								buzz_request(10);   /* 1s end-of-recording beep, non-blocking */
							}
						}
					}
			}
			
			/* ===== Deferred SD write ============================================
			 * Executes the pending 512-byte block write OUTSIDE the sensor-read
			 * block so that sensor reads are never delayed by f_write() latency.
			 * If f_write() takes longer than one 20ms sensor interval the ISR will
			 * have already re-set sensor_rd_flag, and the sensor read fires
			 * immediately at the top of the next loop iteration with no data loss.
			 * ================================================================== */
			if(recording_flag && s_sd_wr_pending)
			{
				s_sd_wr_pending = 0;
				memcpy(dat_tmp, dat_buff + (uint16_t)s_sd_wr_blk * 512, 512);
				res = f_write(&s_rec_file, dat_tmp, 512, &nbyte);
				if(res != FR_OK)
					uart_printf("Failed to write blk%d. %d\r\n", s_sd_wr_blk, res);
			}

			/*** SDK ***/
      // schedule all pending events
			rwip_schedule();
      //adc_get_value(1);
			oad_updating_user_section_pro();
      // Checks for sleep have to be done with interrupt disabled
			GLOBAL_INT_DISABLE();
      // Check if the processor clock can be gated
 #if 0//(!USB_DRIVER)  
			if( NO_SLEEP!=icu_get_sleep_mode() )
			{
				switch(rwip_sleep())
				{
					case RWIP_DEEP_SLEEP:        
					{    
						// add here platform specific deep sleep code  
						if(MCU_REDUCE_VO_SLEEP==icu_get_sleep_mode())
						{
								cpu_reduce_voltage_sleep();         
								cpu_wakeup();
						}
						else if(MCU_IDLE_SLEEP==icu_get_sleep_mode())
						{
								cpu_idle_sleep();
						}
						else if(MCU_DEEP_SLEEP==icu_get_sleep_mode())
						{
								////before deepsleep use (deep_sleep_wakeup_set)  config gpio wakeup mcu
								////deep_sleep_wakeup_set(0X10);
								deep_sleep();
						}
					}
					break;
					case RWIP_CPU_SLEEP:
					{   
							// Wait for interrupt
							cpu_idle_sleep(); 
					}
					break;
					case RWIP_ACTIVE:
					default:
					{
							// nothing to do.
					} break;
				}
			}
#endif        
        // Checks for sleep have to be done with interrupt disabled
			GLOBAL_INT_RESTORE();
			stack_integrity_check();
	}
}

int main(void)
{
    icu_init();
    
    wdt_disable();

    intc_init();

    sys_mode_init(NORMAL_MODE);
       
    //uart_stack_register(uart2_printf);
    
    gpio_config(0x00,INPUT,PULL_HIGH); 
    Delay_ms(1);
    if(0==gpio_get_input(0x00))
    {
        Delay_ms(10);
        if(0==gpio_get_input(0x00))
            sys_mode_init(DUT_FCC_MODE);
    }
    
    #if(!USB_DRIVER)
    uart_init(9600);
    #endif
    uart2_init(SIMCOM_NORM_SPEED);//

    gpio_init(); 
		
		Timer_Initial(0,0,0);
    //timer_init();
    
    flash_init();

    bdaddr_env_init();
		co_default_bdaddr.addr[0]=0x68;
    srand(co_default_bdaddr.addr[0]+co_default_bdaddr.addr[5]);
    
#if (NVDS_SUPPORT)
    nvds_init();
#endif 
    rom_env_init(&rom_env);
    // Initialize RW SW stack
    rwip_init(0);
    
    uart_printf("rw_main  start!!!=%x,%x \r\n",EM_BLE_END);

    if((system_mode & DUT_FCC_MODE) == DUT_FCC_MODE) //dut mode
		{
			uart_printf("enter_dut_fcc_mode \r\n");
			GLOBAL_INT_START();
			mcu_clk_switch(MCU_CLK_80M);
			enter_dut_fcc_mode();
		}
		else //normal mode
		{
			uart_printf("enter_normal_app_mode \r\n");
			icu_set_sleep_mode(MCU_REDUCE_VO_SLEEP);
			mcu_clk_switch(MCU_CLK_64M); 

		 // void timer0_test_demo(void);
		 //  timer0_test_demo();
			#if(AON_RTC_DRIVER)   
			aon_rtc_init();
			#endif
			#if(SPI_DRIVER)    
			spi_init(0,1,0);
			#endif
			
			#if I2C_DRIVER
			i2c_init(0,0);
			#else
			extern void i2cs_init(void);
			i2cs_init();
			#endif

			#if(ADC_DRIVER) 
			adc_init(1,1);
			#endif

			#if(USB_DRIVER)
			usb_init(1);
			#endif
							
			GLOBAL_INT_START();
			 
			enter_normal_app_mode();
		}
}

const struct rwip_eif_api* rwip_eif_get(uint8_t idx)
{
    const struct rwip_eif_api* ret = NULL;
    switch(idx)
    {
		#if PLF_UART		////
        case 0:
        {
            ret = &uart_api;
        }
        break;
		#endif
        default:
        {
            ASSERT_INFO(0, idx, 0);
        }
        break;
    }
    return ret;
}




