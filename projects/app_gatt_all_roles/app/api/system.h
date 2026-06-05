/* Himtatech Innovation Horse Wellness Monitor 6v0 xx */
/* 2023 June 22 */

#ifndef _SYSTEM_H_
#define _SYSTEM_H_

//#include "BK_HCI_Protocol.h"
#include "ff.h"

//GPIO pin assignment
#define BTN1_PIN											0x11
//#define BTN2_PIN										0x7
//#define STATLED1_PIN									0x10
#define STATLED2_PIN									0x32
#define MCU_PWREN_PIN									0x10	//0x1
#define SIM_PWREN_PIN									0x13

#define BUZZER_PWM_CH									0
#define BUZZER_PWM_FREQ								1000
#define TIM_SEC_TICK_NUM							100
#define BTN_DEBOUNCE_10MS_PER						20
#define BTN1_PRESS_HOLD_FUNC_100MS_PER	20	
#define BTN2_PRESS_HOLD_FUNC_100MS_PER	20
#define BTN1_SHRT_PRESS_100MS_PER_MAX		10
#define POLAR_BATLVL_UPD_TIME_PER			900	//in sec	//////
#define DEV_BATLVL_UPD_TIME_PER				300
#define DEV_BATLVL_LOW_THR						10	
#define CARD_LO_MEM_IN_MB							50
#define DEVICE_NORMAL									0x0
#define DATA_SAMPLE_RATE							50
#define STARTUP_BZ_INTER							5			//in 100msec
#define BATTLOW_BZ_INTER							100		//in 100msec

#define ORIGIN_URL						"https://alerteequinedashboard.azurewebsites.net/"		//48
#define DAT_URL								"api/Recordings/manual/packets/"	//30
#define END_URL								"api/Recordings/manual/completed/" //32
#define CONT_STR							"application/octet-stream"		//24
#define COMP_PAKLEN						6
#define RFID_PAKLEN						20
#define SIMMODULE_INIT_RETRY	5
#define ATCMD_SEND_RETRY			5
#define ATCMD_RSP_RETRY				197
#define ATCMD_FAILED_RETRY		3
#define FILE_MAX_LEN					9000
#define FILENAME_START_IDX		1
#define FILE_NUMBER_MAX				17
#define POST_PACK_NUM					60
#define POLAR_ID_LEN					8
#define SIMCOM_NORM_SPEED			115200
#define SIMCOM_HIGH_SPEED			3200000	//3686400
#define ATCMD_OK							0
#define ATCMD_ERR							11
#define FILE_OP_ERR						12
#define RSP_OK								0
#define RSP_ERR								1
#define RSP_403_ERR						7
#define RSP_406_ERR						10
#define RSP_417_ERR						12
#define RSP_500_ERR						5
#define RSP_UKN_ERR						6

#define PACKET_START						0xa55a	//0xabba
#define PACKET_STOP	        		0xfeef

#define MOTION_DATA_LEN_PER_SAMP	48
#define PACKET_WR_LEN						512
#define PACKET_TOL_LEN					2560	//512*5,,, 2501
#define PACKET_START_IDX				0
#define PACKET_MAC_IDX					2
#define PACKET_TIMESTAMP_IDX		8
#define DEVICE_STATUS_IDX				10
#define DEVICE_BATT_IDX					12
#define POLAR_STATUS_IDX				13
#define POLAR_BATT_IDX					14
#define POLAR_HRM_IDX						15
#define CGPS_INFO_HEAD_IDX			16
#define MOTION_DATA_HEAD_IDX		96
#define CCID_IDX								2497
#define IMEI_IDX								2527
#define RFID_IDX								2552

#define BAT_FUEL_GAUGE_ADDR			0x36
#define BAT_FUEL_GAUGE_SOC_REG_ADDR	0x4

#define MUX_ADDR								0x70
#define MUX_SEL_CH_0_CMD				0x4
#define MUX_SEL_CH_1_CMD				0x5
#define MUX_SEL_CH_NONE_CMD			0x6
#define CH_0_NODE_0_ERR_MASK		0x1
#define CH_0_NODE_1_ERR_MASK		0x2
#define CH_1_NODE_2_ERR_MASK		0x4
#define CH_1_NODE_3_ERR_MASK		0x8

#define ICM_RECONFIG_RETRY_MAX			5

#define ICM_SENS_ADDR_SA0_L					0x68
#define ICM_SENS_ADDR_SA0_H					0x69

