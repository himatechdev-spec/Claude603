/* Himtatech Innovation Horse Wellness Monitor 6v0 xx */
/* 2023 June 22 */

#include <stdio.h>
#include <stdlib.h>

#include "gpio.h"
#include "i2c.h"
#include "uart.h"
#include "uart2.h"
#include "system.h"
#include "driver_timer.h"
#include "app.h"
//#include "ff.h"

extern void pwm_mode_pwm_demo_fn(uint16_t , uint8_t , uint8_t );
extern void clear_uart2_buffer(void);

extern volatile uint8_t  uart2_rx_done;
extern uint8_t uart2_rx_buf[];

extern uint16_t	device_status;
uint8_t 	servrsp_parsing_flag = 0;

void buzz_on(uint16_t freq, uint8_t ch)
{
	pwm_mode_pwm_demo_fn(freq,ch,1);
}

void buzz_ctrl(uint8_t sw)
{
	if(0 == sw)
		gpio_config(0x12,INPUT,PULL_LOW);
	else
		gpio_config(0x12,OUTPUT,PULL_NONE);
	
	pwm_mode_pwm_demo_fn(2000,2,sw);

}

void buzz_off(uint16_t freq, uint8_t ch)
{
	pwm_mode_pwm_demo_fn(freq,ch,0);
}

unsigned char at_command_send(char *cmd, 
															char *rsp, 
										unsigned short delay)
{
	char cmd_str[60];
	if(strlen(cmd) < 60)
		uart_printf("%s: %dmsec, %s",__func__,delay,cmd);
	else
	{
		strncpy(cmd_str,cmd,sizeof(cmd_str));
		uart_printf("%s: %dmsec, %s\r\n",__func__,delay,cmd_str);
	}
	
	unsigned char retries = ATCMD_SEND_RETRY;
	char * pch = NULL;//,cmd_str[128];

	clear_uart2_buffer();
	
	do
	{
//		uart_printf("Retry #%d: %s",retries,cmd);	
		uart_printf("Retry #%d: %s <===\r\n",retries,__func__);	
		retries -= 1;
		
		uart2_send(cmd,strlen(cmd));
		delay_msec(delay);
		
//		if(uart2_rx_done)
		{
			pch = strstr((const char*)uart2_rx_buf,rsp);
//			uart_printf("\r\nATCMD %s rtn: %s",cmd,uart2_rx_buf);
			
			if(pch == NULL)								//rsp str not found and repeat
			{
//				clear_uart2_buffer();	
				continue;
			}
			else
			{
				uart_printf("ATcmd ok.\r\n");//rsp str found quit
				return ATCMD_OK;
			}
		}
//		else
//			uart_printf("ATCMD %s timeout ..\r\n",cmd);			
	}
	while(retries);	
	
//	if(0 == retries)
	{
//		uart_printf("ATCMD error %s",cmd);
		uart_printf("ATcmd err.\r\n");

		return ATCMD_ERR; //PARA URL setup error
	}
}

