/* liwei 20230623 xx */

#include "gpio.h"
#include "spi.h"
#include "uart.h"
#include "driver_timer.h"

#include "sd.h"

#define CS_HI()					gpio_set(0x33,1)
#define CS_LO()					gpio_set(0x33,0)

extern void Delay_us(int );

BYTE send_cmd(								/* Returns command response (bit7==1:Send failed)*/
						BYTE cmd,								/* Command byte */
						DWORD arg								/* Argument */
)
{
	BYTE n, d, buf[6];
//	uart_printf("0-%s: %d.\r\n",__func__,cmd);

	if (cmd & 0x80) {	/* ACMD<n> is the command sequense of CMD55-CMD<n> */
		cmd &= 0x7F;
		n = send_cmd(CMD55, 0);
		if (n > 1) return n;
	}

	/* Select the card and wait for ready except to stop multiple block read */
	if (cmd != CMD12) {
		sdmmc_deselect();
		if (!sdmmc_select()) return 0xFF;
	}

	/* Send a command packet */
	buf[0] = 0x40 | cmd;			/* Start + Command index */
	buf[1] = (BYTE)(arg >> 24);		/* Argument[31..24] */
	buf[2] = (BYTE)(arg >> 16);		/* Argument[23..16] */
	buf[3] = (BYTE)(arg >> 8);		/* Argument[15..8] */
	buf[4] = (BYTE)arg;				/* Argument[7..0] */
	n = 0x01;						/* Dummy CRC + Stop */
	if (cmd == CMD0) n = 0x95;		/* (valid CRC for CMD0(0)) */
	if (cmd == CMD8) n = 0x87;		/* (valid CRC for CMD8(0x1AA)) */
	buf[5] = n;
	for(int i=0;i<6;++i)
//		spi_write_read(buf, 6,(void *)0,0);
		spi_write_read_byte(*(buf +i));
	/* Receive command response */
	if (cmd == CMD12) spi_write_read_byte(0xff);	//spi_write_read((void *)0,0,&d, 1);	/* Skip a stuff byte when stop reading */
	n = 10;								/* Wait for a valid response in timeout of 10 attempts */
	do {
		d = spi_write_read_byte(0xff);		//spi_write_read((void *)0,0,&d, 1);
	} while ((d & 0x80) && --n);

	return d;			/* Return with the response value */
}

int sdmmc_select(void)
{
	CS_LO();
	spi_write_read_byte(0xff);
	//Check rdy
	if(sdmmc_wait_rdy())
	{
//		uart_printf("%s -1\r\n",__func__);
		return 1;
	}
	CS_HI();	/* Timeout */
	uart_printf("%s -0\r\n",__func__);

	return 0;
}

void sdmmc_deselect(void)
{
//	uart_printf("%s \r\n",__func__);

	CS_HI();
	spi_write_read_byte(0xff);
}

static int sdmmc_wait_rdy(void)
{
	uint8_t tmp;
	
	do{
		tmp = spi_write_read_byte(0xff);	//spi_write_read((void* )0,0,&tmp,1);
		Delay_us(100);
	}while((tmp != 0xff));
	
	return (tmp == 0xff)? 1:0;
}

/*-----------------------------------------------------------------------*/
/* Receive a data packet from the card                                   */
/*-----------------------------------------------------------------------*/

int rcvr_datablock (	/* 1:OK, 0:Failed */
	BYTE *buff,			/* Data buffer to store received data */
	UINT btr			/* Byte count */
)
{
	BYTE d[2];
	UINT tmr,
			 i;


	for (tmr = 1000; tmr; tmr--) {	/* Wait for data packet in timeout of 100ms */
		d[0] = spi_write_read_byte(0xff);	//spi_write_read((void *)0,0,d, 1);
		if (d[0] != 0xFF) break;
		Delay_us(100);
	}
	if (d[0] != 0xFE) return 0;		/* If not valid data token, return with error */

	for(i=0;i<btr;++i)
		*(buff+i) = spi_write_read_byte(0xff);
//	while(btr)
//	{	
//		if(btr >= 64)
//		{
//			spi_write_read((void *)0,0,buff +i*64, 64);		/* Receive the data block into buffer */
//			btr -= 64;
//		}
//		else
//		{
//			spi_write_read((void *)0,0,buff +i*64, btr);		/* Receive the data block into buffer */
//			btr = 0;
//		}
//		i += 1;
//	}
	spi_write_read_byte(0xff);
	spi_write_read_byte(0xff);	//spi_write_read((void *)0,0,d, 2);					/* Discard CRC */

	return 1;						/* Return with success */
}

/*-----------------------------------------------------------------------*/
/* Send a data packet to the card                                        */
/*-----------------------------------------------------------------------*/

int xmit_datablock (	/* 1:OK, 0:Failed */
	const BYTE *buff,		/* 512 byte data block to be transmitted */
	BYTE token					/* Data/Stop token */
)
{
	BYTE d[2];

	if (!sdmmc_wait_rdy()) return 0;

	d[0] = token;
	spi_write_read_byte(d[0]);	//spi_write_read(d, 1,(void *)0,0);				/* Xmit a token */
	if (token != 0xFD) {		/* Is it data token? */
//		for(int i=0;i<8;++i)
//			spi_write_read(buff +i*64, 64,(void *)0,0);	/* Xmit the 512 byte data block to MMC */
		for(int i=0;i<512;++i)
			spi_write_read_byte(*(buff+i));
//		spi_write_read((void *)0,0,d, 2);			/* Xmit dummy CRC (0xFF,0xFF) */
//		spi_write_read((void *)0,0,d, 1);			/* Receive data response */
		spi_write_read_byte(0xff);
		spi_write_read_byte(0xff);
		d[0] = 	spi_write_read_byte(0xff);		
		if ((d[0] & 0x1F) != 0x05) return 0;	/* If not accepted, return with error */
	}

	return 1;
}