#define ICM_SMPLRT_DIV_REG          0x19        //SAMPLE_RATE = INTERNAL_SAMPLE_RATE / (1+ SMPLRT_DIV) : INTERNAL_SAMPLE_RATE =1kHz
#define ICM_CONFIG_REG              0x1a
#define ICM_GYRO_CONFIG_REG         0x1b
#define ICM_ACCEL_CONFIG_REG        0x1c
#define ICM_ACCEL_CONFIG2_REG       0x1d
#define ICM_ACCEL_XOUT_H_REG        0x3b
#define ICM_ACCEL_XOUT_L_REG        0x3c
#define ICM_ACCEL_YOUT_H_REG        0x3d
#define ICM_ACCEL_YOUT_L_REG        0x3e
#define ICM_ACCEL_ZOUT_H_REG        0x3f
#define ICM_ACCEL_ZOUT_L_REG        0x40
#define ICM_TEMP_OUT_H_REG          0x41
#define ICM_TEMP_OUT_L_REG          0x42
#define ICM_GYRO_XOUT_H_REG         0x43
#define ICM_GYRO_XOUT_L_REG         0x44
#define ICM_GYRO_YOUT_H_REG         0x45
#define ICM_GYRO_YOUT_L_REG         0x46
#define ICM_GYRO_ZOUT_H_REG         0x47
#define ICM_GYRO_ZOUT_L_REG         0x48
#define ICM_USER_CTRL_REG           0x6a
#define ICM_PWR_MGMT_1_REG          0x6b
#define ICM_PWR_MGMT_2_REG          0x6c
#define ICM_FIFO_R_W_REG            0x74
#define ICM_WHO_AM_I_REG            0x75

#define ICM_GYRO_FS_500_BIT         (1<<3)      //[4:3] =0b01
#define ICM_ACCEL_FS_8G_BIT         (1<<4)      //[4:3] =0b10
#define ICM_GYRO_FIFO_EN_BIT        (1<<4)
#define ICM_ACCEL_FIFO_EN_BIT       (1<<3)
#define ICM_FIFO_EN_BIT             (1<<6)
#define ICM_FIFO_RST_BIT            (1<<2)
#define ICM_SIG_COND_RST_BIT        (1<<0)      //[0]   =0b1
#define ICM_DEVICE_RESET_BIT        (1<<7)
#define ICM_CLKSEL_BIT              (1<<0)      //[2:0] =0b001

#define ICM_REG_WIDTH_16BIT         65535

#define UART_RX_BUF_SIZE 256
#define AT_QUEUE_SIZE    8
#define AT_MAX_RETRIES   3

typedef void (*AT_ResponseHandler)(const char *line);
typedef void (*AT_ResultHandler)(bool success);

typedef enum {
    AT_STATE_IDLE,
    AT_STATE_SEND,
    AT_STATE_WAIT_RESPONSE,
    AT_STATE_SUCCESS,
    AT_STATE_ERROR,
    AT_STATE_TIMEOUT
} AT_State;

typedef struct {
    const char *cmd;
    const char *expect;
    uint32_t timeout_ms;
    AT_ResponseHandler resp_handler;
    AT_ResultHandler result_handler;
    uint8_t retries;
} AT_Command;


typedef enum
{
	node_0 =0,
	node_1,
	node_2,
	node_3
//    NODE_0 =ICM_SENS_ADDR_SA0_L,
//    NODE_1 =ICM_SENS_ADDR_SA0_H
} node_id;

unsigned char http_upload(FIL* fp, char *, unsigned char *);
unsigned char http_config(void);
unsigned char cgps_update_auto(void);
unsigned char cgps_update_stop(void);
void get_ccid(char *);
void get_imei(char *);
void bat_fuel_gauge_soc_read(void);

void icm_sens_config(node_id);
void icm_sens_config_all(void);
void icm_sens_read(node_id ,unsigned short );
void icm_sens_read_all(unsigned short );

void mux_sel_ch(unsigned char );

void simcom_module_pwroff(void);
void simcom_module_pwron(void);
void simcom_module_init(void);
unsigned char cgps_config(void);

void polar_info_rd(void);
//void device_indicator(void);

void buzz_ctrl(uint8_t );

unsigned char at_command_rsp(const char *,unsigned short );
unsigned char at_command_send(char *,char *,unsigned short );

extern unsigned char appm_read_service_data_by_handle_req(unsigned char ,unsigned char );
extern struct app_env_tag app_env;
extern void uart2_send(void *, int );

extern void i2cs_tx_data(uint8_t devAddr7,uint8_t addr,uint8_t*buf,uint8_t size);
extern void i2cs_rx_data(uint8_t devAddr7,uint8_t addr,uint8_t*buf,uint8_t size);

extern unsigned char dat_buff[];
extern char ccid[], imei[];
extern unsigned char 	bat_hdl,
											system_ready_flag,
											cgps_update_auto_flag;
extern volatile uint8_t tmrdelay_gen_cnt;

#endif /*_SYSTEM_H_*/