unsigned char at_command_rsp(const char * rsp_str,
												 unsigned short delay)
{
	uart_printf("%s, %dmsec, %s\r\n",__func__,delay,rsp_str);
	
	unsigned char retries = ATCMD_RSP_RETRY;
	char * pch = NULL;
	
	if(0 == strcmp(rsp_str,"+HTTPACTION:"))
		servrsp_parsing_flag = 1;
	
	do
	{
		delay_msec(delay);
		uart_printf("Retry #%d: %s - %s \r\n",retries,__func__,rsp_str);	
		retries -= 1;
		
		pch = strstr((const char*)uart2_rx_buf,rsp_str);
//		uart_printf("%s",uart2_rx_buf);
		if(pch == NULL)
		{
			clear_uart2_buffer();	
			continue;
		}
		else
		{
//			if(0 == strcmp(rsp_str,"+HTTPACTION:"))
			if(servrsp_parsing_flag)
			{
				servrsp_parsing_flag = 0;

				if(strstr(pch,"403"))				//DEVICe not registered
				{
					uart_printf("403 err.\r\n");
					return RSP_403_ERR;
				}
				else if(strstr(pch,"406"))	//Device not linked to horse
				{
					uart_printf("406 err.\r\n");
					return RSP_406_ERR;
				}
				else if(strstr(pch,"417"))	//File format incorrect
				{
					uart_printf("417 err.\r\n");
					return RSP_417_ERR;
				}
				else if(strstr(pch,"500"))	//Internal server err (failed parsing data)
				{
					uart_printf("500 err.\r\n");
					return RSP_500_ERR;
				}
				else if(strstr(pch,"200"))
				{
					uart_printf("200 ok..\r\n");
					return RSP_OK;
				}
				else
				{
					uart_printf("UKN err.\r\n");
					return RSP_UKN_ERR;
				}
			}
			else
			{
				uart_printf("RSP ok..\r\n");
				return RSP_OK;
			}
		}
	}
	while(retries);
	
	if(servrsp_parsing_flag)
		servrsp_parsing_flag = 0;
//	if(0 == retries)
//	{
		uart_printf("%s error\r\n",__func__);
		return RSP_ERR; //PARA URL setup error
//	}
//	return RSP_OK;
}

void simcom_module_init(void)
{
	uint8_t attempts = SIMMODULE_INIT_RETRY;
	
	simcom_module_pwron();
	
	while(attempts-- && (ATCMD_OK != at_command_send("AT\r\n","OK",2000))) ;
	
	if(0 == attempts)	//init failed
	{
		gpio_set(MCU_PWREN_PIN,0);
		while(1);
	}

//	if(ATCMD_OK != at_command_send("at+cgps?\r\n","+CGPS: 1",1000)) 
		at_command_send("at+cgps=0\r\n","OK",80);
		at_command_send("at+cgps=1\r\n","OK",100);

//	if(ATCMD_OK == at_command_send("at+ipr=2000000\r\n","OK",100))
//	{
//		uart2_init(2000000);
//		uart_printf("uart2 baud rate is now changed to 2000000.\r\n");
//	}
	at_command_send("at+cgdrt=43,1\r\n","OK",100);
	at_command_send("at+cgdrt=41,1\r\n","OK",100);
//	at_command_send("at+cgsetv=43,1\r\n","OK",100);	//3
//	at_command_send("at+cgsetv=41,0\r\n","OK",100);
	
//	at_command_send("at+cgdcont=1,\"IP\",\"linksnet\"\r\n","OK",100);
	
	at_command_send("at+uimhotswapon=1\r\n","OK",100);
//	at_command_send("at+uimhotswaplevel=1\r\n","OK",100);
	system_ready_flag = 1;
	buzz_ctrl(0);
}

void simcom_module_pwron(void)
{
	gpio_set(SIM_PWREN_PIN,1);
	delay_msec(600);
	gpio_set(SIM_PWREN_PIN,0);
}

void simcom_module_pwroff(void)
{
	gpio_set(SIM_PWREN_PIN,1);
	delay_msec(2500);
	gpio_set(SIM_PWREN_PIN,0);
}

void get_ccid(char *cid)
{
	char * pch_fr, *pch_bk;
	
	if(ATCMD_OK != at_command_send("at+ccid\r\n","OK",100))
		return ;
	
	memset(cid,0x0,strlen(cid));
	do
	{
		pch_fr = strstr((const char *)uart2_rx_buf,"+CCID:");

		if(pch_fr == NULL)
		{
			uart_printf("pch_fr not found\r\n");
			uart_printf("CCIDINFO: %s\r\n",cid);
			break ;
		}

		pch_bk = strstr(pch_fr,"\r");
		if(pch_bk == NULL)
		{
			uart_printf("pch_bk not found\r\n");
			uart_printf("CCIDINFO: %s\r\n",cid);
			break ;
		}
		
		strncpy(ccid,pch_fr,pch_bk - pch_fr);
		uart_printf("CCIDINFO: %s\r\n",cid);
	}while(0);
	
}

