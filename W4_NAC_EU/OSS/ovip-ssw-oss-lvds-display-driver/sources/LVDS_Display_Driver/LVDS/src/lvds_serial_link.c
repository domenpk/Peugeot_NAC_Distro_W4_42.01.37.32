/*
 *  LVDS Driver Wave2_5: Serial Link. Contains the configuration for LVDS serializer deserializer  and the associated GPIOs
 *
 *
 *  Copyright (c) Continental AG and subsidiaries 2013,2014
 *
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *  Changes History:
 *  Date            Author                        Reason
 *  27.03.2019      Ceban Eugeniu                 Improvement in LVDS to reduce logs when serializer/deserializer failures occur (WaveXRbt#9208)
 *  26-03-2019      Ceban Eugeniu                 Wrong count for deserializer failures on LVDS driver (WaveXRbt#9207)
 *  06-01-2017      Ionut Lismanu                 Check second supply for DTC mechanism	MRNEVSgp#31123
 *  05-01-2017      Ionut Lismanu                 Deactivate HIM for all displays (MRNEVSgp#35344)
 *  20-10-2016      Ionut Lismanu                 Reintialize serial after pwdn active(MRNEVSgp#31031)
 *  20-09-2016      Ionut Lismanu                 HIM needs to remain active only for HD displays with MAX9278(MRNEVSgp#26477)
 *  09-09-2016      Ionut Lismanu                 Added 140us delay between write and read commands(MRNEVSgp#27632)
 *  06-09-2016      Ionut Lismanu                 Deactivate HIM for SD displays (MRNEVSgp#28689)
 *  22.07.2016      Ionut Lismanu                 Increased sleep time after setting PWDN to INACTIVE to avoid fliker on DGT8 MRNEVSgp#25675
 *  21.07.2016      Ionut Lismanu                 Temporary solution to support all displays
 *  15.01.2016      Andrei Zanoaga                Add internal/external power management
 *  24.11.2015      Ionut Lismanu                 Remove sens display verification as workaround for Valeo display MRNEVSgp#10140
 *  17.11.2015      Lavinia Dumitru               MRNEVSgp#8627: BWS Change for 2nd Display done inside lvds_ts driver
 *  02.11.2015      Lavinia Dumitru               MRNEVSgp#7377: LVDS driver tries to configure the serializer even though there is no display connected
 *  25.03.2015      Olivia Popa                   Merge on WAVE2_5 from WAVE1_5
 *  07.01.2015      Ionut Lismanu                 Allow unknown deserializers to work (OvipRbt#27503)
 *  19.12.2014      Olivia Popa                   EMI Calibration update
 *  17.12.2014      Ionut Lismanu                 Fixed display fliker
 *  12.10.2014      Andrei Zanoaga                patched for kernel 3.10 (no device tree)
 *  11.12.2014      Ionut Lismanu                 Fixed PR OvipRbt#26467: Serializer is not configured at start-up
 *  20.11.2014      Andrei Zanoaga                EMI Calibration
 *  04.11.2014      Aboobacker Siddiq             Adapted for NAC RCC CN Board
 *  28.10.2014      Andrei Zanoaga                DG7TP support
 *  23.10.2014      Mihaela Carp                  OvipRbt#23596: SOP2:LVDS: dump register content of UART driver & serializer at startup
 *  31.10.2014      Alexandru OANA                Bring PRBS on SOP2
 *  16.10.2014      Radu Ioan                     PRBS_Test
 *  28.07.2014      Alexandru OANA                Splitted logging ID ranges
 *  16.04.2014      Alexandru OANA                Removed the change of priority for Supervision of the line fault LVDS thread.
 *  26.02.2014      Andrei Zanoaga                Fixed timeout problems from early backlight control
 *  18.02.2014      Sorin Moldoveanu              Early backlight control
 *  13.08.2013      Andrei Zanoaga                Add explicit unsigned for chars ( specific to ARM for compatibility with Bullseye tool )
 *  01.07.2013      Andrei Zanoaga                changed delay according to maxim specification: UART Tx/Rx lines high for 16 bit times before starting to send a new packet. Added lvds_ResetSerialLink for VLOW.
 *  10.06.2013      Andrei Zanoaga                split serializer and deserializer configuration. detect plug/unplug. removed startup workaround
 *  11.04.2013      Ionut Frunza                  work around for driver startup: retry writing and reading a register from MAX device
 *  25.03.2013      Ionut Frunza                  Small bug fixes
 *  13.03.2013      Ionut Frunza                  First version
 */

#include <linux/semaphore.h>
#include <linux/kthread.h>
#include <linux/sched.h>
#include <asm/atomic.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <asm/io.h>
#include "lvds_trace.h"
#include "mx6_lvds_uart.h"
#include "lvds_io.h"
#include "lvds_serial_link.h"
#include <asm/uaccess.h>

#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>



/**********************************************************************************************************************
 * Local defines, macros, constants and type definitions.
 **********************************************************************************************************************/
#undef LFLT_DEBUG_ACTIVE
#define DEBUG_PRINT

/* defines used for GPIOs that are used connected and used for serializer MAX9249 */

/* According to HW-SW interface: LFLT_LVDS1 is  GPIO 1.26 */
#define LVDS1_LFLT_PAD      (0 * 32 +  26)

/* According to HW-SW interface: LFLT_LVDS2 is GPIO 4.29 */
#define LVDS2_LFLT_PAD      (3 * 32 +  29)

/* According to HW-SW interface: INT_LVDS1 is  GPIO 1.13 */
#define LVDS1_INT_PAD       (0 * 32 +  13)

/* According to HW-SW interface: BWS_LVDS1 is  GPIO 1.25 */
#define LVDS1_BWS_PAD       (0 * 32 +  25)

/* According to HW-SW interface: BWS_LVDS2 is  GPIO 4.30 */
#define LVDS2_BWS_PAD       (3 * 32 +  30)

#define PWDN_MASK       0x00000800U
#define GPIO3_DR        0x020A4000U

/* MS_SOC2LVDS2 - GPIO 1.30 - Need to select to base mode (LOW)
No need to configure this GPIO in SW, as HW having pull-down resistor to make this pin down */


/* defines used in comunication with serializer, deserializer */

#define  SYNC                                    0x79U                  /* SYNC byte value */
#define  ACK                                     0xC3U                  /* ACK byte value  */
#define  NEW_SER_DEV_ADDR                        ((unsigned char) 0x48)
#define  NEW_DESER_DEV_ADDR                      ((unsigned char) 0x58)
#define  SER_DEV_ADDR                            ((unsigned char) 0x80)
#define  DESER_DEV_ADDR                          ((unsigned char) 0x90)

/* register that keeps the MAX device ID */
#define  MAX_ID_REG                          0x1EU

/*  The ID corresponding to serializer MAX 9249*/
#define MAX9249_ID                           ((unsigned char)0x03)
/*  The ID corresponding to serializer MAX 9277*/
#define MAX9277_ID                           ((unsigned char)0x23)

/*  The ID corresponding to deserializer MAX 9260*/
#define MAX9260_ID                           ((unsigned char)0x02)

/*  The ID corresponding to deserializer MAX 9268*/
#define MAX9268_ID                           ((unsigned char)0x04)
/*  The ID corresponding to deserializer MAX 9278*/
#define MAX9276_ID                           ((unsigned char)0x22)
/*  The ID corresponding to deserializer MAX 9278*/
#define MAX9278_ID                           ((unsigned char)0x24)

/* serializer register configuration  */
#define REG_00                               0x00U /* serializer id */
#define REG_01                               0x01U /* deserializer id */
#define REG_02                               0x02U
#define REG_03                               0x03U
#define REG_04                               0x04U
#define REG_05                               0x05U
#define REG_06                               0x06U
#define REG_0D                               0x0DU
#define REG_0C                               0x0CU
#define REG_17                               0x17U

#define SER_REG_R02                          0x8FU
#define SER_REG_R03                          0x00U
#define SER_REG_R04                          0x47U
#define SER_REG_R05                          0x30U
#define SER_REG_R0D                          0x0FU
#define SER_REG_R0C_HIGH                     0xA0U
#define SER_REG_R17_HIM_OFF                  0x1FU
#define SER_REG_R04_PRBS_ON                  0xE7U
#define DESER_REG_R04_PRBS_ON                0xA7U
#define R04_START_SER                        0xC7U
#define R04_PRBS_LINKEN                      0x67U
#define DESER_R04_PRBS                       0x27U
#define DESER_R04_CLEAR                      0x07U

#define DESER_REG_R02                        0x8FU
#define DESER_REG_R04                        0x87U
#define DESER_REG_R0E                        0x0EU

#define SER_READ_FLAG                        0x01U
#define SER_READ_CMD_SIZE                    4U
#define SER_READ_REG_TO                      1000    /* 1ms timeout */
#define SER_READ_REG_RESP_SIZE               2U
#define SER_WRITE_CMD_SIZE                   5U

/* configure timings */
#define SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY          139U /* UART Tx/Rx lines high for 16 bit times before starting to send a new packet. */
#define SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX      (SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY  +  (SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY  / 10))
#define SER_LINK_CONFIG_DISPLAY_BOOT_TIME_MS         130U
#define SER_LINK_CONFIG_DISPLAY_UNPLUG_TIME_MS       100U
/* maximum number of successive high frequency error messages (e.g. serializer/deserializer failure) */
#define SER_LINK_MAX_SUCCESSIVE_HIGH_FREQ_ERR_MSG    1U
/* maximum number of high frequency that will be processed in a cycle, meaning SER_LINK_MAX_HIGH_FREQ_ERR_MSG - SER_LINK_MAX_SUCCESSIVE_HIGH_FREQ_ERR_MSG
messages will be skipped from DLT in non-verbose level */
#define SER_LINK_MAX_HIGH_FREQ_ERR_MSG               50U

/* errors */
#define SER_LINK_RW_ERROR                            (-1)
#define SER_LINK_CONFIG_UNKNOWN_SERIALIZER           (-2)
#define SER_LINK_CONFIG_UNKNOWN_DESERIALIZER         (-3)
#define SER_LINK_CONFIG_SERIALIZER_RW_ERROR          (-10)
#define SER_LINK_CONFIG_DESERIALIZER_RW_ERROR        (-11)

/* DLT values */
#define LOG_SERLNK_PWDN_ACTIVE                       ( LOG_START_SERLNK + 1 )
#define LOG_SERLNK_PWDN_ACTIVE_TEXT                  "SERLNK_PWDN_ACTI"

#define LOG_SERLNK_PWDN_INACTIVE                     ( LOG_START_SERLNK + 2 )
#define LOG_SERLNK_PWDN_INACTIVE_TEXT                "SERLNK_PWDN_INAC"

#define LOG_SERLNK_PRBS                              ( LOG_START_SERLNK + 3 )
#define LOG_SERLNK_PRBS_TEXT                         "PRBS WRONG STATE"
#define LOG_SERLNK_PRBS_NULL_TEXT                    "PRBS NULL DATA  "

