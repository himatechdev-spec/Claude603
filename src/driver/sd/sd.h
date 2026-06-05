/* liwei 20230623 xx */

#include <stdint.h>
#include "integer.h"

/* MMC/SD command (SPI mode) */
#define CMD0	(0)			/* GO_IDLE_STATE */
#define CMD1	(1)			/* SEND_OP_COND */
#define	ACMD41	(0x80+41)	/* SEND_OP_COND (SDC) */
#define CMD8	(8)			/* SEND_IF_COND */
#define CMD9	(9)			/* SEND_CSD */
#define CMD10	(10)		/* SEND_CID */
#define CMD12	(12)		/* STOP_TRANSMISSION */
#define CMD13	(13)		/* SEND_STATUS */
#define ACMD13	(0x80+13)	/* SD_STATUS (SDC) */
#define CMD16	(16)		/* SET_BLOCKLEN */
#define CMD17	(17)		/* READ_SINGLE_BLOCK */
#define CMD18	(18)		/* READ_MULTIPLE_BLOCK */
#define CMD23	(23)		/* SET_BLOCK_COUNT */
#define	ACMD23	(0x80+23)	/* SET_WR_BLK_ERASE_COUNT (SDC) */
#define CMD24	(24)		/* WRITE_BLOCK */
#define CMD25	(25)		/* WRITE_MULTIPLE_BLOCK */
#define CMD32	(32)		/* ERASE_ER_BLK_START */
#define CMD33	(33)		/* ERASE_ER_BLK_END */
#define CMD38	(38)		/* ERASE */
#define CMD55	(55)		/* APP_CMD */
#define CMD58	(58)		/* READ_OCR */

#define SD_BLK_SIZE     512

/* CardType) */
#define CT_MMC3        	0x01                    /* MMC version 3    */
#define CT_SDC1					0x02                    /* SD version 1     */
#define CT_SDC2					0x04                    /* SD version 2     */
#define CT_SDC				(CT_SDC1|CT_SDC2)     /* SD               */
#define CT_BLOCK				0x08                    /* Block addressing */

/* Results of SD functions */
typedef enum {
    SD_OK = 0,      /* 0: Function succeeded    */
    SD_NOINIT,      /* 1: SD not initialized    */
    SD_ERROR,       /* 2: Disk error            */
    SD_PARERR,      /* 3: Invalid parameter     */
    SD_BUSY,        /* 4: Programming busy      */
    SD_REJECT,      /* 5: Reject data           */
    SD_NORESPONSE   /* 6: No response           */
} SDRESULTS;

BYTE send_cmd(BYTE ,DWORD );							/* Returns command response (bit7==1:Send failed)*/
int sdmmc_select(void);
void sdmmc_deselect(void);
int rcvr_datablock (BYTE * ,UINT );			/* 1:OK, 0:Failed */
int xmit_datablock (const BYTE *,BYTE );	/* 1:OK, 0:Failed */
static int sdmmc_wait_rdy(void);						/* 1:OK, 0:Timeout */