void get_imei(char *ime)
{
	char * pch_fr, *pch_bk;
		
	if(ATCMD_OK != at_command_send("ati\r\n","OK",100))
		return ;
	
	memset(ime,0x0,strlen(ime));
	do
	{
		pch_fr = strstr((const char *)uart2_rx_buf,"IMEI:");

		if(pch_fr == NULL)
		{
			uart_printf("pch_fr not found\r\n");
			uart_printf("IMEIINFO: %s\r\n",ime);
			break ;
		}

		pch_bk = strstr(pch_fr,"\r");
		if(pch_bk == NULL)
		{
			uart_printf("pch_bk not found\r\n");
			uart_printf("IMEIINFO: %s\r\n",ime);
			break ;
		}
		
		strncpy(imei,pch_fr,pch_bk - pch_fr);
		uart_printf("IMEIINFO: %s\r\n",ime);
	}while(0);
	
}

unsigned char http_upload(FIL* fp, 
													char *filename, 
								 unsigned char *macaddr)
{
	char *pch = NULL;
	char cmd_buff[128],
			 datpak_num = 0;
	uint8_t retries = ATCMD_FAILED_RETRY,
					res,
//					pack_sent_flag = 0,
//					back_offset = 0,
					i;
	
	DWORD nbytes = 0,
			 file_size = 0,
			 file_left_pack = 0,
//			 file_rd_buff_count = 0,
			 debug_cnt = 0;
	
	
	res = f_open(fp,filename,FA_OPEN_EXISTING | FA_READ);
	if(res != FR_OK)
	{
		uart_printf("Open file %s err..\r\n",filename);
		return 0x64 +res;
	}
	//File exists
	
	file_size = f_size(fp);
	uart_printf("%s size %ld\r\n",filename,file_size);
	
	file_left_pack = file_size/PACKET_TOL_LEN;
	
	//set URL parameter
	memset(cmd_buff,0,sizeof(cmd_buff));
	sprintf(cmd_buff,"at+httppara=\"URL\",\"%s%s%s\"\r\n",ORIGIN_URL,DAT_URL,filename);
	if(ATCMD_OK != at_command_send(cmd_buff,"OK",50))
	{
		f_close(fp);
		return ATCMD_ERR;
	}

	while(file_left_pack)
	{
		pch = NULL;
		retries = ATCMD_FAILED_RETRY;
		memset(cmd_buff,0,sizeof(cmd_buff));
		
		if(file_left_pack < POST_PACK_NUM) 
			datpak_num = file_left_pack;
		else
			datpak_num = POST_PACK_NUM;

		sprintf(cmd_buff,"at+httpdata=%d,%d\r\n",datpak_num*PACKET_TOL_LEN,(datpak_num > 10)? datpak_num:10);

		uart_printf("at+httpdata cmd sending\r\n");
		do
		{
			uart_printf("Retry #%d:",retries);	
			retries -= 1;	
			
			if(ATCMD_OK != at_command_send(cmd_buff,"DOWNLOAD",30)) continue;

			i = 0;
			while(i < datpak_num)
			{
				uart_printf("%d,%d\r\n",f_tell(fp),file_left_pack);
				res = f_read(fp,dat_buff,PACKET_TOL_LEN,&nbytes);
				
				debug_cnt	+= 1;		

				if(res == FR_OK)
					uart_printf("%04d: %d bytes read from %s ..\r\n",debug_cnt,nbytes,filename);
				else
				{
					uart_printf("%04d: %s read error: %d\r\n",debug_cnt,filename,res);

					f_close(fp);
					return 0x64 +res;
				}
		
				uart2_send(dat_buff,PACKET_TOL_LEN);
//				f_lseek(fp,f_tell(fp) + PACKET_TOL_LEN);

				i += 1;
				
			}			

			delay_msec(30);
//			clear_uart2_buffer();
			uart2_send("at+httpaction=1\r\n",17);
			
//			if(at_command_send("at+httpaction=1\r\n","OK",600)) continue;
			
			res = at_command_rsp("+HTTPACTION:",200);
//			if(0 == at_command_rsp("+HTTPACTION: 1,200,",200)) 
			if(res == RSP_ERR)
			{
				debug_cnt -= datpak_num;

				//file pointer rewind
				f_lseek(fp,f_tell(fp) - datpak_num*PACKET_TOL_LEN);

				delay_msec(800);
				continue;
			}
			else if(RSP_OK == res)
			{
//				back_offset = 0;
				break;
			}
			else
				return res;
		}		
		while(retries);
				
		if(0 == retries)
		{
			uart_printf("at+httpdata cmd ERROR..\r\n");
			
			f_close(fp);
			return ATCMD_ERR;
		}
		
		file_left_pack -= datpak_num;

	}

	f_close(fp);

	//set URL parameter

	memset(cmd_buff,0,sizeof(cmd_buff));
	sprintf(cmd_buff,"at+httppara=\"URL\",\"%s%s%s\"\r\n",ORIGIN_URL,END_URL,filename);
	if(ATCMD_OK != at_command_send(cmd_buff,"OK",50))
			return ATCMD_ERR;
	
	pch = NULL;
	retries = ATCMD_FAILED_RETRY;
	memset(cmd_buff,0,sizeof(cmd_buff));
	
	sprintf(cmd_buff,"at+httpdata=%d,10\r\n",COMP_PAKLEN);
//	sprintf(cmd_buff,"at+httpdata=%d,1000",COMP_PAKLEN);
	uart_printf("End packet sent ..\r\n");
	do
	{
		uart_printf("Retry #%d:",retries);	
		retries -= 1;		

//		uart2_printf("%s\r\n",cmd_buff);
			if(ATCMD_OK != at_command_send(cmd_buff,"DOWNLOAD",30)) continue;

		uart2_send(macaddr,6);

		delay_msec(30);
			uart2_send("at+httpaction=1\r\n",17);
		
//		if(at_command_send("at+httpaction=1\r\n","OK",600)) continue;

		res = at_command_rsp("+HTTPACTION:",200);
//		if(0 == at_command_rsp("+HTTPACTION: 1,200",200))
		if(res == RSP_ERR)
		{
			delay_msec(800);
			continue;
		}
		else if(RSP_OK == res)
			break;
		else
			return res;

	}
	while(retries);
	
	if(0 == retries)
	{
		uart_printf("End packet sent ERROR..\r\n");

		return ATCMD_ERR;
	}
	
	uart_printf("%s: upload ok ..\r\n",filename);

	return ATCMD_OK;		
}