#define LOG_SERLNK_PRBS_STOP_GET_TEXT                "PRBS_RESULT %i  "
#define LOG_SERLNK_PRBS_STOP_GET_ERR_TEXT            "PRBS_RESULT_ERR "
#define LOG_SERLNK_PRBS_GETRESULT_ERR_TEXT           "PRBS_GET_ERR    "
#define LOG_SERLNK_PRBS_GETRESULT_TEXT               "PRBS_GET    %i  "
#define LOG_SERLNK_PRBS_11_TEXT                      "STOP_STRT_SER   "
#define LOG_SERLNK_PRBS_12_TEXT                      "STOP_STRT_SER_ER"
#define LOG_SERLNK_PRBS_11_TEXT                      "STOP_STRT_SER   "
#define LOG_SERLNK_PRBS_12_TEXT                      "STOP_STRT_SER_ER"
#define LOG_SERLNK_PRBS_STOP_S_TEXT                  "STOP_SER        "
#define LOG_SERLNK_PRBS_STOP_S_ERR_TEXT              "STOP_SER_ERR    "
#define LOG_SERLNK_PRBS_STOP_D_TEXT                  "STOP_DESER_OK   "
#define LOG_SERLNK_PRBS_STOP_D_ERR_TEXT              "STOP_DESER_ERR  "

#define LOG_SERLNK_PRBS_START_S_TEXT                 "START_SER_OK    "
#define LOG_SERLNK_PRBS_START_S_ERR_TEXT             "START_SER_ERR   "
#define LOG_SERLNK_PRBS_START_D_TEXT                 "START_DESER_OK  "
#define LOG_SERLNK_PRBS_START_D_ERR_TEXT             "START_DESER_ERR "
#define LOG_SERLNK_PRBS_INVALID_PARAM                "PRBS_INVAL_PARAM"

#define LOG_SERLNK_CONFIG                            ( LOG_START_SERLNK + 4 )
#define LOG_SERLNK_CONFIG_SERIALIZER_ERR             "CANNOT_CFG_SRLNK"
#define LOG_SERLNK_CONFIG_SERIALIZER_ERR_CNT         "SRLN_ERR_CNT %i "
#define LOG_SERLNK_CONFIG_DESERIALIZER_ERR           "CANNOT_CFG_DSRLN"
#define LOG_SERLNK_CONFIG_DESERIALIZER_ERR_CNT       "DSLN_ERR_CNT %i "
#define LOG_SERLNK_PWDSTS_TEXT                       "POWERDN_STS %i  "


#define LOG_SERLNK_PRINT_REGS                        ( LOG_START_SERLNK + 5 )
#define LOG_SERLNK_SER_MAX_ID_REG                    "SERLNK_S_ID_ %i "
#define LOG_SERLNK_SER_REG_02                        "SERLNK_S_R2_ %i "
#define LOG_SERLNK_SER_REG_03                        "SERLNK_S_R3_ %i "
#define LOG_SERLNK_SER_REG_04                        "SERLNK_S_R4_ %i "
#define LOG_SERLNK_SER_REG_05                        "SERLNK_S_R5_ %i "
#define LOG_SERLNK_SER_REG_0D                        "SERLNK_S_RD_ %i "
#define LOG_SERLNK_DESER_MAX_ID_REG                  "SERLNK_DS_ID %i "
#define LOG_SERLNK_DESER_REG_02                      "SERLNK_DS_R2 %i "
#define LOG_SERLNK_DESER_REG_03                      "SERLNK_DS_R3 %i "
#define LOG_SERLNK_DESER_REG_04                      "SERLNK_DS_R4 %i "
#define LOG_SERLNK_DESER_REG_05                      "SERLNK_DS_R5 %i "
#define LOG_SERLNK_DESER_REG_0D                      "SERLNK_DS_RD %i "

#define LOG_SERLNK_EMI                               ( LOG_START_SERLNK + 6 )
#define LOG_SERLNK_EMI_PREEMPHASIS_SET_ERR_TEXT      "PREEMP_SET_ERROR"
#define LOG_SERLNK_EMI_SPECTRUM_SET_ERR_TEXT         "SPECTRUM_SET_ERR"
#define LOG_SERLNK_EMI_EQUALIZER_READ_ERR_TEXT       "EQUALIZ_READ_ERR"
#define LOG_SERLNK_EMI_EQUALIZER_WRITE_ERR_TEXT      "EQUALI_WRITE_ERR"
#define LOG_SERLNK_EMI_SPECTRUM_DSRL_READ_ERR_TEXT   "SPCTR_DSR_RD_ERR"
#define LOG_SERLNK_EMI_SPECTRUM_DSRL_WRITE_ERR_TEXT  "SPCTR_DSR_WR_ERR"

#define LOG_SERLNK_DESER_STS                         ( LOG_START_SERLNK + 7 )
#define LOG_SERLNK_DESER_STS_UNKNOWN_DESER           "DESER_UNKNOWN   "

#define LOG_SERLNK_LFLT_TEXT                         ( LOG_START_SERLNK + 8 )
#define LOG_SERLNK_LFLT_FIRST_DISP_CNT               "LFLT_FRST_DP %i "
#define LOG_SERLNK_LFLT_SECOND_DISP_CNT              "LFLT_SCND_DP %i "
#define LOG_SERLNK_SENS_FIRST_DISP_CNT_TEXT          "SENS_FRST_DP %i "

#define LOG_SERLNK_POWER_ERROR                       ( LOG_START_SERLNK + 9 )
#define LOG_SERLNK_POWER_ERROR_TEXT                  "LVDS_POWER_ERROR"
#define LOG_SERLNK_POWER_ERROR_TEXT_ERR_CNT          "PWR_ERR_CNT %i  "
/* WARNING: do not add any new logs */


#define LFLT_FIRST_DISPLAY_MASK                      0x0000000F
#define LFTL_SECOND_DISPLAY_BIT_OFFSET               0x4U
#define LFLT_FIRST_DISPLAY_POWER_BIT_OFFSET          0x8U
#define LFLT_FIRST_DISPLAY_POWER_ISSUE_ABSENT        0x0U
#define LFLT_FIRST_DISPLAY_POWER_ISSUE_PRESENT       0x1U
#define LFLT_SECOND_DISPLAY_MASK                     0x000000F0
#define LFLT_FIRST_DISPLAY_POWER_MASK                0x00000F00
#define LFLT_FIRST_DISPLAY_FAULT_REASON_OFFSET       0x24U

#ifdef LFLT_DEBUG_ACTIVE
#define  LFLT_REASON_REG                   0x08U

/* LVDS Negative cable wire fault mask  */
#define LFLT_NEG_WIRE_MASK                 0x0CU
/* LVDS Negative cable wire shorted to battery */
#define LFLT_NEG_SHORT_BATT                0x00U
#define LFLT_NEG_SHORT_BATT_FLAG           0x01U
/* LVDS Negative cable wire shorted to ground */
#define LFLT_NEG_SHORT_GND                 0x04U
#define LFLT_NEG_SHORT_GND_FLAG            0x02U
/* LVDS Negative cable wire open  */
#define LFLT_NEG_OPEN                      0x0CU
#define LFLT_NEG_OPEN_FLAG                 0x04U

/* LVDS Positive cable wire fault mask  */
#define LFLT_POS_WIRE_MASK                 0x03U
/* LVDS Positive  cable wire shorted to battery */
#define LFLT_POS_SHORT_BATT                0x00U
#define LFLT_POS_SHORT_BATT_FLAG           0x08U
/* LVDS Positive cable wire shorted to ground */
#define LFLT_POS_SHORT_GND                 0x01U
#define LFLT_POS_SHORT_GND_FLAG            0x10U
/* LVDS Positive cable wire open  */
#define LFLT_POS_OPEN                      0x03U
#define LFLT_POS_OPEN_FLAG                 0x20U
#endif


/**********************************************************************************************************************
 * Local module variables
 **********************************************************************************************************************/

unsigned char serializer_id = 0;
struct LVDS_EMI_CALIB lvds_calib;
unsigned int lvds_bws   = BWS_HIGH;
unsigned int lvds_speed = UART3_SOP2;
unsigned int pwdnStatus = PWDN_ACTIVE;
unsigned int lvds_power = INTERNAL_POWER_SUPPLY;
extern unsigned int g_uart_interrupt;
extern unsigned int g_uart4_base_address;
extern atomic_t gLvdsNetworkLFLT;

/* LVDS line fault counter:
 * is incremented until its maximum value (LFLT_MAX_COUNT)
 * each time the LFLT pin is sampled at the low state      */
static atomic_t                     lflt_lvds_first_counter = {0};
static atomic_t                     lflt_lvds_second_counter = {0};
static atomic_t                     sens_disp_counter = {0};

/* used to inform for LFLT error changes (present or absent) */
static struct completion            lvds_lflt_change;
static struct completion            lvds_lflt_thread_stop;

static struct task_struct          *supervision_lvds_thread  = NULL;

int g_lvds1_bws         = LVDS1_BWS_PAD;
int g_lvds1_lflt        = LVDS1_LFLT_PAD;
int g_lvds1_int         = LVDS1_INT_PAD;
int g_lvds1_en_disp     = EN_DISPLAY_GPIO;
int g_lvds1_en_disp1b   = INVALID_GPIO;
int g_lvds1_sens_disp   = SENSE_DISPLAY_GPIO;
int g_lvds1_sens_disp1b = INVALID_GPIO;

int g_lvds2_bws         = LVDS2_BWS_PAD;
int g_lvds2_lflt        = LVDS2_LFLT_PAD;

int g_lvds_pwdn         = SERIALIZER_PWDN_PAD;
unsigned int g_pwdn_mask        = PWDN_MASK;
unsigned int g_gpio_dreg        = GPIO3_DR;



#ifdef LFLT_DEBUG_ACTIVE
static atomic_t                     lflt_lvds_error_flags = {0};
#endif

/* serial link status */

static atomic_t                     lvds_config_flags = {0};

#define         SERIALIZER_KNOWN                1U
#define         SERIALIZER_OK                   2U
#define         DESERIALIZER_KNOWN              4U
#define         DESERIALIZER_OK                 8U

/**********************************************************************************************************************
 * Prototypes for file local functions (see implementation for description)
 **********************************************************************************************************************/
static int line_fault_check_thread(void * data);
static int read_lvds_link_device_reg(unsigned char dev_addr,unsigned char reg_id, char *reg_val);
static int write_lvds_link_device_reg(unsigned char dev_addr,unsigned char reg_id,unsigned char reg_value);
static int serial_link_configure_deserializer(void );
static int serial_link_configure_serializer(void );
static int PRBSConfSTOP(void);
extern volatile int mx6_uart_get_drv_mode;
extern volatile atomic_t        gDisplayPowerOFF;              /* If true, display power is cut */
/**********************************************************************************************************************
 * Function implementation
 **********************************************************************************************************************/


/**
 * @brief       Read one byte register(indicated by reg_id) from serializer or deserializer.
 * @param[in]   dev_addr   evice address(SER_DEV_ADDR, DESER_DEV_ADDR)
 * @param[in]   reg_id     register to be read
 * @param[out]  reg_val    register value
 * @return      0 in case of success, -1 otherwise (i.e. in case of no response from device).
 * @note        The function sleeps.
 *
 */