unsigned char http_config(void)
{
	char cmd_buff[128];

	at_command_send("at+httpterm\r\n","ERROR",200);
	at_command_send("at+simcomati\r\n","OK",200);
//	at_command_send("at+cgdcont=1,\"IP\",\"telstra\"\r\n","OK",200);
	at_command_send("at+cpsi?\r\n","OK",200);
	at_command_send("at+cgact?\r\n","OK",200);
//	at_command_send("at+cgact=5,1\r\n","OK",200);
	at_command_send("at+cgdcont?\r\n","OK",200);
//	at_command_send("at+httppara=\"cid\",5\r\n","OK",200);

	if(ATCMD_OK != at_command_send("at+cgatt?\r\n","+CGATT: 1",200))
		return 1;
	
	if(ATCMD_OK != at_command_send("at+httpinit\r\n","OK",200))
		return 1;

//	if(ATCMD_OK != at_command_send("at+csslcfg=\"sslversion\",0,3\r\n","OK",200))
//		return 1;
	
	memset(cmd_buff,0,sizeof(cmd_buff));
	sprintf(cmd_buff,"at+httppara=\"CONTENT\",\"%s\"\r\n",CONT_STR);
	if(ATCMD_OK != at_command_send(cmd_buff,"OK",60)) return ATCMD_ERR;
	
	return 0;
}

void cgpsinfo_rd(char * gpsinf)
{
	static uint16_t gpsinfo_cnt = 0;
		char *pch_fr,*pch_bk;

	memset(gpsinf,0x0,strlen(gpsinf));
	do
		{
			pch_fr = strstr((const char *)uart2_rx_buf,"+CGPSINFO:");

			if(pch_fr == NULL)
			{
				uart_printf("pch_fr not found\r\n");
				break;
			}

			pch_bk = strstr(pch_fr,"\r");
			if(pch_bk == NULL)
			{
				uart_printf("pch_bk not found\r\n");
				break;
			}
			
			strncpy(gpsinf,pch_fr,pch_bk - pch_fr);
			uart_printf("cgpsinfo buff: %s\r\n",gpsinf);
			
		}while(0);

		clear_uart2_buffer();
}

unsigned char cgps_config(void)
{
	if(ATCMD_OK != at_command_send("at+cgps?\r\n","+CGPS: 1",30)) 
	{
		if(ATCMD_OK != at_command_send("at+cgps=1\r\n","OK",30))
			return 1;
		
		return 0;
	}
	return 0;
}

unsigned char cgps_update_auto(void)
{
	if(ATCMD_OK != at_command_send("at+cgpsinfo=1\r\n","OK",30)) return ATCMD_ERR;
	cgps_update_auto_flag = 1;
	return 0;
}

unsigned char cgps_update_stop(void)
{
	if(ATCMD_OK != at_command_send("at+cgpsinfo=0\r\n","OK",30)) return ATCMD_ERR;
	cgps_update_auto_flag = 0;

	return 0;
}

void polar_info_rd(void)
{
	if(bat_hdl)
		appm_read_service_data_by_handle_req(app_env.conidx, bat_hdl);
}

void icm_sens_config_all(void)
{
	uart_printf("%s\r\n", __func__);
	
	icm_sens_config(node_0);
	icm_sens_config(node_1);
	icm_sens_config(node_2);
	icm_sens_config(node_3);
}