static int read_lvds_link_device_reg(unsigned char dev_addr,unsigned char reg_id, char *reg_val)
{
    /* small arrayes allocated on stack */
    unsigned char read_cmd[SER_READ_CMD_SIZE]       = {0};
    unsigned char ser_resp[SER_READ_REG_RESP_SIZE]  = {0};
    int  retval                            = 0;
    int  error_flags                       = 0;
    int  reg_read                          = -1;


    if( (NULL != reg_val) &&
            ((SER_DEV_ADDR == dev_addr) || (DESER_DEV_ADDR == dev_addr) || (NEW_SER_DEV_ADDR == dev_addr) || (NEW_DESER_DEV_ADDR == dev_addr))
    )
    {
        read_cmd[0] = SYNC;
        /* according to the protocol described by MAXIM MAX9249,
         * for reading a register device address byte must have LSB set */
        read_cmd[1] = dev_addr | SER_READ_FLAG;
        read_cmd[2] = reg_id;
        read_cmd[3] = 1;         /* read one byte register */

        /* usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX); */

        CleanGarbageInUartBuffer();
        retval = mx6_uart4_send(read_cmd, SER_READ_CMD_SIZE, SER_READ_REG_TO);

        if(SER_READ_CMD_SIZE == retval)
        {
            retval = mx6_uart4_receive(ser_resp, SER_READ_REG_RESP_SIZE, SER_READ_REG_TO, &error_flags);

            if((SER_READ_REG_RESP_SIZE == retval) && (0 == error_flags) && (ACK == ser_resp[0]))
            {
                *reg_val = ser_resp[1];
                reg_read = 0;
            }
        }
    }

    return reg_read;
}


/**
 * @brief      Write one byte register from serializer or deserializer.
 * @param[in]  dev_addr   device address(SER_DEV_ADDR, DESER_DEV_ADDR)
 * @param[in]  reg_id     register to be read
 * @param[in]  reg_value  register value
 * @return     0 in case of success, -1 otherwise (i.e. in case of no response from device)
 * @note       The function sleeps.
 */
static int write_lvds_link_device_reg(unsigned char dev_addr,unsigned char reg_id, unsigned char reg_value)
{
    unsigned char write_cmd[SER_WRITE_CMD_SIZE]  = {0};
    int  retval                                  = 0;
    int  error_flags                             = 0;
    int  write_success                           = -1;


    if((SER_DEV_ADDR == dev_addr) || (DESER_DEV_ADDR == dev_addr) || (NEW_SER_DEV_ADDR == dev_addr) || (NEW_DESER_DEV_ADDR == dev_addr))
    {
        write_cmd[0] = SYNC;
        write_cmd[1] = dev_addr;
        write_cmd[2] = reg_id;
        write_cmd[3] = 0x01;
        write_cmd[4] = reg_value;

        /* usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);  */ /*  short delay, otherwise MAX device won't respond as expected */

        retval = mx6_uart4_send(write_cmd, SER_WRITE_CMD_SIZE, SER_READ_REG_TO );

        if(SER_WRITE_CMD_SIZE == retval)
        {
            memset(write_cmd, 0, sizeof(write_cmd));
            retval = mx6_uart4_receive(write_cmd, 1, SER_READ_REG_TO, &error_flags);

            if((1 ==  retval) && (0 == error_flags) && (ACK == write_cmd[0]))
            {
                write_success = 0;
            }
        }
    }

    return write_success;
}


/**
 * @brief   Configure serial link serializer.
 * @param   none
 * @return  0 on success, -1 on error, -2 UNKNOWN_SERIALIZER
 */