void icm_sens_config(node_id id)
{
//	uart_printf("%s, node id = %d\r\n", __func__,id);
	unsigned char node_addr, node_ch, whoiam =0;

	switch(id)
	{
		case node_0: 
			node_addr = ICM_SENS_ADDR_SA0_L;
			node_ch = MUX_SEL_CH_0_CMD;
			break;
		case node_1:
			node_addr = ICM_SENS_ADDR_SA0_H;
			node_ch = MUX_SEL_CH_0_CMD;
			break;
		case node_2:
			node_addr = ICM_SENS_ADDR_SA0_L;
			node_ch = MUX_SEL_CH_1_CMD;
			break;
		case node_3:
			node_addr = ICM_SENS_ADDR_SA0_H;
			node_ch = MUX_SEL_CH_1_CMD;
			break;
		default:
			break;
	}
	
	mux_sel_ch(node_ch);

	whoiam = 0x80;
	#if I2C_DRIVER
	i2c_write(node_addr, ICM_PWR_MGMT_1_REG, &whoiam, 1);
	#else
	i2cs_tx_data(node_addr, ICM_PWR_MGMT_1_REG, &whoiam, 1);
	#endif
	extern void delay(uint16_t );
	delay(8597);

	//ICM wakeup
	whoiam = 0x0;
	#if I2C_DRIVER
	i2c_write(node_addr, ICM_PWR_MGMT_1_REG, &whoiam, 1);
	#else
	i2cs_tx_data(node_addr, ICM_PWR_MGMT_1_REG, &whoiam, 1);
	#endif
	
	//Sensor register channels reset
	whoiam = 0x1;
	#if I2C_DRIVER
	i2c_write(node_addr, ICM_USER_CTRL_REG, &whoiam, 1);
	#else
	i2cs_tx_data(node_addr, ICM_USER_CTRL_REG, &whoiam, 1);
	#endif
	delay(97);
	
	whoiam = 0x0;
	#if I2C_DRIVER
	i2c_write(node_addr, ICM_USER_CTRL_REG, &whoiam, 1);
	#else
	i2cs_tx_data(node_addr, ICM_USER_CTRL_REG, &whoiam, 1);
	#endif

	//Sensor range config
	//Acc +/- 8g, Gyr +/- 500
	whoiam = 0x3;
	#if I2C_DRIVER
	i2c_write(node_addr,0x1a,&whoiam,1);				//addr 0x1a: DLPF_CFG =3
	#else
	i2cs_tx_data(node_addr,0x1a,&whoiam,1);
	#endif
	
	whoiam = 0x8;
	#if I2C_DRIVER
	i2c_write(node_addr,0x1b,&whoiam,1);				//addr 0x1b: gyro range 500, FCHOICE_B =00
	#else
	i2cs_tx_data(node_addr,0x1b,&whoiam,1);
	#endif
	
	whoiam = 0x10;
	#if I2C_DRIVER
	i2c_write(node_addr,0x1c,&whoiam,1);				//addr 0x1c: acc range 8
	#else
	i2cs_tx_data(node_addr,0x1c,&whoiam,1);
	#endif
	
	whoiam = 0x7;
	#if I2C_DRIVER
	i2c_write(node_addr,0x1d,&whoiam,1);				//addr 0x1d: ACC_FCHOICE_B =0, A_DLPF_CFG =7
	#else
	i2cs_tx_data(node_addr,0x1d,&whoiam,1);
	#endif
	
	//Sensor sampling rate config
	
	//HWs disable
	
	#if I2C_DRIVER
	i2c_read(node_addr, ICM_WHO_AM_I_REG, &whoiam, 1);
	#else
	i2cs_rx_data(node_addr, ICM_WHO_AM_I_REG, &whoiam, 1);
	#endif
	
	if (0x12 == whoiam)
	{
		//Clock source config
		whoiam = 0x1;
		#if I2C_DRIVER
		i2c_write(id, ICM_PWR_MGMT_1_REG, &whoiam, 1);
		#else
		i2cs_tx_data(id, ICM_PWR_MGMT_1_REG, &whoiam, 1);
		#endif

		//Sensor enable
		whoiam = 0x0;
		#if I2C_DRIVER
		i2c_write(id, ICM_PWR_MGMT_2_REG, &whoiam, 1);
		#else
		i2cs_tx_data(id, ICM_PWR_MGMT_2_REG, &whoiam, 1);
		#endif		
//		whoiam = 0x1;
//		i2c_write(id,0x6b,&whoiam,1);	

//		whoiam = 0x0;
//		i2c_write(id,0x6c,&whoiam,1);		

		//initialisation succeeded - clear error bit in device status
		switch(id)
		{
			case node_0:
				device_status &= ~CH_0_NODE_0_ERR_MASK;			
				break;
			case node_1:
				device_status &= ~CH_0_NODE_1_ERR_MASK;
				break;
			case node_2:
				device_status &= ~CH_1_NODE_2_ERR_MASK;
				break;
			case node_3:
				device_status &= ~CH_1_NODE_3_ERR_MASK;
				break;
			default:
				break;
		}	
	}
	else
	{
		//initialisation failed - set error bit in device status
		switch(id)
		{
			case node_0:
				device_status |= CH_0_NODE_0_ERR_MASK;			
				break;
			case node_1:
				device_status |= CH_0_NODE_1_ERR_MASK;
				break;
			case node_2:
				device_status |= CH_1_NODE_2_ERR_MASK;
				break;
			case node_3:
				device_status |= CH_1_NODE_3_ERR_MASK;
				break;
			default:
				break;
		}
	}
}

void icm_sens_read_all(unsigned short loc)
{
//	uart_printf("%s\r\n", __func__);
	if (!(device_status & CH_0_NODE_0_ERR_MASK))
		icm_sens_read(node_0,loc);
	else
		icm_sens_config(node_0);
	
	if (!(device_status & CH_0_NODE_1_ERR_MASK))
		icm_sens_read(node_1,loc);
	else
		icm_sens_config(node_1);
	
	if (!(device_status & CH_1_NODE_2_ERR_MASK))
		icm_sens_read(node_2,loc);
	else
		icm_sens_config(node_2);
	
	if (!(device_status & CH_1_NODE_3_ERR_MASK))
		icm_sens_read(node_3,loc);
	else
		icm_sens_config(node_3);
}

uint8_t node_0_retry_count =0, node_1_retry_count =0, node_2_retry_count =0, node_3_retry_count =0;

void icm_sens_read(node_id id,unsigned short loc)
{
//	uint16_t data_check[6];
	uint8_t dat[14];
	
	memset(dat,0x0,sizeof(dat));
	
//	uart_printf("%s, node id = %d\r\n", __func__,id);
	unsigned char node_addr, node_ch; //, acc_data_loc, gyr_data_loc;
	
	switch(id)
	{
		case node_0: 
			node_addr = ICM_SENS_ADDR_SA0_L;
			node_ch = MUX_SEL_CH_0_CMD;
//			acc_data_loc = ACC_DATA_CH_0_NODE_0_IDX;
//			gyr_data_loc = GYR_DATA_CH_0_NODE_0_IDX;
			node_0_retry_count +=1;
			break;
		case node_1:
			node_addr = ICM_SENS_ADDR_SA0_H;
			node_ch = MUX_SEL_CH_0_CMD;
//			acc_data_loc = ACC_DATA_CH_0_NODE_1_IDX;
//			gyr_data_loc = GYR_DATA_CH_0_NODE_1_IDX;
			node_1_retry_count +=1;
			break;
		case node_2:
			node_addr = ICM_SENS_ADDR_SA0_L;
			node_ch = MUX_SEL_CH_1_CMD;
//			acc_data_loc = ACC_DATA_CH_1_NODE_2_IDX;
//			gyr_data_loc = GYR_DATA_CH_1_NODE_2_IDX;
			node_2_retry_count +=1;
			break;
		case node_3:
			node_addr = ICM_SENS_ADDR_SA0_H;
			node_ch = MUX_SEL_CH_1_CMD;
//			acc_data_loc = ACC_DATA_CH_1_NODE_3_IDX;
//			gyr_data_loc = GYR_DATA_CH_1_NODE_3_IDX;
			node_3_retry_count +=1;
			break;
		default:
			break;
	}
	
	mux_sel_ch(node_ch);
	
	#if I2C_DRIVER
	i2c_read(node_addr,ICM_ACCEL_XOUT_H_REG,dat,14);
	#else
	i2cs_rx_data(node_addr,ICM_ACCEL_XOUT_H_REG,dat,14);
	#endif
	
//	i2c_read(node_addr, ICM_ACCEL_XOUT_H_REG, dat_buff +MOTION_DATA_HEAD_IDX +1 +loc *4 *(6+6) +id *(6+6), 6);
//	i2c_read(node_addr, ICM_GYRO_XOUT_H_REG, dat_buff +MOTION_DATA_HEAD_IDX +1 +loc *4 *(6+6) +id *(6+6) +6, 6);
	
	memcpy(dat_buff +MOTION_DATA_HEAD_IDX +1 +loc *4 *(6+6) +id *(6+6),dat,6);
	memcpy(dat_buff +MOTION_DATA_HEAD_IDX +1 +loc *4 *(6+6) +id *(6+6) +6,dat +8,6);
//	
//	//Check if reading all zeros
//	data_check[0] = (*(data_tx_buff + acc_data_loc   ) <<8) | (*(data_tx_buff + acc_data_loc +1) &0xff);
//	data_check[1] = (*(data_tx_buff + acc_data_loc +2) <<8) | (*(data_tx_buff + acc_data_loc +3) &0xff);
//	data_check[2] = (*(data_tx_buff + acc_data_loc +4) <<8) | (*(data_tx_buff + acc_data_loc +5) &0xff);
//	data_check[3] = (*(data_tx_buff + gyr_data_loc   ) <<8) | (*(data_tx_buff + gyr_data_loc +1) &0xff);
//	data_check[4] = (*(data_tx_buff + gyr_data_loc +2) <<8) | (*(data_tx_buff + gyr_data_loc +3) &0xff);
//	data_check[5] = (*(data_tx_buff + gyr_data_loc +4) <<8) | (*(data_tx_buff + gyr_data_loc +5) &0xff);
	
	//Error detected
//	if (((0 == data_check[0]) && (0 == data_check[1]) && (0 == data_check[3]))||((0 == data_check[4]) && (0 == data_check[1]) && (0 == data_check[5])))
	if ((0 == ((*(dat +0) <<8) | *(dat +1))) && (0 == ((*(dat +2) <<8) | *(dat +3))) && (0 == ((*(dat +4) <<8) | *(dat +5))))	
	{
		//reset zeros to 0xff to avoid app rejecting and disconnecting
//		memset(data_tx_buff + acc_data_loc, 0xff, ICM_BUFF_LEN);
//		memset(data_tx_buff + gyr_data_loc, 0xff, ICM_BUFF_LEN);
		switch(id)
		{
			case node_0: 
				if (node_0_retry_count >= ICM_RECONFIG_RETRY_MAX)
				{
					node_0_retry_count = 0;
					device_status |= CH_0_NODE_0_ERR_MASK;
					return;
				}
				break;
			case node_1:
				if (node_1_retry_count >= ICM_RECONFIG_RETRY_MAX)
				{
					node_1_retry_count = 0;
					device_status |= CH_0_NODE_1_ERR_MASK;
					return;
				}
				break;
			case node_2:
				if (node_2_retry_count >= ICM_RECONFIG_RETRY_MAX)
				{
					node_2_retry_count = 0;
					device_status |= CH_1_NODE_2_ERR_MASK;
					return;
				}
				break;
			case node_3:
				if (node_3_retry_count >= ICM_RECONFIG_RETRY_MAX)
				{
					node_3_retry_count = 0;
					device_status |= CH_1_NODE_3_ERR_MASK;
					return;
				}
				break;
			default:
				break;
		}
	}
	else //no error detected or recovered
	{
		switch(id)
		{
			case node_0: 
				node_0_retry_count = 0;
				break;
			case node_1:
				node_1_retry_count = 0;
				break;
			case node_2:
				node_2_retry_count = 0;
				break;
			case node_3:
				node_3_retry_count = 0;
				break;
			default:
				break;
		}
	}		
}

uint8_t bat_fuel_gauge_soc_read(void)
{
	unsigned char bat_lvl_raw[2] = {0x0,0x0};		//low byte, hight byte
	
	#if I2C_DRIVER
	i2c_read(BAT_FUEL_GAUGE_ADDR, BAT_FUEL_GAUGE_SOC_REG_ADDR, bat_lvl_raw, 2);
	#else
	i2cs_rx_data(BAT_FUEL_GAUGE_ADDR, BAT_FUEL_GAUGE_SOC_REG_ADDR, bat_lvl_raw, 2);
	#endif
	
	uart_printf("%s: %d.\r\n",__func__,((bat_lvl_raw[0] <<8) | bat_lvl_raw[1]) /256);
	
	return ((bat_lvl_raw[0] <<8) | bat_lvl_raw[1]) /256;
}

void mux_sel_ch(unsigned char ch)
{
	unsigned char channel = ch;

	#if I2C_DRIVER
	i2c_write(MUX_ADDR, channel, &channel, 1);
	#else
	i2cs_tx_data(MUX_ADDR, channel, &channel, 1);
	#endif
}