static int serial_link_configure_serializer(void )
{
    int  retval           = 0;
    unsigned char reg_val = 0;
    unsigned char buffer_sync[2] = {0x79, 0xAA};

    if ((atomic_read(&lvds_config_flags) & SERIALIZER_KNOWN) == 0) /* serializer not known  */
    {
        /* startup frame must be sent each time */
        mx6_uart4_send(buffer_sync, sizeof(buffer_sync), 5000);
        /* 500us delay to wait for serializer wakeup */
        usleep_range(500, 510);

        /* try to change address of the new serializer; if the first command is ok change for deserializer also */
        retval = write_lvds_link_device_reg(NEW_SER_DEV_ADDR, REG_00, SER_DEV_ADDR);
        if ( retval == 0 )
        {
        	usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
        	/* address of serializer has just been changed; use the new one */
        	retval = write_lvds_link_device_reg(SER_DEV_ADDR, REG_01, DESER_DEV_ADDR);
        }

        usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY, SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
        retval = write_lvds_link_device_reg(SER_DEV_ADDR, REG_04, SER_REG_R04);

        if(0 != retval)
        {
            usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY, SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
            /* if failed the first time, try once again */
            retval = write_lvds_link_device_reg(SER_DEV_ADDR, REG_04, SER_REG_R04);
        }

        if(0 == retval)
        {
            /*send command to read MAX chip ID; for MAX9249, expected is 0x03; for MAX9277 id is 23 */
            usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY, SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
            retval = read_lvds_link_device_reg(SER_DEV_ADDR, MAX_ID_REG, &reg_val);
        }

        if((0 == retval) &&  ((MAX9249_ID == reg_val) || (MAX9277_ID == reg_val)))
        {
            int tempFlags = atomic_read(&lvds_config_flags);
            atomic_set( &lvds_config_flags, tempFlags |  SERIALIZER_KNOWN);
            serializer_id = reg_val;
			
			/* Deactivate HIM */
            if (MAX9277_ID == serializer_id)
            {
                 usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
                 retval = write_lvds_link_device_reg(SER_DEV_ADDR, REG_17, SER_REG_R17_HIM_OFF);
            }
        }
        else if  (0 == retval)/* in case the serializer responds but it is not a known device we shall report an error */
        {
        	LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_WARNING(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_SER_MAX_ID_REG, reg_val) ),
        			LOG_MAX(sizeof(LOG_SERLNK_SER_MAX_ID_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            retval = SER_LINK_CONFIG_UNKNOWN_SERIALIZER;
        }
    }
    if (    (atomic_read(&lvds_config_flags) & SERIALIZER_KNOWN) && ((atomic_read(&lvds_config_flags) & SERIALIZER_OK) == 0))       /* if serializer_known & serializer_ok = false */
    {
        /* apply spread spectrum */
        if ( lvds_calib.DataValid & SPREAD_SPECTRUM_AVAILABLE)
        {
            reg_val =  (SER_REG_R02 & ~SPREAD_SPECTRUM_MASK );
            reg_val |= ( (lvds_calib.Spread_Spectrum << 5) & SPREAD_SPECTRUM_MASK );
        }
        else
        {
            reg_val = SER_REG_R02;
        }
        usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
        retval = write_lvds_link_device_reg(SER_DEV_ADDR, REG_02, reg_val);

        if(0 == retval)
        {
            usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
            retval = write_lvds_link_device_reg(SER_DEV_ADDR, REG_03, SER_REG_R03);
        }

        if(0 == retval)
        {
            /* apply preemphasis */
            if (lvds_calib.DataValid & PREEMPHASIS_AVAILABLE)
            {
                reg_val =  (SER_REG_R05 & (~PREEMPHASIS_MASK));
                reg_val |= (lvds_calib.Preemphasis & PREEMPHASIS_MASK);
            }
            else
            {
                reg_val = SER_REG_R05;
            }
            usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY, SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
            retval = write_lvds_link_device_reg(SER_DEV_ADDR, REG_05, reg_val);
        }

        if(0 == retval)
        {
            usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
            retval = write_lvds_link_device_reg(SER_DEV_ADDR, REG_0D, SER_REG_R0D);
        }

        if(0 == retval)
        {
            int tempFlags = atomic_read(&lvds_config_flags);
            atomic_set( &lvds_config_flags, tempFlags |  SERIALIZER_OK);
#ifdef DEBUG_PRINT
            /* printk(KERN_INFO "MAX9249 config OK "); */
#endif
        }
    }

    return retval;
}


/**
 * @brief   Configure serial link deserializer.
 * @param   none
 * @return  0 on success, -1 on error, -3 UNKNOWN_DESERIALIZER
 */
static int serial_link_configure_deserializer(void )
{
    int  retval            =  0;
    unsigned char reg_val  =  0;

    if ((atomic_read(&lvds_config_flags) & DESERIALIZER_KNOWN) == 0)
    {
        usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
        retval =  read_lvds_link_device_reg(DESER_DEV_ADDR, MAX_ID_REG, &reg_val);
        if (0 == retval)
        {
            int tempFlags = atomic_read(&lvds_config_flags);
            atomic_set( &lvds_config_flags, tempFlags |  DESERIALIZER_KNOWN);

            /* PSA decided to allow UNKNOWN deserializers to work, log a message to signal unknown deserializer (PR OvipRbt#27503) */
            if ((MAX9260_ID != reg_val) && (MAX9268_ID != reg_val))
            {
                LVDS_TRACE(LOG_SERLNK_DESER_STS, LOG_WARNING(LOG_SERLNK_DESER_STS),((unsigned int*)LOG_SERLNK_DESER_STS_UNKNOWN_DESER),
                		MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_WARNING(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_DESER_MAX_ID_REG, reg_val) ),
                		LOG_MAX(sizeof(LOG_SERLNK_DESER_MAX_ID_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            }
            /* Deserializer coresponds to a HD display activate X7PLL */
            if ((MAX9268_ID == reg_val || MAX9276_ID == reg_val || MAX9278_ID == reg_val) && (serializer_id == MAX9277_ID))
            {
            	 usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
            	 retval = write_lvds_link_device_reg(SER_DEV_ADDR, REG_0C, SER_REG_R0C_HIGH);
            }
        }
    }

    if ( (atomic_read(&lvds_config_flags) & DESERIALIZER_KNOWN) && ((atomic_read(&lvds_config_flags) & DESERIALIZER_OK) == 0))
    {
        /* The folowing MAX9260 config shall the correct one.
         *  TODO: check with ID and EE */
        /*  R02: 0x8F (No spread spectrum, Disable I2S channel, Automatically detect the pixel clock range, Automatically detect serial-data rate)
         *  R03: 0x00 (Calibrate spread-modulation rate only once after locking, Autocalibrate sawtooth divider)
         *  R04  0x87 or 0x07 (Enable outputs, Disable PRBS test, SLLEP=0, Base mode uses UART peripheral interface, REVCCEN=1, FWDCCEN =1 )
         *  R05  0x29 default
         *  R06  0x0F default
         */
        usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
        retval = write_lvds_link_device_reg(DESER_DEV_ADDR, REG_02, DESER_REG_R02);

        if(0 == retval)
        {
            usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
            retval = write_lvds_link_device_reg(DESER_DEV_ADDR, REG_04, DESER_REG_R04);
        }

        if ( (0 == retval) && (lvds_calib.DataValid & EQUALIZER_AVAILABLE) )
        {
            /* Cable Equalizer Boost */
            usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
            retval =  read_lvds_link_device_reg(DESER_DEV_ADDR, REG_05, &reg_val);
            if ( 0 == retval )
            {
                reg_val &= (~EQUALIZER_MASK);
                reg_val |= (lvds_calib.Cable_Equalizer & EQUALIZER_MASK) ;
                usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY, SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
                retval = write_lvds_link_device_reg(DESER_DEV_ADDR, REG_05, reg_val);
            }
        }

        if ( (0 == retval) && (lvds_calib.DataValid & SPREAD_SPECTRUM_DSRL_AVAILABLE) )
        {
            /* apply spread spectrum dsrl*/
            usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY, SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
            retval =  read_lvds_link_device_reg(DESER_DEV_ADDR, REG_02, &reg_val);
            if ( 0 == retval )
            {
                reg_val &= (~SPREAD_SPECTRUM_DSRL_MASK);
                reg_val |= ( (lvds_calib.Spread_Spectrum_Deserializer << 6) & SPREAD_SPECTRUM_DSRL_MASK) ;
                usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY, SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
                retval = write_lvds_link_device_reg(DESER_DEV_ADDR, REG_02, reg_val);
            }
        }

        /* set backlight state to display */
        if((PWDN_ACTIVE == pwdnStatus) && (retval == 0))
        {
            if( UART3_SOP1 == mx6_uart_get_drv_mode )
            {
                static unsigned char CDE_DGT_screen_off[13]={0x79, 0xa5, 0x01,0x09, 0x52,0x90, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x6d};
                /* write it twice */
                mx6_uart4_send(CDE_DGT_screen_off, sizeof(CDE_DGT_screen_off),5000);
                mx6_uart4_send(CDE_DGT_screen_off, sizeof(CDE_DGT_screen_off),5000);
            }
            else
            {
                static unsigned char CMDE_DGT_screen_off[25]={0x79, 0xa5, 0x02, 0x15, 0x00,
                		0x00, 0x00, 0x00, 0x00, 0x52, 0x00, 0x14, 0x00, 0x00, 0x00 ,
                		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xDC};
                /* write it twice */
                mx6_uart4_send(CMDE_DGT_screen_off, sizeof(CMDE_DGT_screen_off),5000);
                mx6_uart4_send(CMDE_DGT_screen_off, sizeof(CMDE_DGT_screen_off),5000);
            }
        }
        else
        {
            LVDS_TRACE(LOG_SERLNK_PWDN_INACTIVE, LOG_DEBUG(LOG_SERLNK_PWDN_INACTIVE),
            		((unsigned int*)LOG_SERLNK_PWDN_INACTIVE_TEXT), MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }

        /* the last thing we do is enable video link */

        usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY, SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
        retval = write_lvds_link_device_reg(SER_DEV_ADDR, REG_04, R04_START_SER);

        if(0 == retval)
        {
            int tempFlags = atomic_read(&lvds_config_flags);
            atomic_set( &lvds_config_flags, tempFlags |  DESERIALIZER_OK);
#ifdef DEBUG_PRINT
            /* printk(KERN_INFO "MAX9260 config OK "); */
#endif
        }
    }

    return retval;
}


/**
 * @brief   Print serial link registers.
 * @param   none
 * @return  0 in case of success, -1 otherwise
 */
int serial_link_printregisters(void)
{
    unsigned char reg_val      = 0;
    int  readval = 0;

    usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
    readval = read_lvds_link_device_reg(SER_DEV_ADDR, MAX_ID_REG, &reg_val);
    if(0 == readval)
    {
        LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_DEBUG(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_SER_MAX_ID_REG, reg_val) ),LOG_MAX(sizeof(LOG_SERLNK_SER_MAX_ID_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
    readval = read_lvds_link_device_reg(SER_DEV_ADDR, REG_02, &reg_val);
    if(0 == readval)
    {
        LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_DEBUG(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_SER_REG_02, reg_val) ),LOG_MAX(sizeof(LOG_SERLNK_SER_REG_02)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
    readval = read_lvds_link_device_reg(SER_DEV_ADDR, REG_03, &reg_val);
    if(0 == readval)
    {
        LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_DEBUG(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_SER_REG_03, reg_val) ),LOG_MAX(sizeof(LOG_SERLNK_SER_REG_03)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
    readval = read_lvds_link_device_reg(SER_DEV_ADDR, REG_04, &reg_val);
    if(0 == readval)
    {
        LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_DEBUG(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_SER_REG_04, reg_val) ),LOG_MAX(sizeof(LOG_SERLNK_SER_REG_04)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
    readval = read_lvds_link_device_reg(SER_DEV_ADDR, REG_05, &reg_val);
    if(0 == readval)
    {
        LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_DEBUG(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_SER_REG_05, reg_val) ),LOG_MAX(sizeof(LOG_SERLNK_SER_REG_05)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
    readval = read_lvds_link_device_reg(SER_DEV_ADDR, REG_0D, &reg_val);
    if(0 == readval)
    {
        LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_DEBUG(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_SER_REG_0D, reg_val) ),LOG_MAX(sizeof(LOG_SERLNK_SER_REG_0D)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
    readval = read_lvds_link_device_reg(DESER_DEV_ADDR, MAX_ID_REG, &reg_val);
    if(0 == readval)
    {
        LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_DEBUG(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_DESER_MAX_ID_REG, reg_val) ),LOG_MAX(sizeof(LOG_SERLNK_DESER_MAX_ID_REG)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
    readval = read_lvds_link_device_reg(DESER_DEV_ADDR, REG_02, &reg_val);
    if(0 == readval)
    {
        LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_DEBUG(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_DESER_REG_02, reg_val) ),LOG_MAX(sizeof(LOG_SERLNK_DESER_REG_02)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
    readval = read_lvds_link_device_reg(DESER_DEV_ADDR, REG_03, &reg_val);
    if(0 == readval)
    {
        LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_DEBUG(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_DESER_REG_03, reg_val) ),LOG_MAX(sizeof(LOG_SERLNK_DESER_REG_03)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
    readval = read_lvds_link_device_reg(DESER_DEV_ADDR, REG_04, &reg_val);
    if(0 == readval)
    {
        LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_DEBUG(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_DESER_REG_04, reg_val) ),LOG_MAX(sizeof(LOG_SERLNK_DESER_REG_04)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
    readval = read_lvds_link_device_reg(DESER_DEV_ADDR, REG_05, &reg_val);
    if(0 == readval)
    {
        LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_DEBUG(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_DESER_REG_05, reg_val) ),LOG_MAX(sizeof(LOG_SERLNK_DESER_REG_05)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
    readval = read_lvds_link_device_reg(DESER_DEV_ADDR, REG_06, &reg_val);
    if(0 == readval)
    {
        LVDS_TRACE(LOG_SERLNK_PRINT_REGS, LOG_DEBUG(LOG_SERLNK_PRINT_REGS), ( makeLog16_12_4(LOG_SERLNK_DESER_REG_0D, reg_val) ),LOG_MAX(sizeof(LOG_SERLNK_DESER_REG_0D)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }

    return readval;
}

/**
 * @brief   Configure the serializer and deserializer devices located on the LVDS serial link
 * @param   none
 * @return  0 if the configuration succeeds, -2 SER_LINK_CONFIG_UNKNOWN_SERIALIZER,
 *          -3 SER_LINK_CONFIG_UNKNOWN_DESERIALIZER, -9 Phisical Link Errors, -10 serializer read/write errors,
 *          -11 deserializer read write errors
 * @note    The function sleeps
 */
int serial_link_config(void)
{
    int iRetVal = 0;
    static volatile bool serializerStartupSequence = false;
    static int ser_fail_cnt = 0;
    static int deser_fail_cnt = 0;
    

    if (false == serializerStartupSequence )
    {
        /* disable serializer power down to be able to communicate with it on ctrl channel */
        if(PWDN_ACTIVE == pwdnStatus)   /* was turned off in BL */
        {
            gpio_set_value(g_lvds_pwdn, PWDN_INACTIVE); /* turn on serializer */
            /* wait 10ms after setting PWDN to HIGH */
            usleep_range(10000,11000);
            serializerStartupSequence = true;
        }
    }

    /* check link with deserializer */

    if (false == lvds_cable_ok())
    {
        /* cable is unpluged */
        lvds_ResetSerialLink(true);
        iRetVal = SER_LINK_CONFIG_LVDS1_LFLT_PAD;
        atomic_set(& gLvdsNetworkLFLT, true);           /* Signals to DisplayManager that an electrical error ocurr */
        msleep(SER_LINK_CONFIG_DISPLAY_UNPLUG_TIME_MS);
    }
    else
    {
        /* cable is plugged */
        atomic_set(& gLvdsNetworkLFLT, false);
        /* attempt to configure serializer */
        iRetVal = serial_link_configure_serializer();

        if(0 == iRetVal)
        {
            iRetVal = serial_link_configure_deserializer();

            // As unknown deserializer return code is not considered an error it will not be counted 
            if(SER_LINK_RW_ERROR == iRetVal)
            {
                if ((deser_fail_cnt++ % SER_LINK_MAX_HIGH_FREQ_ERR_MSG) < SER_LINK_MAX_SUCCESSIVE_HIGH_FREQ_ERR_MSG)
                {
                    LVDS_TRACE(LOG_SERLNK_CONFIG, LOG_ERROR(LOG_SERLNK_CONFIG),((unsigned int*)LOG_SERLNK_CONFIG_DESERIALIZER_ERR),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                    LVDS_TRACE(LOG_SERLNK_CONFIG, LOG_ERROR(LOG_SERLNK_CONFIG),(makeLog16_12_4(LOG_SERLNK_CONFIG_DESERIALIZER_ERR_CNT, deser_fail_cnt)),MAX_LT_SIZE, LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                }
                iRetVal = SER_LINK_CONFIG_DESERIALIZER_RW_ERROR;
            }
            else 
            {
                deser_fail_cnt = 0;
                ser_fail_cnt = 0;
            }
        }
        else
        {
            if ((ser_fail_cnt++ % SER_LINK_MAX_HIGH_FREQ_ERR_MSG) < SER_LINK_MAX_SUCCESSIVE_HIGH_FREQ_ERR_MSG)
            {
                LVDS_TRACE(LOG_SERLNK_CONFIG, LOG_ERROR(LOG_SERLNK_CONFIG),((unsigned int*)LOG_SERLNK_CONFIG_SERIALIZER_ERR),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                LVDS_TRACE(LOG_SERLNK_CONFIG, LOG_ERROR(LOG_SERLNK_CONFIG),(makeLog16_12_4(LOG_SERLNK_CONFIG_SERIALIZER_ERR_CNT, ser_fail_cnt)),MAX_LT_SIZE, LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            }
            // Even if an unknown serializer is responding it is still considered an error and will be counted in
            iRetVal = SER_LINK_CONFIG_SERIALIZER_RW_ERROR;
        }

        if (0 != iRetVal)   /* serializer and deserializer are not configured after attempt */
        {
            msleep(SER_LINK_CONFIG_DISPLAY_UNPLUG_TIME_MS);
        }
    }

    return iRetVal;
}


/**
 * @brief      Initialize all the gpios used by the LVDS display driver.
 * @param[in]  lvds_bws   Bus-Width Select value
 * @return     none
 */
int init_lvds_gpios(int lvds_bws)
{
    int retVal = 0;
    /* init BWS LVDS1 gpio */
    gpio_request(g_lvds1_bws, "bws_lvds1");

    gpio_request(LVDS2_BWS_PAD, "bws_lvds2");

    /* init PWDN LVDS1 gpio */
    gpio_request(g_lvds_pwdn, "pwdn_lvds1");

    /* init EN_DISPLAY gpio */
    gpio_request(g_lvds1_en_disp, "en_disp");

    gpio_set_value(g_lvds1_en_disp, 1);
    
    if(INVALID_GPIO != g_lvds1_en_disp1b)
    {
        /* init EN_DISPLAY1B gpio */
        gpio_request(g_lvds1_en_disp1b, "en_disp1b");

        gpio_set_value(g_lvds1_en_disp1b, 1);
    }

    /* init LFLT LVDS 1 gpio */
    gpio_request(g_lvds1_lflt, "lflt_lvds1");

    /* init INT LVDS1 gpio */
    gpio_request(g_lvds1_int, "int_lvds1");

    /* configure input */

    gpio_direction_input(g_lvds1_lflt);

    gpio_direction_input(g_lvds1_int);

    /* read the value of PWDN set in bootloader */
    pwdnStatus = (unsigned int)(readl(IO_ADDRESS(g_gpio_dreg)) & g_pwdn_mask);
    pwdnStatus = !(!pwdnStatus);
    LVDS_TRACE(LOG_SERLNK_CONFIG, LOG_DEBUG(LOG_SERLNK_CONFIG),( makeLog16_12_4(LOG_SERLNK_PWDSTS_TEXT,pwdnStatus) ),LOG_MAX(sizeof(LOG_SERLNK_PWDSTS_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    /* configure BWS PIN */
 	/* set PWDN pin as active to turn off serializer */
    gpio_set_value(g_lvds_pwdn, PWDN_ACTIVE);

    switch(lvds_bws)
    {
        case BWS_HIGH:
        {
            /* When set high, the serializer will process the 4 oLDI channels */
            gpio_direction_output(g_lvds1_bws, 1);
            gpio_set_value(g_lvds1_bws, 1);

        } break;

        case BWS_LOW:
        {
            /* When set low, the serializer will process the 3 oLDI channels and ignore the 4th one. */
            gpio_direction_output(g_lvds1_bws, 0);
            gpio_set_value(g_lvds1_bws, 0);

        } break;
        case BWS_HIBW:
        {           
            /* set bws pad as input to configure serializer in High Bandwidth Mode */
            gpio_direction_input(g_lvds1_bws);
        } break;
        default:
        {
            /* BWS_HIGH, serializer will process the 4 oLDI channels */
            gpio_direction_output(g_lvds1_bws, 1);
            gpio_set_value(g_lvds1_bws, 1);
        }break;
    }
	/* if PWDN was set to inactive from bootloader restore it */
    if(pwdnStatus == PWDN_INACTIVE)
    {
        gpio_set_value(g_lvds_pwdn, PWDN_INACTIVE); /* turn on serializer */
    }

    /*second display is configured in 24 bits, the serializer will process the 4 oLDI channels */
    gpio_direction_output(g_lvds2_bws, 1);
    gpio_set_value(g_lvds2_bws, 1);


    return retVal;
}


/* --------------------------------------- line fault supervision -------------------------------------------------*/

/**
 * @brief   Start the supervision of the line fault LVDS.
 * @param   none
 * @return  0 in case of success, error code otherwise
 */
int lvds_lflt_start_supervision(void)
{
    int retval = 0;

    if(NULL == supervision_lvds_thread)
    {
        init_completion(&lvds_lflt_change);
        init_completion(&lvds_lflt_thread_stop);

        supervision_lvds_thread = kthread_create(line_fault_check_thread, NULL, "line_fault_first_check_thread");
        /* Kernel space pointers have redundant information, so a scheme where either an error
         * code or kernel pointer can be returned with the same return value.
         * IS_ERR macro is usefull in this direction  */
        if (IS_ERR(supervision_lvds_thread))
        {
            retval = PTR_ERR(supervision_lvds_thread);
            /* supervision_lvds_first_thread was not created, allow a second attempt */
            supervision_lvds_thread = NULL;
        }
        else
        {
            (void)wake_up_process(supervision_lvds_thread);
        }
    }

    return retval;
}

/**
 * @brief   Stop the supervision of the line fault LVDS.
 * @param   none
 * @return  The counter of consecutive LFLT samples indicating LFLT in state active
 */
int lvds_lflt_stop_supervision(void)
{
    if(NULL != supervision_lvds_thread)
    {
        complete(&lvds_lflt_thread_stop);
        (void)kthread_stop(supervision_lvds_thread);
        supervision_lvds_thread = NULL;
    }

    return get_lvds_first_lflt_counter();
}


/**
 * @brief   Returns the line fault counter:
 * @param   none
 * @return  line fault counter
 */
inline int get_lvds_first_lflt_counter(void)
{
    return atomic_read(&lflt_lvds_first_counter);
}


/**
 * @brief      Set the line fault counter with pedefined value.
 * @param[in]  count   line fault counter to be set
 * @return     none
 */
inline void set_lvds_first_lflt_counter(int count)
{
    if(( count > LFLT_MAX_COUNT ) || (( atomic_read(&lflt_lvds_first_counter) + count ) > LFLT_MAX_COUNT ))
    {
        count = LFLT_MAX_COUNT;
    }
    if(count < 0)
    {
        count = 0;
    }

    atomic_set(&lflt_lvds_first_counter, count);
}


/**
 * @brief   Blocking call that waits for line fault error changes(present ot absent).
 * @param   none
 * @return  1 if LFLT error changed from absent to present,
 *          0 if LFLT error changed from present to absent
 *          -1 LFLT is not changed
 * @note    The function blocks the calling thread until LFLT change or until timeout
 */
int lvds_wait_for_lflt_change(void)
{
    int wait_completion = 0;
    int firstDisplayState = -1;
    int secondDisplayState = -1;
    int dispPowerState = -1;

    static int retVal = 0;

    wait_completion = wait_for_completion_interruptible(&lvds_lflt_change);
    if (-ERESTARTSYS == wait_completion) /* Interrupt task has occurred */
    {
        printk("wait_for_lflt interrupted");
    }

    firstDisplayState = atomic_read(&lflt_lvds_first_counter);
    secondDisplayState = atomic_read(&lflt_lvds_second_counter);
    dispPowerState = atomic_read(&sens_disp_counter);

    if(LFLT_MAX_COUNT == firstDisplayState)
    {
        retVal &= ~LFLT_FIRST_DISPLAY_MASK;
        retVal |= (LFLT_FIRST_DISPLAY_MASK & 1);
    }
    else if(LFLT_MIN_COUNT == firstDisplayState)
    {
        retVal &= ~LFLT_FIRST_DISPLAY_MASK;
    }


    if(LFLT_MAX_COUNT == secondDisplayState)
    {
        retVal &= ~LFLT_SECOND_DISPLAY_MASK;
        retVal |= (1 << LFTL_SECOND_DISPLAY_BIT_OFFSET);
    }
    else if(LFLT_MIN_COUNT == secondDisplayState)
    {
        retVal &= ~LFLT_SECOND_DISPLAY_MASK;
    }


    if(SENS_MAX_COUNT == dispPowerState)
    {
        retVal &= ~LFLT_FIRST_DISPLAY_POWER_MASK;
        retVal |= (1 << LFLT_FIRST_DISPLAY_POWER_BIT_OFFSET);
    }
    else if(SENS_MIN_COUNT == dispPowerState)
    {
        retVal &= ~LFLT_FIRST_DISPLAY_POWER_MASK;
    }

#ifdef LFLT_DEBUG_ACTIVE
    retVal |= ( LFLT_FIRST_DISPLAY_FAULT_REASON_OFFSET << atomic_read(&lflt_error_flags));
#endif

    return retVal;
}

extern LVDS_MESSAGES  lvdsMessageTable;

/**
 * @brief      Cyclic thread entry function that checks the state of LFLT
 * @param[in]  data   not used
 * @return     0
 */
static int line_fault_check_thread(void * data)
{
    bool bMuxOn;
    bool  thread_continue       = true;
    int   lflt_first_state      = 0;
    int   lflt_second_state     = 0;
    int   disp_power_state = 0;
    bool  souldSendComplete      = false ;
    /* it is used to debounce a false line fault change
     * (i.e. from present to present and from absent to absent)
     * this flag will be used to signal only valid lflt changes */
    int   last_lflt_first_error_state   = atomic_read(&lflt_lvds_first_counter);
    int   last_lflt_second_error_state  = atomic_read(&lflt_lvds_second_counter);
    int   last_sens_disp_counter        = atomic_read(&sens_disp_counter);

#ifdef LFLT_DEBUG_ACTIVE
    char  lflt_reason       = 0;
    char  lflt_flags        = 0;
#endif
 

    while(thread_continue)
    {
        bMuxOn = lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE2_MODE] & CDE_DIAG_MUX_MASK;
    
        lflt_first_state = gpio_get_value(g_lvds1_lflt);
        lflt_second_state = gpio_get_value(g_lvds2_lflt);
        if(INVALID_GPIO != g_lvds1_sens_disp1b)
        {
            disp_power_state = (gpio_get_value(g_lvds1_sens_disp)) && (gpio_get_value(g_lvds1_sens_disp1b));
        }
        else
        {
            disp_power_state = gpio_get_value(g_lvds1_sens_disp);
        }

        if( (bMuxOn) && (0 == lflt_first_state) && (atomic_read(&lflt_lvds_first_counter) < LFLT_MAX_COUNT) )
        {
            atomic_inc(&lflt_lvds_first_counter);

            if((LFLT_MIN_COUNT + 1) == atomic_read(&lflt_lvds_first_counter))
            {
                LVDS_TRACE(LOG_SERLNK_LFLT_TEXT, LOG_DEBUG(LOG_SERLNK_LFLT_TEXT),( makeLog16_12_4(LOG_SERLNK_LFLT_FIRST_DISP_CNT, (LFLT_MIN_COUNT + 1))),LOG_MAX(sizeof(LOG_SERLNK_LFLT_FIRST_DISP_CNT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            }
            else if(atomic_read(&lflt_lvds_first_counter) < LFLT_MAX_COUNT)
            {
                LVDS_TRACE(LOG_SERLNK_LFLT_TEXT, LOG_DEBUG_OF(LOG_SERLNK_LFLT_TEXT),( makeLog16_12_4(LOG_SERLNK_LFLT_FIRST_DISP_CNT, atomic_read(&lflt_lvds_first_counter))),LOG_MAX(sizeof(LOG_SERLNK_LFLT_FIRST_DISP_CNT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            }
            /* store the line fault reason each time the */
#ifdef LFLT_DEBUG_ACTIVE
            usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
            if(0 == read_lvds_link_device_reg(SER_DEV_ADDR, LFLT_REASON_REG, &lflt_reason))
            {
                lflt_reason &= 0x0F;
                switch(lflt_reason & LFLT_NEG_WIRE_MASK)
                {
                case LFLT_NEG_SHORT_BATT:
                    lflt_flags |= LFLT_NEG_SHORT_BATT_FLAG;
                    break;

                case LFLT_NEG_SHORT_GND:
                    lflt_flags |= LFLT_NEG_SHORT_GND_FLAG;
                    break;

                case LFLT_NEG_OPEN:
                    lflt_flags |= LFLT_NEG_OPEN_FLAG;
                    break;
                }

                switch(lflt_reason & LFLT_POS_WIRE_MASK)
                {
                case LFLT_POS_SHORT_BATT:
                    lflt_flags |= LFLT_POS_SHORT_BATT_FLAG;
                    break;

                case LFLT_POS_SHORT_GND:
                    lflt_flags |= LFLT_POS_SHORT_GND_FLAG;
                    break;

                case LFLT_POS_OPEN:
                    lflt_flags |= LFLT_POS_OPEN_FLAG;
                    break;
                }
            }
#endif
            /* just incremented from LFLT_MAX_COUNT - 1  to LFLT_MAX_COUNT  */
            if((atomic_read(&lflt_lvds_first_counter) == LFLT_MAX_COUNT) && (LFLT_MAX_COUNT != last_lflt_first_error_state))
            {
                /* set debouncing variable to current line fault state */
                last_lflt_first_error_state = LFLT_MAX_COUNT;
                /* LFLT error present for LFLT_SUPERVISION_TIME
                 * inform the taks that waits for line fault error changes */
#ifdef LFLT_DEBUG_ACTIVE
                atomic_set(&lflt_error_flags, lflt_flags);
#endif
                souldSendComplete = true;
            }
        } /* end of first lflt check */

        if( (bMuxOn) && (0 == lflt_second_state) && (atomic_read(&lflt_lvds_second_counter) < LFLT_MAX_COUNT) )
        {
            atomic_inc(&lflt_lvds_second_counter);

            if((LFLT_MIN_COUNT + 1) == atomic_read(&lflt_lvds_second_counter))
            {
                LVDS_TRACE(LOG_SERLNK_LFLT_TEXT, LOG_DEBUG(LOG_SERLNK_LFLT_TEXT),( makeLog16_12_4(LOG_SERLNK_LFLT_SECOND_DISP_CNT,(LFLT_MIN_COUNT + 1))),LOG_MAX(sizeof(LOG_SERLNK_LFLT_SECOND_DISP_CNT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            }
            else if(atomic_read(&lflt_lvds_second_counter) <= LFLT_MAX_COUNT)
            {
                LVDS_TRACE(LOG_SERLNK_LFLT_TEXT, LOG_DEBUG_OF(LOG_SERLNK_LFLT_TEXT),( makeLog16_12_4(LOG_SERLNK_LFLT_SECOND_DISP_CNT, atomic_read(&lflt_lvds_second_counter))),LOG_MAX(sizeof(LOG_SERLNK_LFLT_SECOND_DISP_CNT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            }

            /* just incremented from LFLT_MAX_COUNT - 1  to LFLT_MAX_COUNT  */
            if((atomic_read(&lflt_lvds_second_counter) == LFLT_MAX_COUNT) && (LFLT_MAX_COUNT != last_lflt_second_error_state))
            {
                /* set debouncing variable to current line fault state */
                last_lflt_second_error_state = LFLT_MAX_COUNT;
                souldSendComplete = true;
            }
        }

        if ( INTERNAL_POWER_SUPPLY == lvds_power )
        {
            if( (0 == disp_power_state) && (atomic_read(&sens_disp_counter) < SENS_MAX_COUNT) )
            {
                atomic_inc(&sens_disp_counter);

                if((SENS_MIN_COUNT + 1) == atomic_read(&sens_disp_counter))
                {
                    LVDS_TRACE(LOG_SERLNK_LFLT_TEXT, LOG_DEBUG(LOG_SERLNK_LFLT_TEXT),( makeLog16_12_4(LOG_SERLNK_SENS_FIRST_DISP_CNT_TEXT,(LFLT_MIN_COUNT + 1))),LOG_MAX(sizeof(LOG_SERLNK_SENS_FIRST_DISP_CNT_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                }
                else if(atomic_read(&sens_disp_counter) <= SENS_MAX_COUNT)
                {
                    LVDS_TRACE(LOG_SERLNK_LFLT_TEXT, LOG_DEBUG_OF(LOG_SERLNK_LFLT_TEXT),( makeLog16_12_4(LOG_SERLNK_SENS_FIRST_DISP_CNT_TEXT, atomic_read(&sens_disp_counter))),LOG_MAX(sizeof(LOG_SERLNK_SENS_FIRST_DISP_CNT_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
                }

                /* just incremented from SENS_MAX_COUNT - 1  to SENS_MAX_COUNT  */
                if((atomic_read(&sens_disp_counter) == SENS_MAX_COUNT) && (SENS_MAX_COUNT != last_sens_disp_counter))
                {
                    /* set debouncing variable to current line fault state */
                    last_sens_disp_counter = SENS_MAX_COUNT;
                    souldSendComplete = true;
                }
            }
        }

        if( (bMuxOn) &&  (0 != lflt_first_state) && (atomic_read(&lflt_lvds_first_counter) > LFLT_MIN_COUNT) )
        {
            atomic_dec(&lflt_lvds_first_counter);

            /* just decremented from 1  to 0 */
            if((atomic_read(&lflt_lvds_first_counter) == LFLT_MIN_COUNT) && (LFLT_MIN_COUNT != last_lflt_first_error_state))
            {
                LVDS_TRACE(LOG_SERLNK_LFLT_TEXT, LOG_DEBUG(LOG_SERLNK_LFLT_TEXT),( makeLog16_12_4(LOG_SERLNK_LFLT_FIRST_DISP_CNT, LFLT_MIN_COUNT)),LOG_MAX(sizeof(LOG_SERLNK_LFLT_FIRST_DISP_CNT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

                /* set debouncing variable to current line fault state */
                last_lflt_first_error_state = 0;

                /* LFLT error absent for LFLT_SUPERVISION_TIME reset the flagsl
                 * and inform the taks that waits for line fault error changes */
#ifdef LFLT_DEBUG_ACTIVE
                lflt_flags = 0;
                atomic_set(&lflt_error_flags, lflt_flags);
#endif
                /* inform line fault changed */
                souldSendComplete = true;
            }
            else if(atomic_read(&lflt_lvds_first_counter) > LFLT_MIN_COUNT)
            {
                LVDS_TRACE(LOG_SERLNK_LFLT_TEXT, LOG_DEBUG_OF(LOG_SERLNK_LFLT_TEXT),( makeLog16_12_4(LOG_SERLNK_LFLT_FIRST_DISP_CNT, atomic_read(&lflt_lvds_first_counter))),LOG_MAX(sizeof(LOG_SERLNK_LFLT_FIRST_DISP_CNT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            }
        }

        if( (bMuxOn) &&  (0 != lflt_second_state) && (atomic_read(&lflt_lvds_second_counter) > LFLT_MIN_COUNT) )
        {
            atomic_dec(&lflt_lvds_second_counter);
            /* just decremented from 1  to 0 */
            if((atomic_read(&lflt_lvds_second_counter) == LFLT_MIN_COUNT) && (LFLT_MIN_COUNT != last_lflt_second_error_state))
            {
                LVDS_TRACE(LOG_SERLNK_LFLT_TEXT, LOG_DEBUG(LOG_SERLNK_LFLT_TEXT),( makeLog16_12_4(LOG_SERLNK_LFLT_SECOND_DISP_CNT, LFLT_MIN_COUNT)),LOG_MAX(sizeof(LOG_SERLNK_LFLT_SECOND_DISP_CNT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

                /* set debouncing variable to current line fault state */
                last_lflt_second_error_state = 0;
                souldSendComplete = true;
            }
            else if(atomic_read(&lflt_lvds_second_counter) > LFLT_MIN_COUNT)
            {
                LVDS_TRACE(LOG_SERLNK_LFLT_TEXT, LOG_DEBUG_OF(LOG_SERLNK_LFLT_TEXT),( makeLog16_12_4(LOG_SERLNK_LFLT_SECOND_DISP_CNT, atomic_read(&lflt_lvds_second_counter))),LOG_MAX(sizeof(LOG_SERLNK_LFLT_SECOND_DISP_CNT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            }
        }

        if ( INTERNAL_POWER_SUPPLY == lvds_power )
        {   
            if( (0 != disp_power_state) && (atomic_read(&sens_disp_counter) > SENS_MIN_COUNT) )
            {
                atomic_dec(&sens_disp_counter);
                /* just decremented from 1  to 0 */
                if((atomic_read(&sens_disp_counter) == SENS_MIN_COUNT) && (SENS_MIN_COUNT != last_sens_disp_counter))
                {
                    LVDS_TRACE(LOG_SERLNK_LFLT_TEXT, LOG_DEBUG(LOG_SERLNK_LFLT_TEXT),( makeLog16_12_4(LOG_SERLNK_SENS_FIRST_DISP_CNT_TEXT, SENS_MIN_COUNT)),LOG_MAX(sizeof(LOG_SERLNK_SENS_FIRST_DISP_CNT_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

                    /* set debouncing variable to current line fault state */
                    last_sens_disp_counter = 0;
                    souldSendComplete = true;
                }
            else if(atomic_read(&sens_disp_counter) > SENS_MIN_COUNT)
            {
                LVDS_TRACE(LOG_SERLNK_LFLT_TEXT, LOG_DEBUG_OF(LOG_SERLNK_LFLT_TEXT),( makeLog16_12_4(LOG_SERLNK_SENS_FIRST_DISP_CNT_TEXT, atomic_read(&sens_disp_counter))),LOG_MAX(sizeof(LOG_SERLNK_SENS_FIRST_DISP_CNT_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            }
        }
        
        }

        if(souldSendComplete == true)
        {
            /* LFLT error absent for LFLT_SUPERVISION_TIME reset the flags
             * and inform the taks that waits for line fault error changes */
            /* inform line fault changed */
            souldSendComplete = false;
            complete(&lvds_lflt_change);
        }
        /* each time will exit on timeout, except the time when the thread should stop */
        wait_for_completion_timeout(&lvds_lflt_thread_stop, msecs_to_jiffies(LFLT_SUPERVISION_PERIOD));

        if(kthread_should_stop())
        {
            thread_continue = false;
        }

    }
    return 0;
}

/******************************* start of LFLT for second display ***********************/


/**
 * @brief   Returns the line fault counter:
 * @param   none
 * @return  line fault counter
 */
inline int get_lvds_second_lflt_counter(void)
{
    return atomic_read(&lflt_lvds_second_counter);
}


/**
 * @brief      Set the line fault counter with pedefined value.
 * @param[in]  count   line fault counter to be set
 * @return     none
 */
inline void set_lvds_second_lflt_counter(int count)
{
    if(( count > LFLT_MAX_COUNT ) || (( atomic_read(&lflt_lvds_second_counter) + count ) > LFLT_MAX_COUNT ))
    {
        count = LFLT_MAX_COUNT;
    }
    if(count < 0)
    {
        count = 0;
    }

    atomic_set(&lflt_lvds_second_counter, count);
}

/******************************* end of LFLT ********************************************/

/**
 * @brief      Reset serial link.
 * @param[in]  bCompleteReset   true/false
 * @return     none
 */
void lvds_ResetSerialLink(bool bCompleteReset)
{
    if(true == bCompleteReset)
    {
        atomic_set( &lvds_config_flags, 0);
    }
    else
    {
        int tempFlags = atomic_read(&lvds_config_flags);
        atomic_set( &lvds_config_flags, (unsigned int)tempFlags & ((~(unsigned int)DESERIALIZER_KNOWN) & (~(unsigned int)DESERIALIZER_OK)) );
    }
}

/**
 * @brief Configure deserializer and serializer to stop PRBS test
 * @param none
 * @return OK - success, ERROR fail
 */
static int PRBSConfSTOP(void)
{
    int retVal = 0;
    int retStatus = ERROR;

    /* Allow some time to execute previous command */
    usleep_range(140, 160);

    /* SEREN = 1, CLINKEN = 0, PRBSEN = 0 0x87*/
    retVal = write_lvds_link_device_reg(DESER_DEV_ADDR, REG_04, DESER_REG_R04);
    if(0 == retVal)
    {
        LVDS_TRACE(LOG_SERLNK_PRBS, LOG_DEBUG(LOG_SERLNK_PRBS),((unsigned int*)LOG_SERLNK_PRBS_STOP_D_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        retStatus = OK;
    }
    else
    {
        LVDS_TRACE(LOG_SERLNK_PRBS, LOG_ERROR(LOG_SERLNK_PRBS),((unsigned int*)LOG_SERLNK_PRBS_STOP_D_ERR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
    }

    /* Allow some time to execute previous command */
    usleep_range(140, 160);

    /* SEREN = 1, CLINKEN = 0, PRBSEN = 0 0x87*/
    retVal = write_lvds_link_device_reg(SER_DEV_ADDR, REG_04, DESER_REG_R04);

    if(0 == retVal)
    {
        LVDS_TRACE(LOG_SERLNK_PRBS, LOG_DEBUG(LOG_SERLNK_PRBS),((unsigned int*)LOG_SERLNK_PRBS_STOP_S_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        retStatus = OK;
    }
    else
    {
        LVDS_TRACE(LOG_SERLNK_PRBS, LOG_ERROR(LOG_SERLNK_PRBS),((unsigned int*)LOG_SERLNK_PRBS_STOP_S_ERR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
    }

    return retStatus;
}


/**
 * @brief Configure corresponding Serializer/Deseriliazer registers to start/stop PRBS test
 * @param state - START or GETRESULT or STOP command
 * @param[out] value - Number of errors after PRBS test
 * @return - OK(0) in case of success, ERROR(-1) in case of failure
 */
int PRBSActions(PRBS_TEST_STATE prbsState, uint8_t* prbsErrCount)
{
    int retVal = 0;
    int retStatus = ERROR;
    unsigned char regVal = 0;

    switch(prbsState)
    {
    case PRBS_GETRESULT:
    {
        /* Allow some time to execute previous command */
        usleep_range((unsigned long)140, (unsigned long)160);

        retVal = read_lvds_link_device_reg(DESER_DEV_ADDR, DESER_REG_R0E, &regVal);

        if(0 == retVal)
        {
            LVDS_TRACE(LOG_SERLNK_PRBS, LOG_DEBUG(LOG_SERLNK_PRBS),( makeLog16_12_4(LOG_SERLNK_PRBS_GETRESULT_TEXT, regVal)),LOG_MAX(sizeof(LOG_SERLNK_PRBS_GETRESULT_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            *prbsErrCount = regVal;
        }
        else
        {
            LVDS_TRACE(LOG_SERLNK_PRBS, LOG_ERROR(LOG_SERLNK_PRBS),((unsigned int*)LOG_SERLNK_PRBS_GETRESULT_ERR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }

        /* After GETRESULT Diagnosis doesn't allows to call STOP, so we need to stop here the PRBS test */
        retStatus = PRBSConfSTOP();

        break;
    }

    case PRBS_START:
    {
        /* SEREN = 1 ,CLINKEN = 0, PRBSEN = 1 0xA7 */
        retVal = write_lvds_link_device_reg(SER_DEV_ADDR, REG_04, DESER_REG_R04_PRBS_ON);

        if(0 == retVal)
        {
            LVDS_TRACE(LOG_SERLNK_PRBS, LOG_DEBUG(LOG_SERLNK_PRBS),((unsigned int*)LOG_SERLNK_PRBS_START_S_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            retStatus = OK;
        }
        else
        {
            LVDS_TRACE(LOG_SERLNK_PRBS, LOG_ERROR(LOG_SERLNK_PRBS),((unsigned int*)LOG_SERLNK_PRBS_START_S_ERR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }

        /* Allow some time to execute previous command */
        usleep_range(140, 160);

        /* SEREN = 1, CLINKEN = 0, PRBSEN = 1 0xA7 */
        retVal = write_lvds_link_device_reg(DESER_DEV_ADDR, REG_04, DESER_REG_R04_PRBS_ON);

        if(0 == retVal)
        {
            LVDS_TRACE(LOG_SERLNK_PRBS, LOG_DEBUG(LOG_SERLNK_PRBS),((unsigned int*)LOG_SERLNK_PRBS_START_D_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            retStatus = OK;
        }
        else
        {
            LVDS_TRACE(LOG_SERLNK_PRBS, LOG_ERROR(LOG_SERLNK_PRBS),((unsigned int*)LOG_SERLNK_PRBS_START_D_ERR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }

        break;
    }

    case PRBS_STOP:
    {
        retStatus = PRBSConfSTOP();

        /* Allow some time to execute previous command */
        usleep_range(140, 160);

        /* Read PRBS error counter register 0x0E */
        retVal = read_lvds_link_device_reg(DESER_DEV_ADDR, DESER_REG_R0E, &regVal);

        if(0 == retVal)
        {
            LVDS_TRACE(LOG_SERLNK_PRBS, LOG_DEBUG(LOG_SERLNK_PRBS),( makeLog16_12_4(LOG_SERLNK_PRBS_STOP_GET_TEXT,regVal) ),LOG_MAX(sizeof(LOG_SERLNK_PRBS_STOP_GET_TEXT)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            retStatus = OK;
        }
        else
        {
            LVDS_TRACE(LOG_SERLNK_PRBS, LOG_ERROR(LOG_SERLNK_PRBS),((unsigned int*)LOG_SERLNK_PRBS_STOP_GET_ERR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }

        break;
    }
    default:
    {
        LVDS_TRACE(LOG_SERLNK_PRBS, LOG_WARNING(LOG_SERLNK_PRBS),((unsigned int*)LOG_SERLNK_PRBS_INVALID_PARAM),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        break;
    }
    }

    return retStatus;
}


/**
 * @brief Checks if calibration data is available
 * @return - true  -> calibrationa vailable
           - false -> calibration not available
 */

int incomingEMI_calib(void)
{
    return ( lvds_calib.DataValid > INCOMING_CALIB);
}

/**
 * @brief Configure available calibration
 * @return - OK (0)  -> calibrationa applied succesfully
           -
 */
int configureEMI_Calib()
{
    unsigned int retval = 0,local_ret = 0;
    unsigned char reg_val = 0;

    /* serializer */

    if ( (lvds_calib.DataValid & INCOMING_CALIB_PREEMP ) && (lvds_calib.DataValid & PREEMPHASIS_AVAILABLE))
    {
        /* apply preemphasis */
        reg_val =  (SER_REG_R05 & ~PREEMPHASIS_MASK);
        reg_val |= (lvds_calib.Preemphasis & PREEMPHASIS_MASK);
        usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
        local_ret = write_lvds_link_device_reg(SER_DEV_ADDR, REG_05, reg_val);
        if (0 == local_ret)
        {
            lvds_calib.DataValid &= ~INCOMING_CALIB_PREEMP;
        }
        else
        {
            LVDS_TRACE(LOG_SERLNK_EMI, LOG_ERROR(LOG_SERLNK_EMI),((unsigned int*)LOG_SERLNK_EMI_PREEMPHASIS_SET_ERR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            retval |= 1;
        }
    }

    if ( (lvds_calib.DataValid & INCOMING_CALIB_SPECTRUM ) && (lvds_calib.DataValid & SPREAD_SPECTRUM_AVAILABLE) )
    {
        /* apply spread spectrum */
        reg_val =  (SER_REG_R02 & ~SPREAD_SPECTRUM_MASK );
        reg_val |= ( (lvds_calib.Spread_Spectrum << 5) & SPREAD_SPECTRUM_MASK );
        usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
        local_ret = write_lvds_link_device_reg(SER_DEV_ADDR, REG_02, reg_val);
        if (0 == local_ret)
        {
            lvds_calib.DataValid &= ~INCOMING_CALIB_SPECTRUM;

        }
        else
        {
            LVDS_TRACE(LOG_SERLNK_EMI, LOG_ERROR(LOG_SERLNK_EMI),((unsigned int*)LOG_SERLNK_EMI_SPECTRUM_SET_ERR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            retval |= 2;
        }
    }
    /* deserializer */

    if ( (lvds_calib.DataValid & INCOMING_CALIB_EQUAL) && (lvds_calib.DataValid & EQUALIZER_AVAILABLE) )
    {
        /* Cable Equalizer Boost */
        usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
        local_ret |=  read_lvds_link_device_reg(DESER_DEV_ADDR, REG_05, &reg_val);
        if ( 0 == local_ret )
        {
            reg_val &= (~EQUALIZER_MASK);
            reg_val |= (lvds_calib.Cable_Equalizer & EQUALIZER_MASK) ;
            usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
            local_ret =  write_lvds_link_device_reg(DESER_DEV_ADDR, REG_05, reg_val);
            if (0 != local_ret)
            {
                LVDS_TRACE(LOG_SERLNK_EMI, LOG_ERROR(LOG_SERLNK_EMI),((unsigned int*)LOG_SERLNK_EMI_EQUALIZER_WRITE_ERR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                retval |= 4;
            }
        }
        else
        {
            LVDS_TRACE(LOG_SERLNK_EMI, LOG_ERROR(LOG_SERLNK_EMI),((unsigned int*)LOG_SERLNK_EMI_EQUALIZER_READ_ERR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            retval |= 8;

        }
        if (0 == local_ret)
        {
            lvds_calib.DataValid &= ~INCOMING_CALIB_EQUAL;
        }
    }

    if ( (lvds_calib.DataValid & INCOMING_CALIB_SPECTRUM_DSRL) && (lvds_calib.DataValid & SPREAD_SPECTRUM_DSRL_AVAILABLE) )
    {
        /* apply spread spectrum */
        usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
        local_ret |=  read_lvds_link_device_reg(DESER_DEV_ADDR, REG_02, &reg_val);
        if ( 0 == local_ret )
        {
            reg_val &= (~SPREAD_SPECTRUM_DSRL_MASK);
            reg_val |= ( (lvds_calib.Spread_Spectrum_Deserializer << 6) & SPREAD_SPECTRUM_DSRL_MASK) ;
            usleep_range(SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY,SER_LINK_CONFIG_NEXT_MESSAGE_UDELAY_MAX);
            local_ret =  write_lvds_link_device_reg(DESER_DEV_ADDR, REG_02, reg_val);
            if (0 != local_ret)
            {
                LVDS_TRACE(LOG_SERLNK_EMI, LOG_ERROR(LOG_SERLNK_EMI),((unsigned int*)LOG_SERLNK_EMI_SPECTRUM_DSRL_WRITE_ERR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                retval |= 16;
            }
        }
        else
        {
            LVDS_TRACE(LOG_SERLNK_EMI, LOG_ERROR(LOG_SERLNK_EMI),((unsigned int*)LOG_SERLNK_EMI_SPECTRUM_DSRL_READ_ERR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            retval |= 32;

        }
        if (0 == local_ret)
        {
            lvds_calib.DataValid &= ~INCOMING_CALIB_SPECTRUM_DSRL;
        }
    }

    return retval;
}


bool lvds_cable_ok(void)
{
    bool retVal = true;
    static int pwr_err_cnt = 0;

    if (true == atomic_read (&gDisplayPowerOFF))
    {
        retVal = true;
    }
    else
    {
        if ( (0 == gpio_get_value( g_lvds1_sens_disp)) && (lvds_power == INTERNAL_POWER_SUPPLY))
        {
            if ( 0 != gpio_get_value( g_lvds1_lflt )  )
            {
                if ((pwr_err_cnt++ % SER_LINK_MAX_HIGH_FREQ_ERR_MSG) < SER_LINK_MAX_SUCCESSIVE_HIGH_FREQ_ERR_MSG)
                {
                LVDS_TRACE(LOG_SERLNK_POWER_ERROR, LOG_ERROR(LOG_SERLNK_POWER_ERROR),((unsigned int*)LOG_SERLNK_POWER_ERROR_TEXT),MAX_LT_SIZE, LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );            
                LVDS_TRACE(LOG_SERLNK_POWER_ERROR, LOG_ERROR(LOG_SERLNK_POWER_ERROR),(makeLog16_12_4(LOG_SERLNK_POWER_ERROR_TEXT_ERR_CNT, pwr_err_cnt)),MAX_LT_SIZE, LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );            
                }
            }
        }
        
        if (0 == gpio_get_value( g_lvds1_lflt )  )
        {
            retVal = false;
        }
        else
        {
            pwr_err_cnt = 0;
            retVal = true;
        }

    }
    return retVal;
}

void SetBWS2State(const unsigned int bws2Value)
{
    gpio_set_value(LVDS2_BWS_PAD, bws2Value);
}

int lvds_get_of_property(struct platform_device *pdev)
{
    struct device_node *np       = pdev->dev.of_node;
    int  err                     = -ENODEV;
    int iRet                     = 0;
    int lvds1_bws         = 0;
    int lvds1_lflt        = 0;
    int lvds1_int         = 0;
    int lvds1_en_disp     = 0;
    int lvds1_en_disp1b   = 0;
    int lvds1_sens_disp   = 0;
    int lvds1_sens_disp1b = 0;
    int lvds2_bws         = 0;
    int lvds2_lflt        = 0;
    int lvds_pwdn         = 0;
    unsigned int gpio_dreg       = 0;
    unsigned int pwdn_mask       = 0;
    unsigned int uart_interrupt  = 0;
    unsigned int uart_baseadd    = 0;

    unsigned int lvdsSpeed       = 0;
    unsigned int lvdsBws         = 0;
    unsigned int lvdsPreemp      = 0;
    unsigned int lvdsEqual       = 0;
    unsigned int lvdsSpectDsrl   = 0;
    unsigned int lvdsSpect       = 0;
    unsigned int lvdsPower       = INTERNAL_POWER_SUPPLY;

    /* Get hardware configuration from DTB */
    lvds1_bws  = of_get_named_gpio(np, "gpio_lvds1_bws", 0);
    if( !gpio_is_valid( lvds1_bws ) )
    {
        printk(KERN_ERR "LVDS: invalid or missing LVDS1-gpio for bws\n");
        return err;
    }

    lvds1_lflt = of_get_named_gpio(np, "gpio_lvds1_lflt", 0);
    if( !gpio_is_valid( lvds1_lflt ) )
    {
        printk(KERN_ERR "LVDS: invalid or missing LVDS1-gpio for lflt\n");
        return err;
    }

    lvds1_int  = of_get_named_gpio(np, "gpio_lvds1_int", 0);
    if( !gpio_is_valid( lvds1_int ) )
    {
        printk(KERN_ERR "LVDS: invalid or missing LVDS1-gpio for int pad\n");
        return err;
    }

    lvds1_en_disp  = of_get_named_gpio(np, "gpio_lvds1_en_disp", 0);
    if( !gpio_is_valid( lvds1_en_disp ) )
    {
        printk(KERN_ERR "LVDS: invalid or missing LVDS1-gpio for enable display pad\n");
        return err;
    }
    
    lvds1_en_disp1b  = of_get_named_gpio(np, "gpio_lvds1_en1b_disp", 0);
    if( !gpio_is_valid( lvds1_en_disp1b ) )
    {
        printk(KERN_WARNING "LVDS: invalid or missing LVDS1-gpio for enable display1b pad\n");
    }
    else
    {
        g_lvds1_en_disp1b = lvds1_en_disp1b;
    }

    lvds1_sens_disp  = of_get_named_gpio(np, "gpio_lvds1_sens_disp", 0);
    if( !gpio_is_valid( lvds1_sens_disp ) )
    {
        printk(KERN_ERR "LVDS: invalid or missing LVDS1-gpio for sens display display pad\n");
        return err;
    }

    lvds1_sens_disp1b  = of_get_named_gpio(np, "gpio_lvds1_sens1b_disp", 0);
    if( !gpio_is_valid( lvds1_sens_disp1b ) )
    {
        printk(KERN_WARNING "LVDS: invalid or missing LVDS1-gpio for sens display1b pad\n");
    }
    else
    {
        g_lvds1_sens_disp1b = lvds1_sens_disp1b;
    }

    lvds2_bws = of_get_named_gpio(np, "gpio_lvds2_bws", 0);
    if( !gpio_is_valid( lvds2_bws ) )
    {
        printk(KERN_ERR "LVDS: invalid or missing LVDS2-gpio for bws pad\n");
        return err;
    }

    lvds2_lflt = of_get_named_gpio(np, "gpio_lvds2_lflt", 0);
    if( !gpio_is_valid( lvds2_lflt ) )
    {
        printk(KERN_ERR "LVDS: invalid or missing LVDS2-gpio for lflt pad\n");
        return err;
    }

    lvds_pwdn = of_get_named_gpio(np, "gpio_lvds_pwdn", 0);
    if( !gpio_is_valid( lvds_pwdn ) )
    {
        printk(KERN_ERR "LVDS: invalid or missing LVDS-gpio for power down\n");
        return err;
    }

    iRet = of_property_read_u32(np, "lvds_pwdn_mask", &pwdn_mask);
    if( iRet )
    {
        printk(KERN_ERR "LVDS: invalid or missing LVDS1-power down mask\n");
        return err;
    }

    iRet = of_property_read_u32(np, "lvds_pwdn_gpio_reg", &gpio_dreg);
    if( iRet )
    {
        printk(KERN_ERR "LVDS: invalid or missing LVDS1-power down gpio register\n");
        return err;
    }

    iRet = of_property_read_u32(np, "uart_interupt", &uart_interrupt);
    if(iRet)
    {
        printk(KERN_ERR "LVDS: Uart interrupt number could not be read \n");
        return err;
    }

    iRet = of_property_read_u32(np, "uart_base_address", &uart_baseadd);
    if(iRet)
    {
        printk(KERN_ERR "LVDS: Uart base address could not be read \n");
        return err;
    }

    /* Update variables with hardware configuration read from dtb */
    g_lvds1_bws       = lvds1_bws;
    g_lvds1_lflt      = lvds1_lflt;
    g_lvds1_int       = lvds1_int;
    g_lvds1_en_disp   = lvds1_en_disp;
    g_lvds1_sens_disp = lvds1_sens_disp;

    g_lvds2_bws       = lvds2_bws;
    g_lvds2_lflt      = lvds2_lflt;

    g_lvds_pwdn       = lvds_pwdn;
    g_pwdn_mask       = pwdn_mask;
    g_gpio_dreg       = gpio_dreg;

    g_uart_interrupt     = uart_interrupt;
    g_uart4_base_address = uart_baseadd;

    /* Get display coding parameters from dtb */

    iRet = of_property_read_u32(np, "lvdsSpeed", &lvdsSpeed);
    if(iRet)
    {
        printk(KERN_ERR "LVDS: Seed could not be read \n");
        return err;
    }

    iRet = of_property_read_u32(np, "lvdsBws", &lvdsBws);
    if(iRet)
    {
        printk(KERN_ERR "LVDS: Bws could not be read \n");
        return err;
    }

    iRet = of_property_read_u32(np, "lvdsPreemp", &lvdsPreemp);
    if(iRet)
    {
        printk(KERN_ERR "LVDS: Preemphasis could not be read \n");
        return err;
    }

    iRet = of_property_read_u32(np, "lvdsEqual", &lvdsEqual);
    if(iRet)
    {
        printk(KERN_ERR "LVDS: Equalalisation could not be read \n");
        return err;
    }

    iRet = of_property_read_u32(np, "lvdsSpectDsrl", &lvdsSpectDsrl);
    if(iRet)
    {
        printk(KERN_ERR "LVDS: Spectrum deserializer could not be read \n");
        return err;
    }

    iRet = of_property_read_u32(np, "lvdsSpectrum", &lvdsSpect);
    if(iRet)
    {
        printk(KERN_ERR "LVDS: Spectrum could not be read \n");
        return err;
    }

    iRet = of_property_read_u32(np, "lvdsPower", &lvdsPower);
    if(iRet)
    {
        printk(KERN_ERR "LVDS: Power type could not be read \n");
        return err;
    }

    /* Update variables with coding parameters read from dtb */

    lvds_bws          = lvdsBws;
    lvds_speed        = lvdsSpeed;
    lvds_power        = lvdsPower;
    lvds_calib.Cable_Equalizer              = lvdsEqual;
    lvds_calib.Preemphasis                  = lvdsPreemp;
    lvds_calib.Spread_Spectrum              = lvdsSpect;
    lvds_calib.Spread_Spectrum_Deserializer = lvdsSpectDsrl;
    lvds_calib.DataValid                    = SPREAD_SPECTRUM_AVAILABLE | PREEMPHASIS_AVAILABLE | EQUALIZER_AVAILABLE | SPREAD_SPECTRUM_DSRL_AVAILABLE;

    return 0;
 }
