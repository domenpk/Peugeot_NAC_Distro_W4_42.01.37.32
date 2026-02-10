/*
 *  LVDS Driver Wave2_5: Input Output. Handles LVDS driver input output with services/users.
 *  For more details look to LVDS_Network_Layer design object under LVDS_IO.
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
 *  Date             Author              Reason
 *  14.06.2019       Ceban Eugeniu       WaveXRbt#10212: Fixes to be done based on new KW version 12.3
 *  23.04.2019       Ceban Eugeniu       Display Manager doesn't take into account error from display (WaveXRbt#9615)
.*  10.03.2016       Iulian Ungureanu    Send to DLT the content of pBuffer (messages that are sent to VUC) - PSAExSgp#1003.
 *  15.01.2016       Andrei Zanoaga      Add internal/external power management
 *  07.12.2015       Alexandru OANA      Close display on VLOW
 *  17.11.2015       Lavinia Dumitru     MRNEVSgp#8627: BWS Change for 2nd Display done inside lvds_ts driver
 *  02.11.2015       Lavinia Dumitru     MRNEVSgp#7377: LVDS driver tries to configure the serializer even though there is no display connected
 *  04.09.2015       Mihaela Asavei      Merge parallel versions(MRNEVSgp#3491)
 *  27.07.2015       Ursache Dan         MRNEVSgp#5064: [SSW][Graphics and Video] System dont reset if wrong display is connected to the system
 *  30.06.2015       George Apostol      MRNEVSgp#4259: [CR][SSW][InputDevice] W2 V5.1 re-base to Wave1 OVIP:5.3.0.33
 *  15.06.2015       Mihaela Carp        OVIP_SSW:LVDS: Fix read buffer overrun in trace application and LVDS driver (OvipRbt#37645)
 *  10.06.2015       Mihaela Carp        SSW:LVDS:KW deviations in cw1520 delivery(MRNEVSgp#3716)
 *  04.05.2015       Olivia Popa         Improve LVDS Driver Init sequence
 *  22.04.2015       Ionut Lismanu       Added new ioctl to get driver state set by LCS (OvipRbt#34179)
 *  25.03.2015       Olivia Popa         Merge on WAVE2_5 from WAVE1_5
 *  17.02.2015       Ionut Lismanu       Remove print from interrupt context (OvipRbt#28209)
 *  19.12.2014       Olivia Popa         EMI Calibration update
 *  12.10.2014       Andrei Zanoaga      patched for kernel 3.10 (no device tree)
 *  05.12.2014       Olivia Popa         Thread stop will be handlled outside the softirq, using a workqueue for lflt.
 *  05.12.2014       Ionut Lismanu       Moved datainit after gpioinit (PR OvipRbt#26340)
 *  21.11.2014       Olivia Popa         Add Calibration_Fct_LVDS support
 *  20.11.2014       Andrei Zanoaga      EMI Calibration
 *  12.11.2014       Ionut Lismanu       Merge Touch Simulation Implementations(OvipRbt#24483)
 *  11.11.2014       Olivia Popa         Merge on Wave1_5
 *  31.10.2014       Alexandru OANA      Bring PRBS on SOP2
 *  29.10.2014       Andrei Zanoaga      Support for Conti DG7TP
 *  24.10.2014       Olivia POPA         Modified check for display type coding and added bws check
 *  23.10.2014       Mihaela Carp        OvipRbt#23596: SOP2:LVDS: dump register content of UART driver & serializer at startup
 *  22.09.2014       Andrei Zanoaga      Added check for display type coding
 *  29.10.2014       Ionut Lismanu       Added new iocontrols for test purpose( OvipRbt#22466 )
 *  16.10.2014       Radu Ioan           PRBS_Test
 *  15.10.2014       Alexandru OANA      Merge on SOP1 from SOP2
 *  19.09.2014       Alexandru OANA      Stop line fault thread on shutdown
 *  04.09.2014       Dan Dulman          Added touch simulation mode (OvipRbt#20669)
 *  29.08.2014       Olivia POPA         Added gateway filter ioctl
 *  26.08.2014       Olivia Popa         Modified HapticsProfile
 *  01.08.2014       Olivia POPA         Return error if kernel/user space write failed
 *  31.07.2014       Andrei Zanoaga      Added new messages for capacitive multitouch displays
 *  28.07.2014       Alexandru OANA      Splitted logging ID ranges
 *  25.07.2014       Alexandru OANA      Added IOCTL for DLT printing of driver errors
 *  04.04.2014       Andrei Zanoaga      Send EVD_DEFAUT to VUC, reintroduced diag response state, fixed error reporting in uart/init.
 *  18.02.2014       Sorin Moldoveanu    Early backlight control
 *  03.02.2014       Andrei Zanoaga      fixed interface availability & added new function
 *  06.01.2014       Andrei Zanoaga      fixed supervision issues
 *  13.12.2013       Andrei Zanoaga      fixed CDE_DGT LC PHASE after cancel shutdown
 *  09.12.2013       Andrei Zanoaga      minor fixes on the DGT LC state, removed message scheduler code from IO
 *  25.11.2013       Andrei Zanoaga      minor fixes
 *  11.11.2013       Andrei Zanoaga      addes some aditional traces. minor fixes
 *  18.10.2013       Andrei Zanoaga      updated accoding to latest message specification.
 *  27.09.2013       Andrei Zanoaga      added can lvds gateway api
 *  12.08.2013       Andrei Zanoaga      added new io controls according to requirements
 *  05.08.2013       Andrei Zanoaga      added L&T string concept
 *  09.07.2013       Andrei Zanoaga      changed ePOWER_DEGRADATION values to be compatible with the ones from LC
 *  10.06.2013       Andrei Zanoaga      moved the serial link config into the driver message scheduler thread
 *  07.05.2013       Alin Liteanu        Added IOCTL for Supervision, Message Scheduler Errors
 *  13.03.2013       Andrei Zanoaga      L&T support, merge & minor fixes
 *  16.04.2013       Ionut Frunza        OvipRbt#1462 included fixes:default values for cde_dgt and bit order mapping
 *  13.03.2013       Andrei Zanoaga      First version
 *
 */

#include "lvds_version.h"
#include <linux/errno.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/interrupt.h>
#include <linux/poll.h>
#include <asm/uaccess.h>
#include <asm/io.h>
#include <asm/param.h>
#include <asm/atomic.h>
#include <linux/sched.h>
#include <linux/ioport.h>
#include <linux/init.h>
#include <linux/console.h>
#include <linux/sysrq.h>
#include <linux/platform_device.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/rational.h>
#include <linux/slab.h>
#include <asm/irq.h>
#include <lvds_timer.h>
#include <lvds_io.h>
#include <mx6_lvds_uart.h>
#include <lvds_msgsch.h>
#include <lvds_touchscreen.h>
#include <linux/kthread.h>
#include <lvds_serial_link.h>
#include "lvds_trace.h"
#include <lvds_gateway.h>
#include <linux/sort.h>
#include <linux/time.h>
#include <lvds_io_test.h>
#include <net/sock.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>
#include <linux/of.h>
#include <linux/of_platform.h>
#include <linux/miscdevice.h>


/*

            Byte 1                                    Byte 2
 * | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |        | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |


 */

#define LOG_ID_IO_SEND_DISPLAY_EMI                  ( LOG_START_LVDS_IO)

#define LOG_ID_IO_SEND_DISPLAY_CODING               ( LOG_START_LVDS_IO+1)
#define LOG_ID_IO_SEND_DISPLAY_CODING_ERR           ( LOG_START_LVDS_IO+2)

#define LOG_ID_IO_CTRL                              ( LOG_START_LVDS_IO+3 )
#define LOG_ID_IO_CTRL_TEXT                         "RECIOCTL %i  %i "

#define LOG_ID_INCOMING_EVT                         ( LOG_START_LVDS_IO+4 )

#define LOG_ID_INCOMING_EVT_VUC_WRITE_ERROR         ( LOG_START_LVDS_IO+5 )
#define LOG_ID_OUTGOING_EVT_VUC                     ( LOG_START_LVDS_IO+6 )

#define LOG_ID_GET_DISPLAY_TYPE                                  ( LOG_START_LVDS_IO+7 )
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_1                           "INVLID_FD_CNT_RD"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_2                           "FAILED_READ_FILE"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_3                           "NO_CMD_PRMS_FOND"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_4                           "CMD_LINE_TOO_BIG"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_5                           "INVALID_CMD_ARGS"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_6                           "UNKNOWN_DSP_TYPE"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_7                           "DSP_TYPE_NOTFOUN"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_8                           "SOP1_DISPL_FOUND"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_9                           "SOP2_DISPL_FOUND"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_10                          "LOW_BSW_FOUND   "
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_11                          "HIGH_BSW_FOUND  "
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_111                         "HIBW_BSW_FOUND  "
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_12                          "UNKNWN_BSW_FOUND"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_13                          "BSW_NOT_FOUND   "
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_14                          "PREEMP_FOUND %i "
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_15                          "PREEMP_NOT_FOUND"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_16                          "UNKN_PREEMP_FOUN"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_17                          "EQUALIZ_FOND %i "
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_18                          "EQUALZ_NOT_FOUND"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_19                          "UNKN_EQUAL_FOUND"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_20                          "SPECTRUM_FND %i "
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_21                          "SPECTR_NOT_FOUND"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_22                          "UNKN_SPECTR_FOUN"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_23                          "SPCTR_DSRL_FD %i"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_24                          "SPCTR_DSR_NOT_FD"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_25                          "UKN_SPCTR_DSR_FD"
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_26                          "ERROR_POWER  %i "
#define LOG_ID_GET_DISPLAY_TYPE_TEXT_27                          "POWER_SUPPLY %i "

#define LOG_ID_CONFIG_DISPLAY                       ( LOG_START_LVDS_IO+8 )
#define LOG_ID_CONFIG_DISPLAY_TEXT_ERR_1            "CONFIG_DISP_ERRO"
#define LOG_ID_CONFIG_DISPLAY_TEXT_ERR_2            "CFG_DISP_UARTERR"

#define LOG_ID_IO_PRBS                              ( LOG_START_LVDS_IO+9)

#define LOG_ID_IO_PRBS_START_TEXT                   "PRBS_START      "
#define LOG_ID_IO_PRBS_START_WQ_ERR_TEXT            "PRBS_STAR_WQ_ERR"

#define LOG_ID_IO_PRBS_STOP_TEXT                    "PRBS_STOP       "
#define LOG_ID_IO_PRBS_STOP_WQ_ERR_TEXT             "PRBS_STOP_WQ_ERR"

#define LOG_ID_IO_PRBS_GET_TEXT                     "PRBS_GET        "
#define LOG_ID_IO_PRBS_GET_WQ_ERR_TEXT              "PRBS_GET_WQ_ERR "

#define LOG_ID_IO_PRBS_INVAL_SEQ_TEXT               "PRBS_INVAL_SEQ  "
#define LOG_ID_IO_PRBS_INVAL_TEXT                   "PRBS_INVAL_PAR2 "
#define LOG_ID_IO_PRBS_NULL_PARAM_TEXT              "PRBS_NULL_PARAM "

#define LOG_ID_IO_WQ                                ( LOG_START_LVDS_IO+10)
#define LOG_ID_IO_WQ_CANNOT_CR_WQ_TEXT              "CANNOT_CREATE_WQ"
#define LOG_ID_IO_WQ_LF_STOP_TEXT                   "LFLT_TH_STOPPED "
#define LOG_ID_IO_WQ_WQ_NOT_CR_TEXT                 "WQ_NOT_CREATED  "
#define LOG_ID_IO_WQ_WORK_ADD_TEXT                  "LFLT_WQ_WK_ADDED"


/* according to message catalog: */
#define VUC_RTP_DIAG_DEV                            "/dev/vuc_dia"
#define CUSTOMER_DIAG_CHANNEL_ID                    0x50U /*Channel 0x10 + write on vuc flag */
#define CUSTOMER_DIAG_DGT_DEFECT_EVENT_OP           0x06U

/*END LOG & TRACE */


#define CONTINENTAL_DG4TP_COMPATIBLE                             0U
#define CONTINENTAL_DG7TP_COMPATIBLE                             1U
#define UNSUPPORTED_DISPLAY                                      2U
#define BWS_LOW                                                  0U
#define BWS_HIGH                                                 1U
#define BWS_HIBW                                                 2U


#define SERIAL_IMX_MAJOR                            84U
#define MINOR_START                                 16U
#define DEV_NAME                                    "lvds_ts"

/* default backlight as agreed with display SW team */
#define DEFAULT_RHEOSTATAGE_S1                         0x52U
#define DEFAULT_RHEOSTATAGE_S2                         0x52U

/* DGT enabled by default */
#define DEFAULT_DISPLAY_ON_S1                          0x10U
#define DEFAULT_DISPLAY_OFF_S1                         0x90U /* +Dark0 */

#define DEFAULT_DISPLAY_ON_S2                          0x04U
#define DEFAULT_DISPLAY_OFF_S2                         0x14U /* +Dark0 */

#define LVDS_HAPTICS_INVALIDE_PROFILE_VALUE            0xFFU

#define LVDS_WRITE_MAX_BUFF_SIZE                    1024U

#define M_HEX_ASCII(C) ( (C >= '0' && C <= '9') ? (C - '0') : ( (C >= 'A' && C <= 'F') ? (C - 'A' + 10) : (C) ) )


extern int g_lvds1_bws;
extern int g_lvds1_lflt;
extern int g_lvds1_int;
extern int g_lvds1_en_disp;
extern int g_lvds1_en_disp1b;
extern int g_lvds1_sens_disp;
extern int g_lvds1_sens_disp1b;

extern int g_lvds2_bws;
extern int g_lvds2_lflt;

extern int g_lvds_pwdn;
extern unsigned int g_pwdn_mask;
extern unsigned int g_gpio_dreg;


static volatile bool bVlowPresent= false;
static volatile atomic_t gDriverLcsState;  /* Variable will store driver state set by LCS */
static struct mutex    mutexDiagSync ;

static struct workqueue_struct *s_workqueue_lflt = NULL;
static struct work_struct s_lflt_init_work;

static int          DRV_open( struct inode*, struct file* );
static ssize_t      DRV_read( struct file *file, char *buf, size_t len, loff_t *pos );
static ssize_t      DRV_write( struct file *file, const char *buf, size_t len, loff_t *pos );
static unsigned int DRV_poll( struct file *file, struct poll_table_struct *wait );
static long         DRV_ioctl(  struct file *file, unsigned int request, unsigned long ulUserAddress );
static long         DRV_functional_ioctl( unsigned int request, unsigned long ulUserAddress );
static int          DRV_remove(struct platform_device *pdev);
static int          DRV_probe(struct platform_device *pdev);

static int SetPRBSOptions(PRBS_TEST_OPTIONS* prbs_data);


static void     DRV_InitMutices(void);
static void     DRV_FreeMutices(void);
static void     DRV_AllocReqMemory(void);
static void     DRV_FreeReqMemory(void);
static void     DRV_InitStructures(void);
static void     DRV_InitMsgData(void);
static int      SMH_InitTimers(void);
static void     SMH_StopTimers(void);
static void     DRV_ValidateCodingParams(void);

static void     CancelSleep(void);
static void __exit DRV_exit(void);
static int __init DRV_init(void);
static void PrepareToSleep(void);
SPORADIC_ACTION SetLifecyclePhase(SPORADIC_ACTION action_id);
static void SleepTimerExpired(TimerHandle timer_id);
static void StopSupervisionWQ(void);
static void InitLfltWQ(void);
static void DestroyLfltWQ(void);
static void lflt_stop_supervision_work(struct work_struct *work);



/* io-controls */

static int ioctlSetScreenBacklight(unsigned char ucValue);
static int ioctlSetLuminosity(unsigned char ucLum);
static int ioctlSetDGTEnable(bool bDgtState);
static int ioctlDiagEnableMUXSupervision(bool bDiagMux);
static int ioctlSetDarkMode(eSCREEN_MODE eState) ;
int ioctlSetLifecyclePhase(eLIFECYCLE_PHASE eLcPhaseByte);
static int ioctlSetDefaultClean(bool bClean);
static int ioctlSetInterdMemoDef(bool bActivate);
static int ioctlSetInfoCom(bool bActivate);
static int ioctlSetSecurisationEtatPrincipal(unsigned char clearingRequest);
static int ioctlSetHapticsProfile(unsigned char ucHapticsProfile);
static int ioctlSetHapticsLevel(unsigned char ucHapticsLevel);
static int ioctlSetBaudRate(unsigned int uiBaudRate);
static int ioctlGetEtatDsgnPush(const char* ulUserAddress);
static int ioctlGetEtatDsgnDefaultTimingVideo(const char* ulUserAddress);
static int ioctlGetDefectOfDgt(const unsigned int* iResult) ;
static int ioctlGetEtatDsgnDefaultInfoTactile(const char* ulUserAddress);
static int ioctlNotifyDefectOnVideoAndTouch(const unsigned int* iCurrentState);
static int ioctlEvtDefGetEventType(const unsigned int* ulUserAddress) ;
static int ioctlEvtDefGetBSIContextMatching(const unsigned int* ulUserAddress);
static int ioctlEvtDefGetDegradedModeNumber(const unsigned int* ulUserAddress);
static int ioctlEvtDefGetInfoDefault(char* ulUserAddress);

static int ioctlNetLifePhase(eNET_LIFE_PHASE lifePhase);
static int ioctlStartMessageSupervision( bool bValue );
static int ioctlStopMessageSupervision( const bool* bUserAddress );
static int ioctlGetSlaveSupervision( const bool* bUserAddress );
static int ioctlStartLFLTSupervision(void);
static int ioctlStopLFLTSupervision( const int * iUserAddress );
static int ioctlGetLFLTFirstCounter( const int * iUserAddress );
static int ioctlSetLFLTFirstCounter( const int * iUserAddress );
static int ioctlGetLFLTSecondCounter( const int * iUserAddress );
static int ioctlSetLFLTSecondCounter( const int * iUserAddress );
static int ioctlNotifyLFLTChange(const int* iUserAddress);
static int ioctlConfigDisplay(const DiagMessage* dMsg );
static int ioctlGetGatewayState( const int* iUserAddress );
static int ioctlGetMsgSchState(const int* iUserAddress );
static int ioctlSetGatewayMaxMsgSize( const unsigned long iUserAddress );
static int ioctlSetGatewayState(const bool iUserAddress );
static int ioctlSetGatewayFilter(const GATEWAY_FILTER* Filter );
static int ioctlGetNetworkStatus(const unsigned int* uiNewState);
static int ioctlGetNetworkFirstConStatus(const unsigned int* uiNewState);
static int ioctlGetNetworkLFLTStatus(const unsigned int* uiNewState);
static int ioctlNotifyNetworkStatusChanged(const unsigned int* uiNewState);
static int ioctlHandlePowerDegradation(ePOWER_DEGRADATION ePd);
static int ioctlSuppressReceivedFrames(const unsigned int* value); /* Debug IOCTL */
static int ioctlGetSlotIndex(const int* value);
static int ioctlGetIsDriverAlive(const bool* userData );
static int ioctlSetIsDriverAlive(const bool* userData );
static int ioctlEnableDisplay(const bool* userData );
static int ioctlSetPRBSOptions(PRBS_TEST_OPTIONS* opt );
static int ioctlGetDriverVersion(unsigned int* pDRV_INFO);
static int ioctlGetLifecyclePhase(const int *iUserAddress);
static int ioctlGetManageTouchScreenCommandStatus(const unsigned int* userData );
static int ioctlSerialLinkPrintRegisters(void);
static int ioctlUartPrintRegisters(void);
static int ioctlSetEmiCalibration (const struct LVDS_EMI_CALIB* u_calib );
static int ioctlGetDriverLcsState(const unsigned int *userData);
static int ioctlSetBWS2State(const unsigned int bws2Value);
static int ioctlGetSerFailCnt(const unsigned int* userData);

inline static bool validateEMI_Params(const struct LVDS_EMI_CALIB* calib);

extern atomic_t      bIsCOMOFF;        /* retains state of COMOFF . written from multiple threads */
extern unsigned int  gSkipMessagesCount;
extern bool is_NCS_TimerStarted;
extern unsigned int pwdnStatus;
extern atomic_t gDispTimeoutsCntRECV;
extern atomic_t gDispVlowCnt;
extern atomic_t gSlotIndex;
extern unsigned int gSerializerFailedCnt;        /* Counter of failed serializer attempts used as check for B1004-04 DTC */

struct file_operations  DRV_fops = {
        owner:  THIS_MODULE,
        open:   DRV_open,
        write:  DRV_write,
        read:   DRV_read,
        poll:   DRV_poll,
        unlocked_ioctl: DRV_ioctl,
};

LVDS_MESSAGES  lvdsMessageTable;

volatile atomic_t           gSuppressTouchRealEvents;       /* If true, real touches won't be considered */
MANAGE_TOUCHSCREEN_COMMANDS manageTouchScreenCommands = ACTIVE;
PRBS_TEST_STATE prbsTestState = PRBS_NOT_ACTIVE;

static atomic_t  gIsDriverAlive;
extern volatile int mx6_uart_get_drv_mode;
extern struct LVDS_EMI_CALIB lvds_calib;
extern unsigned int lvds_bws;
extern unsigned int lvds_speed;
extern unsigned int lvds_power;
volatile atomic_t gPrintDispTimerState = { TIMER_CREATED };
volatile atomic_t gDisplayPowerOFF;   /* get the value of EN_DISPLAY_GPIO pin */
static struct hrtimer gTimerDisableDisp;


struct __attribute__ ((__packed__)) lvds_can_etat_msg
{
    unsigned char  ChnId;
    unsigned char  OpCode;
    unsigned char  message[CUSTOMER_DIAG_DGT_DEFECT_EVENT_PAYLOAD];
}; /* 10 bytes according to Message Catalog:Customer Diag DGT Defect Event 0x06*/


static struct miscdevice lvds_display_driver_device = {
        .minor = MISC_DYNAMIC_MINOR,
        .name = DEV_NAME,
        .fops = &DRV_fops,
};

static const struct of_device_id lvds_of_match[] = {
        { .compatible = "conti,lvds_display_driver", },
        { /* end of list */ },
};

MODULE_DEVICE_TABLE(of, lvds_of_match);

static struct platform_driver lvds_of_driver = {
    .driver     = {
            .name = DEV_NAME,
            .owner = THIS_MODULE,
            .of_match_table = lvds_of_match,
    },

    .probe      = DRV_probe,
    .remove     = DRV_remove,
 };


/**
 * @brief   Function called at touch screen installation.
 * @param   none
 * @return  0 on success, -1 in case of failure
 */
static int __init DRV_init( void )
{
    int ret = 0;
    ret = platform_driver_register(&lvds_of_driver);
    if( 0 == ret )
    {
        printk( "LVDS: Installing Continental Display Driver\n" );
    }
    else
    {
        printk( "LVDS: Can't register platform driver, ret = %d\n",ret );
    }
    return ret;
}

static int DRV_probe(struct platform_device *pdev)
{
    int iRet = 0;

    printk( "LVDS: Probe function called\n" );

    /* Disable touch simulation mode */
    atomic_set(&gSuppressTouchRealEvents, false );

    LVDS_TRACE_Install();

    /*init workqueue for stopping lflt supervision thread */
    InitLfltWQ();

    DRV_InitStructures();

    DRV_AllocReqMemory();

    /* init io mutices */
    DRV_InitMutices();

    if (-1 == SMH_InitTimers())
    {
        printk( "LVDS: Failed to init timers \n" );
        iRet = -1;
        goto DRV_init_error;
    }

    iRet = lvds_get_of_property(pdev);
    if( 0 != iRet )
    {
        printk(KERN_ERR "LVDS: failed to all read dtb propertys, default values will be used\n");
    }

    /* Chef if all coding parameters are in range */
    DRV_ValidateCodingParams();

    /* init gpio first*/
    init_lvds_gpios(lvds_bws);

    /* initialize the default data that has to be sent to the display */
    DRV_InitMsgData();

    /* low level uart driver init */
    mx6_uart_get_drv_mode = lvds_speed;
    /* low level driver will use this global to configure its baud rate */

    iRet = lvds_mx6_uart4_init();

    if( 0 != iRet )
    {
        printk( "LVDS: Failed to initialize low level driver %i \n",iRet );
        iRet = -1;
        goto DRV_init_error;
    }
    /* initialize Segmented Message Handler */
    SMH_Init();
    /* init messasge scheduler */
    lvds_msgsch_init();

    lvds_gateway_init(NULL);

    misc_register(&lvds_display_driver_device);

    DRV_init_error:

    if (iRet < 0) /* some error happened */
    {
        misc_deregister(&lvds_display_driver_device);

        /* deinit message scheduler */
        lvds_msgsch_cleanup();

        /* deinit uart low level driver */
        lvds_mx6_uart4_deinit();

        SMH_StopTimers();
        DRV_FreeMutices();
        DRV_FreeReqMemory();
    }

    return  iRet;
}


/**
 * @brief   Function called at touch screen module removing.
 * @param   none
 * @return  none
 */
static void __exit DRV_exit(void )
{
    misc_deregister(&lvds_display_driver_device);
    lvds_gateway_destroy();

    /* deinit message scheduler */
    lvds_msgsch_cleanup();

    /* deinit uart low level driver */
    lvds_mx6_uart4_deinit();



    SMH_StopTimers();

    DRV_FreeMutices();

    DRV_FreeReqMemory();

    /*destroy workqueue for stopping lflt supervision thread */
    DestroyLfltWQ();

    LVDS_TRACE_Remove();

    printk( "\nLVDSDRV: Removing \'%s\' module\n", DEV_NAME );
    return;
}

static int DRV_open(struct inode * inode_filez, struct file * filez)
{
    /* this does nothing since no preparation is required */
    printk("lvds_toucscreen open called\n");
    return 0;
}

static int DRV_remove(struct platform_device *pdev)
{
    /* cleanup is made in module exit function */
    printk("lvds_toucscreen remove called\n");
    return 0;
}
/**
 * @brief   Function for module installation.
 * @param   DRV_init   function to call on module installation
 * @return
 */
module_init( DRV_init );

/**
 * @brief   Function for removing module.
 * @param   DRV_exit  function to call on removing module
 * @return
 */
module_exit( DRV_exit );




/**
 * @brief   Member read of the driver data structure.
 * @param   file   type file structure
 * @param   buf    from which the user space function will read
 * @param   len    a counter with the number of bytes to transfer
 * @param   pos    the position of where to start reading the file
 * @return  0
 */
static ssize_t DRV_read( struct file *file, char *buf, size_t len, loff_t *pos )
{
    return  0;
}


/**
 * @brief   Member write of the driver data structure.
 * @param   file   type file structure
 * @param   buf    buffer in which the user space function will write
 * @param   len    a counter with the number of bytes to transfer
 * @param   pos    the position of where to start writing in the file
 * @return         the number of bytes written, or a negative error code in case of failure
 */
static ssize_t DRV_write( struct file *file, const char *buf, size_t len, loff_t *pos )
{
    int retVal = -EMSGSIZE;
    if ((0 < len) && (LVDS_WRITE_MAX_BUFF_SIZE >= len))
    {
        static char kbuff[LVDS_WRITE_MAX_BUFF_SIZE + 1U];
        int nCopyResult = 0;
        memset(kbuff, 0, sizeof(kbuff));
        nCopyResult = copy_from_user(kbuff, buf, len);
        if (0 == nCopyResult)
        {
            const char* pBuf = kbuff;
            unsigned int uCmdId = 0;
            unsigned int uLen = len - 1;
            uCmdId = getCommandId(pBuf);
            /* increment the buffer start position so it points to the beginning of the payload*/
            ++pBuf;

            if((CMD_SIM_DYNAMIC_TOUCH <= uCmdId) && (CMD_SIM_RAW_MULTI_TOUCH >= uCmdId))
            {
                TTouchEventData evtData = {0};
                evtData.uCommandId = uCmdId;

                retVal = touchSimGetInputData(pBuf, uLen, &evtData);
                if (0 == retVal)
                {
                    retVal = touchSimStateMachine(&evtData);
                }
                if (retVal < 0)
                {
                    touchSimShowErrorMessage(retVal);
                }
                else
                {
                    retVal = len;
                }
            }
            else
            {
                retVal = -EINVAL;
            }

        }
        else
        {
            retVal = -ENOSPC;
        }
    }
    return retVal;
}


/**
 * @brief   Member poll of the driver data structure.
 * @param   file   type file structure
 * @param   wait   poll table struct
 * @return  0
 */
static unsigned int DRV_poll( struct file *file, struct poll_table_struct *wait )
{
    return  0;
}


/**
 * @brief   Function which is used to initialize driver data structures.
 * @param   none
 * @return  none
 */
static void DRV_InitStructures(void)
{
    memset(&lvdsMessageTable,0,sizeof( lvdsMessageTable));
    memset(&lvds_calib,0,sizeof(lvds_calib));
    atomic_set(&lvdsMessageTable.ePower,DEGRADED_NONE );
}

/**
 * @brief   Set the default data to be sent to the display.
 * @param   none
 * @return  none
 */
static void DRV_InitMsgData(void)
{
    /* default backlight from DGT specs 0x52*/
    lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE1_RHEOSTATAGE]    = DEFAULT_RHEOSTATAGE_S1;
    lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE6_RHEOSTATAGE]  = DEFAULT_RHEOSTATAGE_S2;
    /* default dgt_enable 1*/
    if(PWDN_ACTIVE == pwdnStatus)
    {
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE2_MODE]   = DEFAULT_DISPLAY_OFF_S1;
        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] = DEFAULT_DISPLAY_OFF_S2;
    }
    else
    {
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE2_MODE]   = DEFAULT_DISPLAY_ON_S1;
        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] = DEFAULT_DISPLAY_ON_S2;
    }
    /* set bChanged to be first taken*/
    lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;
    lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = true;

    /* assume PHASE_VIE is not COM_OFF until explicitly received */
    atomic_set(& bIsCOMOFF, false );

    /* to be moved */
    atomic_set(& gDispTimeoutsCntRECV, 0);
    atomic_set(& gDispVlowCnt, 0);
    atomic_set(& gIsDriverAlive, true );
    atomic_set(& gDisplayPowerOFF, false);
    atomic_set(& gDriverLcsState, LC_MAIN_NORMAL_FUNCTIONAL );
}


/**
 * @brief   Function which is used to initialize driver sync mechanisms.
 * @param   none
 * @return  none
 */
static void DRV_InitMutices(void)
{
    mutex_init( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);
    mutex_init( & lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);
    mutex_init( & lvdsMessageTable.lvdsmsg_diag_request.mutex);
    mutex_init( & lvdsMessageTable.lvdsmsg_etat_dsgn.mutex);
    mutex_init( & lvdsMessageTable.lvdsmsg_evt_default.mutex);
    mutex_init( & mutexDiagSync);

    init_waitqueue_head( & lvdsMessageTable.lvdsmsg_diag_response.wq_recv );
    init_waitqueue_head( & lvdsMessageTable.lvdsmsg_etat_dsgn.wq_recv );
    init_waitqueue_head( & lvdsMessageTable.wq_net_stat);
    init_waitqueue_head( & lvdsMessageTable.lvdsmsg_prbs.wq_prbs);
}

/**
 * @brief   Function which is used to uninitialize driver sync mechanisms.
 * @param   none
 * @return  none
 */
static void DRV_FreeMutices(void)
{
    mutex_destroy(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);
    mutex_destroy(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);
    mutex_destroy(& lvdsMessageTable.lvdsmsg_diag_request.mutex);
    mutex_destroy(& lvdsMessageTable.lvdsmsg_etat_dsgn.mutex);
    mutex_destroy(& lvdsMessageTable.lvdsmsg_evt_default.mutex);
    mutex_destroy(& mutexDiagSync);
}


/**
 * @brief   Function which is used to initialize driver timer mechanisms.
 * @param   none
 * @return  0 on SUCESS, -1 on ERROR
 */
static int SMH_InitTimers(void)
{
    int iRet = 0;

    lvdsMessageTable.n_cr_lvds_timer          =  Timer_create( TimerType_SimpleTimer );
    lvdsMessageTable.time_out_p2_lvds_timer   =  Timer_create( TimerType_SimpleTimer );

    lvdsMessageTable.n_cs_lvds_timer          =  Timer_create( TimerType_SimpleTimer );

    hrtimer_init( &gTimerDisableDisp, CLOCK_MONOTONIC, HRTIMER_MODE_REL);
    gTimerDisableDisp.function =  &disable_disp_timer_expired;

    if((lvdsMessageTable.n_cr_lvds_timer < 0) || ( lvdsMessageTable.time_out_p2_lvds_timer < 0) || (lvdsMessageTable.n_cs_lvds_timer < 0))
    {
        iRet = -1;
    }
    else
    {
        iRet = 0;
    }

    return iRet;
}

/**
 * @brief   Function which is used to uninitialize driver timer mechanisms.
 * @param   none
 * @return  none
 */
static void SMH_StopTimers(void)
{
    if ( lvdsMessageTable.n_cr_lvds_timer >= 0 )
    {
        Timer_stop( lvdsMessageTable.n_cr_lvds_timer );
    }
    if ( lvdsMessageTable.time_out_p2_lvds_timer >= 0 )
    {
        Timer_stop( lvdsMessageTable.time_out_p2_lvds_timer );
    }
    if ( lvdsMessageTable.n_cs_lvds_timer >=0  )
    {
        Timer_stop(  lvdsMessageTable.n_cs_lvds_timer );
    }
}


/**
 * @brief    Function which is used to alloc driver memory.
 * @param    none
 * @return   none
 */
static void DRV_AllocReqMemory(void)
{
    static unsigned char cde_dgt_data[LVDS_MSG_CDE_DGT_MAX]={0};
    static unsigned char cmde_dgt_data[LVDS_MSG_CMDE_DGT_MAX]={0};

    static unsigned char lvdsmsg_diag_request_data[LVDS_MSG_DIAG_SEND_MAX]={0};
    static unsigned char lvdsmsg_etat_dsgn_data[LVDS_MSG_ETAT_DSGN_MAX]={0};
    static unsigned char lvdsmsg_evt_default[LVDS_MSG_EVT_DEFAULT_MAX]={0};
    static unsigned char lvdsmsg_diag_response_data[LVDS_MSG_DIAG_RECEIVE_MAX]={0};

    /* cde_dgt alloc*/
    lvdsMessageTable.lvdsmsg_cde_dgt.uiLength = LVDS_MSG_CDE_DGT_MAX;
    lvdsMessageTable.lvdsmsg_cde_dgt.data = cde_dgt_data;

    /*cmde_dgt alloc*/
    lvdsMessageTable.lvdsmsg_cmde_dgt.uiLength = LVDS_MSG_CMDE_DGT_MAX;
    lvdsMessageTable.lvdsmsg_cmde_dgt.data = cmde_dgt_data;

    /* diag_req alloc*/
    lvdsMessageTable.lvdsmsg_diag_request.uiLength = 0;
    lvdsMessageTable.lvdsmsg_diag_request.data     = lvdsmsg_diag_request_data;


    /* lvdsmsg_etat_dsgn*/
    lvdsMessageTable.lvdsmsg_etat_dsgn.uiLength = LVDS_MSG_ETAT_DSGN_MAX;
    lvdsMessageTable.lvdsmsg_etat_dsgn.data     = lvdsmsg_etat_dsgn_data;

    /* lvdsmsg_evt_default*/
    lvdsMessageTable.lvdsmsg_evt_default.uiLength = LVDS_MSG_EVT_DEFAULT_MAX;
    lvdsMessageTable.lvdsmsg_evt_default.data = lvdsmsg_evt_default;

    /* diag response*/
    lvdsMessageTable.lvdsmsg_diag_response.uiLength = 0;
    lvdsMessageTable.lvdsmsg_diag_response.data     = lvdsmsg_diag_response_data;
}

/**
 * @brief    Function which is used to free driver memory.
 * @param    none
 * @return   none
 */
static void DRV_FreeReqMemory(void)
{
    if ( lvdsMessageTable.lvdsmsg_cde_dgt.data)
    {
        lvdsMessageTable.lvdsmsg_cde_dgt.data = NULL;
    }

    if ( lvdsMessageTable.lvdsmsg_cmde_dgt.data)
    {
        lvdsMessageTable.lvdsmsg_cmde_dgt.data = NULL;
    }

    if ( lvdsMessageTable.lvdsmsg_diag_request.data)
    {
        lvdsMessageTable.lvdsmsg_diag_request.data = NULL;
    }

    if ( lvdsMessageTable.lvdsmsg_etat_dsgn.data)
    {
        lvdsMessageTable.lvdsmsg_etat_dsgn.data =  NULL;
    }

    if ( lvdsMessageTable.lvdsmsg_evt_default.data)
    {
        lvdsMessageTable.lvdsmsg_evt_default.data = NULL;
    }

    if ( lvdsMessageTable.lvdsmsg_diag_response.data  )
    {
        lvdsMessageTable.lvdsmsg_diag_response.data = NULL;
    }
}

/**
 * @brief      Function which is used to get the driver version info.
 * @param[in]  pTraceFilter   log filter
 * @return     0 in case of success, error code otherwise
 */
static int ioctlGetDriverVersion(unsigned int* pDRV_INFO)
{
    DISPLAY_DRV_VERS ver;
    int retVal = 0;

    if (NULL == pDRV_INFO)
    {
        retVal = -EINVAL;
    }
    else
    {
        ver.ProductID           = DRIVER_VER_PRODUCT;
        ver.MajorVersionNumber  = DRIVER_VER_MAJOR_VER;
        ver.MinorVersionNumber  = DRIVER_VER_MINOR_VER;
        ver.SizeOfStructure     = sizeof(DISPLAY_DRV_VERS);

        if( copy_to_user((void*)pDRV_INFO, (void*)&ver, ver.SizeOfStructure ))
        {
            retVal = -EFAULT;
        }
    }

    return retVal;
}


/**
 * @brief      Function which is used to get display Bitrate and Bus-Width Select.
 * @param      iDisplayType - UART3_SOP1 or UART3_SOP2, iLvdsBws - 0 or 1
 * @return     0 on success, -1 otherwise
 */

static void DRV_ValidateCodingParams()
{

    if (CONTINENTAL_DG4TP_COMPATIBLE == lvds_speed)
    {
        LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),((unsigned int*)LOG_ID_GET_DISPLAY_TYPE_TEXT_8),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_8)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
    }
    else
    {
        if (CONTINENTAL_DG7TP_COMPATIBLE == lvds_speed)
        {
            LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),((unsigned int*)LOG_ID_GET_DISPLAY_TYPE_TEXT_9),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_9)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }
        else
        {
            LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_WARNING(LOG_ID_GET_DISPLAY_TYPE),((unsigned int*)LOG_ID_GET_DISPLAY_TYPE_TEXT_6),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_6)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            lvds_speed = UART3_SOP2;
        }
    }

    if ( BWS_LOW == lvds_bws)
    {
        LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),((unsigned int*)LOG_ID_GET_DISPLAY_TYPE_TEXT_10),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_10)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
    }
    else
    {
        if (BWS_HIGH == lvds_bws)
        {
            LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),((unsigned int*)LOG_ID_GET_DISPLAY_TYPE_TEXT_11),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_11)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        }
        else
        {
            if (BWS_HIBW == lvds_bws)
            {
                LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),((unsigned int*)LOG_ID_GET_DISPLAY_TYPE_TEXT_111),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_111)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            }
            else
            {
                LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_WARNING(LOG_ID_GET_DISPLAY_TYPE),((unsigned int*)LOG_ID_GET_DISPLAY_TYPE_TEXT_12),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_12)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
                lvds_bws = BWS_HIGH;
            }
        }
    }

    if ( ( lvds_power != INTERNAL_POWER_SUPPLY ) && ( lvds_power != EXTERNAL_POWER_SUPPLY ))
    {
            LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),( makeLog16_12_4(LOG_ID_GET_DISPLAY_TYPE_TEXT_26,lvds_power) ),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_26)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
            lvds_power = INTERNAL_POWER_SUPPLY;
    }
    LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),( makeLog16_12_4(LOG_ID_GET_DISPLAY_TYPE_TEXT_27,lvds_power) ),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_27)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );

    if (validateEMI_Params(&lvds_calib))
    {
        LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),( makeLog16_12_4(LOG_ID_GET_DISPLAY_TYPE_TEXT_14,lvds_calib.Preemphasis) ),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_14)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
        LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),( makeLog16_12_4(LOG_ID_GET_DISPLAY_TYPE_TEXT_20,lvds_calib.Spread_Spectrum) ),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_20)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
        LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),( makeLog16_12_4(LOG_ID_GET_DISPLAY_TYPE_TEXT_23,lvds_calib.Spread_Spectrum_Deserializer) ),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_23)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
        LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),( makeLog16_12_4(LOG_ID_GET_DISPLAY_TYPE_TEXT_17,lvds_calib.Cable_Equalizer) ),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_23)), LOG_SIZEOF_ASCII(12) | LOG_SIZEOF_BIGENDIAN(12) );
    }
    else
    {
        LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),((unsigned int*)LOG_ID_GET_DISPLAY_TYPE_TEXT_16),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_22)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),((unsigned int*)LOG_ID_GET_DISPLAY_TYPE_TEXT_22),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_16)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),((unsigned int*)LOG_ID_GET_DISPLAY_TYPE_TEXT_25),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_25)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        LVDS_TRACE(LOG_ID_GET_DISPLAY_TYPE, LOG_DEBUG(LOG_ID_GET_DISPLAY_TYPE),((unsigned int*)LOG_ID_GET_DISPLAY_TYPE_TEXT_19),LOG_MAX(sizeof(LOG_ID_GET_DISPLAY_TYPE_TEXT_25)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
        lvds_calib.Preemphasis                     = 0;
        lvds_calib.Spread_Spectrum                 = 0;
        lvds_calib.Spread_Spectrum_Deserializer    = 0;
        lvds_calib.Cable_Equalizer                 = 0;
        lvds_calib.DataValid                       = 0;
    }

}


/*
 *** begin of cde_dgt/cmde_dgt

 */

/* B1 */


/**
 * @brief      Function which is used to set screen backlight.
 * @param[in]  ucValue   backlight value
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetScreenBacklight(unsigned char ucValue)       /* RHEOSTATAGE */
{
    if (ucValue > LVDS_FIO_SET_SCREEN_BACKLIGHT_MAX ) /* param validity check */
    {
        return -EINVAL;
    }
    else /* set backlight */
    {
        /* update cde_dgt */
        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE1_RHEOSTATAGE] = ucValue; /* backlight is stored on the first byte of the message */
        lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        /* update cmde_dgt */
        mutex_lock( &lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE6_RHEOSTATAGE] = ucValue;
        lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

    }

    return 0;
}

/* B2 */


/**
 * @brief      Function which is used to set screen luminosity.
 * @param[in]  ucLum   luminosity value
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetLuminosity(unsigned char ucLum)
{
    if (ucLum > LVDS_FIO_SET_LUMINOSITY_MAX)
    {
        return -EINVAL;
    }
    else /* set luminosity */
    {

        /* update cde_dgt */
        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE2_MODE] &= ~CDE_LUMINOSITE_MASK;
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE2_MODE] |= ucLum; /* byte 2.0 to 2.3 */
        lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        /* update cmde_dgt */
        mutex_lock( & lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE7] &= ~CMDE_LUMINOSITE_MASK;
        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE7] |= ucLum; /* byte 7.0 to 7.3 */
        lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

    }
    return 0;
}


/**
 * @brief      Function which is used to set DGT state.
 * @param[in]  bDgtState   state
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetDGTEnable(bool bDgtState) /* DGT_ENABLE */
{
    if (bDgtState > true)
    {
        return -EINVAL;
    }
    else /* SET DGT STATE */
    {
        unsigned char ucDgtState = ((unsigned char)bDgtState << 4) & CDE_DGT_ENABLE_MASK; /* bit 2.4 */
        /* update cde_dgt */
        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE2_MODE] &= ~CDE_DGT_ENABLE_MASK;
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE2_MODE] |= ucDgtState;
        lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        /* update cmde_dgt */
        ucDgtState = ((unsigned char)bDgtState << 2) & CMDE_DGT_ENABLE_MASK; /* bit 8.2 */

        mutex_lock( & lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] &= ~CMDE_DGT_ENABLE_MASK;
        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] |= ucDgtState;
        lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

    }
    return 0;
}


/**
 * @brief      Function which is used to set MUX Supervision state.
 * @param[in]  bDiagMux   state
 * @return     0 in case of success, error code otherwise
 */
static int ioctlDiagEnableMUXSupervision(bool bDiagMux)
{
    if (bDiagMux > true)
    {
        return -EINVAL;
    }
    else /* SET DGT STATE */
    {
        /* cde */
        unsigned char ucDiagMux = ((unsigned char)bDiagMux << 5) & CDE_DIAG_MUX_MASK;  /* bit 5 */

        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE2_MODE] &= ~CDE_DIAG_MUX_MASK;
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE2_MODE] |= ucDiagMux;
        lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);
        /* not supported by cmde */

        UpdateCountersAtMuxChange(ucDiagMux);

    }
    return 0;
}


/**
 * @brief      Function which is used to set dark mode.
 * @param[in]  eState   eSCREEN_MODE
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetDarkMode(eSCREEN_MODE eState)    /* DMD_DARK */
{
    if (eState >= SCREEN_INVALID)
    {
        return -EINVAL;
    }
    else /* set screen state */
    {

        unsigned char ucState = ((unsigned char)eState << 6) & CDE_DMD_DARK_MASK; /* bits 2.6 & 2.7 of divers */

        /* cde */
        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE2_MODE] &= ~CDE_DMD_DARK_MASK;
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE2_MODE] |= ucState;
        lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;
        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        /* cmde */
        ucState = ((unsigned char)eState << 3) & CMDE_DMD_DARK_MASK; /* bits 8.3 & 8.4 */
        mutex_lock( & lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);
        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] &= ~CMDE_DMD_DARK_MASK;
        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] |= ucState;
        lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = true;
        mutex_unlock(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

    }

    return 0;
}

/* B3 */


/**
 * @brief      Function which is used to set INTERD state.
 * @param[in]  bActivate   state
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetInterdMemoDef(bool bActivate)
{
    if (bActivate > true)
    {
        return -EINVAL;
    }
    else /* SET INTERD STATE */
    {

        /* cde */
        unsigned char ucActivate = ((unsigned char)bActivate << 1) & CDE_INTERD_MEMO_DEF_MASK ; /* bit 3.1  */

        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE3_DIAG] &= ~CDE_INTERD_MEMO_DEF_MASK;
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE3_DIAG] |= ucActivate;
        lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        /* cmde */
        ucActivate = ((unsigned char)bActivate << 6) & CMDE_INTERD_MEMO_DEF_MASK ;
        mutex_lock( & lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] &= ~CMDE_INTERD_MEMO_DEF_MASK; /* bit 8.6 */
        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] |= ucActivate;
        lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

    }
    return 0;
}


/**
 * @brief      Function which is used to set CLEAN state.
 * @param[in]  bClean   state
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetDefaultClean(bool bClean)
{

    if (bClean > true)
    {
        return -EINVAL;
    }
    else /* SET CLEAN STATE */
    {
        /* bit 3.2  */

        /* cde */
        unsigned char ucClean = ((unsigned char)bClean << 2 ) & CDE_DEM_EFAC_DEF_MASK;

        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE3_DIAG] &= ~CDE_DEM_EFAC_DEF_MASK;
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE3_DIAG] |= ucClean;
        lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        /* cmde */
        ucClean = ((unsigned char)bClean << 5 ) & CMDE_DEM_EFAC_DEF_MASK;       /* bit  8.5 */

        mutex_lock( & lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] &= ~CMDE_DEM_EFAC_DEF_MASK;
        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] |= ucClean;
        lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

    }

    return 0;
}


/**
 * @brief      Function which is used to set Securisation ETAT principal.
 * @param[in]  clearingRequest   request
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetSecurisationEtatPrincipal(unsigned char clearingRequest)
{
    if (clearingRequest > LVDS_FIO_SECU_ETAT_SEV_MAX)
    {
        return -EINVAL;
    }
    else
    {
        /* cde */
        unsigned char local_clearingRequest = (unsigned char )((clearingRequest<<3) & CDE_SECU_ETAT_SEV_MASK);
        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE3_DIAG] &= ~CDE_SECU_ETAT_SEV_MASK;
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE3_DIAG] |= local_clearingRequest;
        lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        /* cmde 7.4 & 7.7 */
        local_clearingRequest = (unsigned char )((clearingRequest<<4) & CMDE_SECU_ETAT_SEV_MASK);
        mutex_lock( & lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE7] &= ~CMDE_SECU_ETAT_SEV_MASK;
        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE7] |= local_clearingRequest;
        lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

    }

    return 0;
}


/**
 * @brief      Function which is used to set HAPTICS profile.
 * @param[in]  ucHapticsProfile   profile
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetHapticsProfile(unsigned char ucHapticsProfile)
{
    unsigned char ProfileArray[LVDS_CAPACITIVE_HAPTICS_PROFILES_NO];
    memset(&ProfileArray, LVDS_HAPTICS_INVALIDE_PROFILE_VALUE, sizeof(ProfileArray));

    if (ucHapticsProfile > LVDS_FIO_SET_HAPTICS_PROFILE_MAX)
    {
        return -EINVAL;
    }
    else
    {
        /* cde */
        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE4_RETOUR_HAPTIQUE] = ucHapticsProfile;
        lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        ProfileArray[0] = ucHapticsProfile;

        /* cmde */
        mutex_lock( & lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

        memcpy(lvdsMessageTable.lvdsmsg_cmde_dgt.data,ProfileArray,sizeof(ProfileArray));
        lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);
    }
    return 0;
}


/**
 * @brief      Function which is used to set HAPTICS level.
 * @param[in]  ucHapticsLevel   level
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetHapticsLevel(unsigned char ucHapticsLevel)
{
    if (ucHapticsLevel > LVDS_FIO_SET_HAPTICS_LEVEL_MAX)
    {
        return -EINVAL;
    }
    else
    {
        /* cde */
        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE5_NIVEAU_HAPTIQUE] &= ~CDE_NIVEAU_HAPTIQUE;
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE5_NIVEAU_HAPTIQUE] |= ucHapticsLevel;
        lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        /* cmde */
        mutex_lock( & lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);
        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] &= ~CMDE_NIVEAU_HAPTIQUE;
        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] |= ucHapticsLevel; /* 8.0 & 8.1 */
        lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);


    }

    return 0;

}


/**
 * @brief      Function which is used to set Lifecycle phase.
 * @param[in]  eLcPhaseByte   phase
 * @return     0 in case of success, error code otherwise
 */
int ioctlSetLifecyclePhase(eLIFECYCLE_PHASE eLcPhaseByte)
{
    if (eLcPhaseByte == LC_INVALID)
    {
        return -EINVAL;
    }
    else /* set LC Phase */
    {
        (eLcPhaseByte == LC_MAIN_GO_TO_SLEEP) ? (pwdnStatus = PWDN_ACTIVE) : (pwdnStatus = PWDN_INACTIVE);
        
        /* CDE */
        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE6_CDE_PV_LVDS]  = (unsigned char)eLcPhaseByte;
        lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        /* CMDE */

        mutex_lock( & lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE9_CDE_PV_LVDS]  = (unsigned char)eLcPhaseByte;
        lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);
    }

    return 0;

}


/**
 * @brief      Function which is used to get Lifecycle phase.
 * @param[in]  pointer to userspace address
 * @return     0 in case of success, error code otherwise
 */
static int ioctlGetLifecyclePhase(const int *iUserAddress)
{
    int retVal = 0;
    int lcState = LC_INVALID;

    if  (NULL == iUserAddress)
    {
        retVal = -EINVAL;
    }

    else /* get LC Phase */
    {
        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        lcState = lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE6_CDE_PV_LVDS];

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        if( 0 != put_user( lcState, iUserAddress ))
        {
            retVal = -EFAULT;
        }
    }

    return retVal;
}



/**
 * @brief      Function which is used to set INFOCOM state.
 * @param[in]  bActivate   state
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetInfoCom(bool bActivate)
{
    if (bActivate > true)
    {
        return -EINVAL;
    }
    else /* SET INFOCOM STATE */
    {
        unsigned char ucActivate = ((unsigned char)bActivate);

        mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE7_INFO_COM_OFF_LVDS] &= ~CDE_INFO_COM_OFF_MASK;
        lvdsMessageTable.lvdsmsg_cde_dgt.data[CDE_DGT_BYTE7_INFO_COM_OFF_LVDS] |= ucActivate;
        lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);
        atomic_set(& bIsCOMOFF, bActivate );
        atomic_set(& gDispTimeoutsCntRECV, 0);

        /* cmde */
        mutex_lock( & lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

        ucActivate = (bActivate << 7) &  CMDE_INFO_COM_OFF_MASK; /* 8.7 */

        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] &= ~CMDE_INFO_COM_OFF_MASK;
        lvdsMessageTable.lvdsmsg_cmde_dgt.data[CMDE_DGT_BYTE8_MODE] |= ucActivate;
        lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = true;

        mutex_unlock(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);
    }
    return 0;
}

/*
 *** end of cde_dgt/cmde_dgt

 */

/*
 *** begin of etat_dsgn

 */

/* get address of a byte*/

/**
 * @brief       Function which is used to get ETAT_DSGN PUSH.
 * @param[out]  ulUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetEtatDsgnPush(const char* ulUserAddress)
{
    unsigned char ucVal;

    if  (NULL == ulUserAddress)
    {
        return -EINVAL;
    }

    if ( lvdsMessageTable.lvdsmsg_etat_dsgn.bValid == false) /* copy to user only if the message is valid */
    {
        return -ESPIPE;
    }

    mutex_lock( & lvdsMessageTable.lvdsmsg_etat_dsgn.mutex);

    ucVal =  lvdsMessageTable.lvdsmsg_etat_dsgn.data[ETAT_DSGN_BYTE1_ETAT_PUSH_DGT];

    mutex_unlock(& lvdsMessageTable.lvdsmsg_etat_dsgn.mutex);

    if( 0 != put_user(ucVal, ulUserAddress))    /* copy first byte */
    {
        return -EFAULT;
    }

    return 0;
}

/**
 * @brief       Function which is used to get ETAT_DSGN default InfoTactile.
 * @param[out]  ulUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetEtatDsgnDefaultInfoTactile(const char* ulUserAddress)
{
    unsigned char ucVal;

    if  (NULL == ulUserAddress)
    {
        return -EINVAL;
    }

    if ( lvdsMessageTable.lvdsmsg_etat_dsgn.bValid == false) /* copy to user only if the message is valid */
    {
        return -ESPIPE;
    }

    mutex_lock( & lvdsMessageTable.lvdsmsg_etat_dsgn.mutex);

    ucVal =   (unsigned char)(lvdsMessageTable.lvdsmsg_etat_dsgn.data[ETAT_DSGN_BYTE2_DEFECT] & DEF_INF_TACTILE) ; /* get bits  2.0->2.3 of second byte */

    mutex_unlock(& lvdsMessageTable.lvdsmsg_etat_dsgn.mutex);

    if( 0 != put_user(ucVal,ulUserAddress))
    {
        return -EFAULT;
    }

    return 0;
}


/**
 * @brief       Function which is used to get ETAT_DSGN default TimingVideo.
 * @param[out]  ulUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetEtatDsgnDefaultTimingVideo(const char* ulUserAddress)
{
    unsigned char ucVal;

    if  (NULL  == ulUserAddress)
    {
        return -EINVAL;
    }

    if ( lvdsMessageTable.lvdsmsg_etat_dsgn.bValid == false) /* copy to user only if the message is valid */
    {
        return -ESPIPE;
    }

    mutex_lock( & lvdsMessageTable.lvdsmsg_etat_dsgn.mutex);

    ucVal =  (unsigned char) ((lvdsMessageTable.lvdsmsg_etat_dsgn.data[ETAT_DSGN_BYTE2_DEFECT] & DEF_TIM_VIDEO_MASK) >> 4)  ; /* get bits 2.4->2.7 of second byte */

    mutex_unlock(& lvdsMessageTable.lvdsmsg_etat_dsgn.mutex);

    if( 0 != put_user(ucVal,ulUserAddress))
    {
        return -EFAULT;
    }

    return 0;

}

/* wrappers around etat dsgn*/


/**
 * @brief       Function which is used to notify defect on video and touch.
 * @param[out]  iCurrentState   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlNotifyDefectOnVideoAndTouch(const unsigned int* iCurrentState) /* DOORS ID: 5464 */
{
    int iRet = 0;
    int iLastState;
    static int iFirstTimeCheck = 0;

    if  (NULL  == iCurrentState)
    {
        return -EINVAL;
    }

    iLastState = atomic_read(& lvdsMessageTable.lvdsmsg_etat_dsgn.iState);

    // create workqueue only if there is no error reported by the display
    // thus this ioctl will be blocked only when waiting for an error to occur
    switch (iFirstTimeCheck)
    {
        /* start-up check */
        case 0:
        {
            iFirstTimeCheck = 1;
            if (iLastState == DEFECT_ON_VIDEO_OR_TOUCH) break;
            /* fallthrough if no error reported at start-up */
        }
        case 1: 
        {
            iRet = wait_event_interruptible(  lvdsMessageTable.lvdsmsg_etat_dsgn.wq_recv,     (atomic_read(& lvdsMessageTable.lvdsmsg_etat_dsgn.iState)  != iLastState) );        
        }
    }

    if( 0 == iRet)
    {
        if( 0 != put_user(atomic_read(& lvdsMessageTable.lvdsmsg_etat_dsgn.iState),iCurrentState))
        {
            iRet = -EFAULT;
        }
    }

    return iRet; /* implicit -ERESTARTSYS */
}


/**
 * @brief       Function which is used to get defect of DGT.
 *              This is a non blocking call for ioctlNotifyDefectOnVideoAndTouch.
 * @param[out]  iResult   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetDefectOfDgt(const unsigned int* iResult) /* this is a non blocking call for ioctlNotifyDefectOnVideoAndTouch */
{
    unsigned char ucVal;

    if  (NULL == iResult)
    {
        return -EINVAL;
    }

    mutex_lock( & lvdsMessageTable.lvdsmsg_etat_dsgn.mutex);

    ucVal = lvdsMessageTable.lvdsmsg_etat_dsgn.bValid;

    mutex_unlock(& lvdsMessageTable.lvdsmsg_etat_dsgn.mutex);

    if (  false == ucVal ) /* copy to user only if the message is valid */
    {
        if( 0 != put_user(0,iResult)) /*ReqID 5486: The initial value of DEFAUT_IMAGE_DGT is false */
        {                             /* the complete [VIDEO][TOUCH] sequence will be 0b00 */
            return -EFAULT;
        }
    }
    else
    {
        if( 0 != put_user(atomic_read(&lvdsMessageTable.lvdsmsg_etat_dsgn.iState) ,iResult))
        {
            return -ESPIPE;
        }
    }

    return 0 ;
}

/*
 *** end of etat_dsgn

 */

/**
 * @brief       Function which is used to get EVT_DEFAUT event type.
 * @param[out]  ulUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlEvtDefGetEventType(const unsigned int* ulUserAddress)
{
    unsigned char ucTYPE_EVT = 0;
    if  (NULL  == ulUserAddress)
    {
        return -EINVAL;
    }

    if ( lvdsMessageTable.lvdsmsg_evt_default.bValid == false) /* copy to user only if the message is valid */
    {
        return -ESPIPE;
    }

    mutex_lock( & lvdsMessageTable.lvdsmsg_evt_default.mutex);
    ucTYPE_EVT = lvdsMessageTable.lvdsmsg_evt_default.data[EVT_DEFAUT_DGT_BYTE1] & TYPE_EVT_MASK;
    mutex_unlock(& lvdsMessageTable.lvdsmsg_evt_default.mutex);

    if( 0 != put_user(ucTYPE_EVT,ulUserAddress))
    {
        return -EFAULT;
    }

    return 0;
}


/**
 * @brief       Function which is used to get EVT_DEFAUT BSI context matching.
 * @param[out]  ulUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlEvtDefGetBSIContextMatching(const unsigned int* ulUserAddress)
{
    unsigned char ucBSIContextMatching = 0;
    if  (NULL  == ulUserAddress)
    {
        return -EINVAL;
    }

    if ( lvdsMessageTable.lvdsmsg_evt_default.bValid == false) /* copy to user only if the message is valid */
    {
        return -ESPIPE;
    }

    mutex_lock( & lvdsMessageTable.lvdsmsg_evt_default.mutex);
    ucBSIContextMatching = (lvdsMessageTable.lvdsmsg_evt_default.data[EVT_DEFAUT_DGT_BYTE1] & PERT_CTX_BSI_MASK)>>1;
    mutex_unlock(& lvdsMessageTable.lvdsmsg_evt_default.mutex);

    if( 0 != put_user(ucBSIContextMatching,ulUserAddress))
    {
        return -EFAULT;
    }

    return 0;
}


/**
 * @brief       Function which is used to get EVT defect degraded mode number.
 * @param[out]  ulUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlEvtDefGetDegradedModeNumber(const unsigned int* ulUserAddress)
{
    unsigned char ucDegradedModeNumber = 0;
    if  (NULL  == ulUserAddress)
    {
        return -EINVAL;
    }

    if ( lvdsMessageTable.lvdsmsg_evt_default.bValid == false) /* copy to user only if the message is valid */
    {
        return -ESPIPE;
    }

    mutex_lock( & lvdsMessageTable.lvdsmsg_evt_default.mutex);
    ucDegradedModeNumber = (lvdsMessageTable.lvdsmsg_evt_default.data[EVT_DEFAUT_DGT_BYTE1] & DEGRADE_MASK)>>2;
    mutex_unlock(& lvdsMessageTable.lvdsmsg_evt_default.mutex);

    if( 0 != put_user(ucDegradedModeNumber,ulUserAddress))
    {
        return -EFAULT;
    }

    return 0;
}


/**
 * @brief       Function which is used to get EVT defect info.
 * @param[out]  ulUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlEvtDefGetInfoDefault(char* ulUserAddress)
{
    char pTempBuf[LVDS_FIO_GET_INFO_DEFAUT_MAX]={0};

    if  (NULL == ulUserAddress)
    {
        return -EINVAL;
    }

    if ( lvdsMessageTable.lvdsmsg_evt_default.bValid == false) /* copy to user only if the message is valid */
    {
        return -ESPIPE;
    }

    mutex_lock( & lvdsMessageTable.lvdsmsg_evt_default.mutex);

    memcpy( pTempBuf, &lvdsMessageTable.lvdsmsg_evt_default.data[EVT_DEFAUT_DGT_BYTE2], LVDS_FIO_GET_INFO_DEFAUT_MAX );

    mutex_unlock(& lvdsMessageTable.lvdsmsg_evt_default.mutex);


    if ( 0 != copy_to_user(  ulUserAddress,pTempBuf,LVDS_FIO_GET_INFO_DEFAUT_MAX   ) )  /* This function may sleep. moved outside mutex area */
    {
        return -EFAULT;
    }

    return 0;
}


/**
 * @brief      Function which is used to set baudrate.
 * @param[in]  uiBaudRate   baudrate
 * @return     -1
 */
static int ioctlSetBaudRate(unsigned int uiBaudRate)
{
    // TODO: uart driver changes are also necessary
    switch (uiBaudRate)
    {
    case 115200:
        mx6_uart_get_drv_mode = UART3_SOP1;
        break;

    case 500000:
        mx6_uart_get_drv_mode = UART3_SOP2;
        break;
    default:
        mx6_uart_get_drv_mode = UART3_SOP1;
        break;
    }
    return 0;
}


/**
 * @brief      Function which is used to handle power degradation.
 * @param[in]  ePd   ePOWER_DEGRADATION
 * @return     0 in case of success, error code otherwise
 */
static int ioctlHandlePowerDegradation(ePOWER_DEGRADATION ePd)
{
    if (  (ePd >= DEGRADED_LAST) || (ePd <= DEGRADED_FIRST)  )
    {
        return -EINVAL;
    }

    if (ePd != DEGRADED_NONE)
    {
        bVlowPresent = true;
    }

    if ( ( DEGRADED_NONE == ePd ) && ( true ==  bVlowPresent) )
    {
        /* reset serializer */
        lvds_ResetSerialLink(true);    /* do complete reset because serializer MAX9277 loses his settings at pwnd active */
        bVlowPresent = false;
    }

    /*   set serializer power down pin. set serializer in power donw state. serial link deactivated  */
    /*
    gpio_set_value(SERIALIZER_PWDN_PAD, pwdnstate);
    gpio_set_value(SERIALIZER_PWDN_PAD, 0);     in case of vlow
    gpio_set_value(SERIALIZER_PWDN_PAD, 1);     in case of vlow exit
    SERIALIZER_PWDN_PAD
    According to HW-SW interface the PWDN_LVDS1 is connected to GPIO 4.29

    GPIO is initialized low level part

     */

    if ( (ePd == DEGRADED_VHIGH)  || (ePd == DEGRADED_VLOW))
    {
        atomic_set(& lvdsMessageTable.ePower,ePd );
        msleep(5);                                    /*wait for current slot to finish*/
        gpio_set_value(g_lvds_pwdn, 0);
        gpio_set_value(g_lvds1_en_disp, 0);   /* if schedule table is disabled, so the display should be in both VLOW or VHIGH */
        if(INVALID_GPIO != g_lvds1_en_disp1b)
        {
            gpio_set_value(g_lvds1_en_disp1b, 0);
        }
    }
    else if (ePd == DEGRADED_NONE)
    {
        gpio_set_value(g_lvds_pwdn, 1);
        gpio_set_value(g_lvds1_en_disp, 1);

        if(INVALID_GPIO != g_lvds1_en_disp1b)
        {
            gpio_set_value(g_lvds1_en_disp1b, 1);
        }
        LVDS_NetworkDisconnect();                    /*will be reconnected automatically*/
        msleep(5);
        atomic_set(& lvdsMessageTable.ePower,ePd );
    }

    atomic_set(& gDispVlowCnt, 0);
    return 0;
}


/**
 * @brief       Function which is used to get network status.
 *              This one monitors strictly if the network is linked or not.
 * @param[out]  uiNewState   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetNetworkStatus(const unsigned int* uiNewState)
{
    if( NULL == uiNewState )
    {
        return -EINVAL;
    }
    if( 0 != put_user(  MH_GetNetworkLinkStatus(), uiNewState ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to determine if the first connection was established.
 *              This one monitors strictly if the network is linked or not.
 * @param[out]  uiNewState   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetNetworkFirstConStatus(const unsigned int* uiNewState)
{
    int retVal = 0;
    if( NULL == uiNewState )
    {
        retVal = -EINVAL;
    }
    if( 0 != put_user(  MH_GetNetworkFirstConStatus(), uiNewState ))
    {
        retVal = -EFAULT;
    }
    return retVal;
}


/**
 * @brief       Function which is used to determine if an electrical error occurs.
 *              This one monitors strictly if the network is linked or not.
 * @param[out]  uiNewState   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetNetworkLFLTStatus(const unsigned int* uiNewState)
{
    int retVal = 0;
    if( NULL == uiNewState )
    {
        retVal = -EINVAL;
    }
    if( 0 != put_user(  MH_GetNetworkLFLTStatus(), uiNewState ))
    {
        retVal = -EFAULT;
    }
    return retVal;
}


/**
 * @brief       Function which is used to notify network status changed.
 *              It also wakes up in case of missing connection with slave.
 * @param[out]  uiNewState   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlNotifyNetworkStatusChanged(const unsigned int* uiNewState) /* DOORS ID: 1876 */
{
    int iRet;

    bool bLastState = GetMessageSupervisionStatus();    /* local status */

    iRet = wait_event_interruptible(  lvdsMessageTable.wq_net_stat,   (bLastState != GetMessageSupervisionStatus()) );

    if( 0 == iRet)
    {
        if( 0 != put_user(GetMessageSupervisionStatus(),uiNewState))
        {
            iRet = -EFAULT;
        }
    }
    return iRet; /* implicit -ERESTARTSYS from wait_event_interruptible*/
}


/**
 * @brief      Function which is used to start message supervision.
 * @param[in]  bValue   state
 * @return     0
 */
static int ioctlStartMessageSupervision( bool bValue )
{
    int iRet = 0;

    StartMessageSupervision( bValue );

    return iRet;
}


/**
 * @brief       Function which is used to stop message supervision.
 * @param[out]  bUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlStopMessageSupervision( const bool* bUserAddress )
{
    if( NULL == bUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( StopMessageSupervision(), bUserAddress ))
    {
        return -EFAULT;
    }

    return 0;
}


/**
 * @brief       Function which is used to get slave supervision.
 * @param[out]  bUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetSlaveSupervision( const bool* bUserAddress )
{
    if( NULL == bUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user(  GetMessageSupervisionStatus(), bUserAddress ))
    {
        return -EFAULT;
    }

    return 0;
}


/**
 * @brief   Function which is used to start line fault supervision.
 * @param   none
 * @return  0 in case of success, error code otherwise
 */
static int ioctlStartLFLTSupervision(void)
{
    int iRet = 0;

    iRet = lvds_lflt_start_supervision();

    return iRet;
}


/**
 * @brief       Function which is used to stop line fault supervision.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlStopLFLTSupervision( const int * iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( lvds_lflt_stop_supervision(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get line fault counter.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetLFLTFirstCounter( const int * iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( get_lvds_first_lflt_counter(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief       Function which is used to get line fault counter.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetLFLTSecondCounter( const int * iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( get_lvds_second_lflt_counter(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief      Function which is used to set line fault counter.
 * @param[in]  iUserAddress   pointer to user space variable
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetLFLTFirstCounter( const int * iUserAddress )
{
    int retVal = 0;
    if( NULL == iUserAddress )
    {
        retVal = -EINVAL;
    }
    else
    {
        int temp = 0;
        if( 0 != get_user(temp, iUserAddress))
        {
            retVal = -EFAULT;
        }
        else
        {
            set_lvds_first_lflt_counter(temp);
        }
    }
    return retVal;
}


/**
 * @brief      Function which is used to set line fault counter.
 * @param[in]  iUserAddress   pointer to user space variable
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetLFLTSecondCounter( const int * iUserAddress )
{
    int retVal = 0;
    if( NULL == iUserAddress )
    {
        retVal = -EINVAL;
    }
    else
    {
        int temp = 0;
        if( 0 != get_user(temp, iUserAddress))
        {
            retVal = -EFAULT;
        }
        else
        {
            set_lvds_second_lflt_counter(temp);
        }
    }
    return retVal;
}

/**
 * @brief       Function which is used to notify line fault change.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlNotifyLFLTChange(const int* iUserAddress)
{
    int iRet = 0;

    if( NULL == iUserAddress )
    {
        iRet = -EINVAL;
    }
    else
    {
        if( 0 != put_user( lvds_wait_for_lflt_change(), iUserAddress ))
        {
            iRet = -EFAULT;
        }
    }

    return iRet;
}



/**
 * @brief       Function which is used to get gateway state.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetGatewayState( const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }

    if( 0 != put_user( GetGatewayState(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}


/**
 * @brief      Function which is used to set gateway maximum message size.
 * @param[in]  iUserAddress   address
 * @return     0 in case of success, -1 otherwise
 */
static int ioctlSetGatewayMaxMsgSize( const unsigned long iUserAddress )
{
    return  SetGatewayMaxMsgSize(iUserAddress);
}

/**
 * @brief      Function which is used to set gateway state.
 * @param[in]  iUserAddress   state
 * @return     0
 */
static int ioctlSetGatewayState(const bool iUserAddress )
{
    SetGatewayState(iUserAddress);
    return 0;
}

/**
 * @brief      Function which is used to set gateway filter.
 * @param[in]  iUserAddress   filter state
 * @return     0
 */
static int ioctlSetGatewayFilter(const GATEWAY_FILTER* Filter )
{
    GATEWAY_FILTER localFilter;

    if  (NULL == Filter)
    {
        return -EINVAL;
    }

    if ( 0 != copy_from_user(&localFilter,Filter,sizeof(GATEWAY_FILTER)))
    {
        return -EFAULT;
    }

    SetGatewayFilter(&localFilter);
    return 0;
}


/**
 * @brief Enable/ disable PRBS self test and gets the result
 * @param prbs_data struct that contains Diag command to enable/ disable PRBS test and error counter got during PRBS test
 * @return -1 if it failed to execute one the commands or 0 for success
 */
static int SetPRBSOptions(PRBS_TEST_OPTIONS* prbs_data)
{
    int resultStatus = PRBS_FAIL;

    if(NULL != prbs_data)
    {
        int iRet = 0;

        switch(prbs_data->function)
        {
        /* START */
        case PRBS_START:
        {
            LVDS_TRACE(LOG_ID_IO_PRBS, LOG_DEBUG(LOG_ID_IO_PRBS), (unsigned int*)LOG_ID_IO_PRBS_START_TEXT, LOG_MAX(16), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );

            lvdsMessageTable.lvdsmsg_prbs.prbsOperation.function = PRBS_START;
            SMH_ActivatePriorityMessage(MSG_ERL_SET);

            iRet = wait_event_interruptible( lvdsMessageTable.lvdsmsg_prbs.wq_prbs, (PRBS_NOT_ACTIVE == lvdsMessageTable.lvdsmsg_prbs.prbsOperation.function) );

            if( 0 == iRet)
            {
                (void*)memcpy(prbs_data, &lvdsMessageTable.lvdsmsg_prbs.prbsOperation, sizeof(PRBS_TEST_OPTIONS));
                resultStatus = PRBS_OK;
            }
            else
            {
                LVDS_TRACE(LOG_ID_IO_PRBS, LOG_DEBUG(LOG_ID_IO_PRBS), (unsigned int*)LOG_ID_IO_PRBS_START_WQ_ERR_TEXT, LOG_MAX(16), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            }

            break;
        }
        /* STOP */
        case PRBS_STOP:
        {
            LVDS_TRACE(LOG_ID_IO_PRBS, LOG_DEBUG(LOG_ID_IO_PRBS), (unsigned int*)LOG_ID_IO_PRBS_STOP_TEXT, LOG_MAX(16), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );

            lvdsMessageTable.lvdsmsg_prbs.prbsOperation.function = PRBS_STOP;
            SMH_ActivatePriorityMessage(MSG_ERL_SET);

            iRet = wait_event_interruptible( lvdsMessageTable.lvdsmsg_prbs.wq_prbs, (PRBS_NOT_ACTIVE == lvdsMessageTable.lvdsmsg_prbs.prbsOperation.function) );

            if( 0 == iRet)
            {
                (void*)memcpy(prbs_data,&lvdsMessageTable.lvdsmsg_prbs.prbsOperation, sizeof(lvdsMessageTable.lvdsmsg_prbs.prbsOperation));
                resultStatus = PRBS_OK;
            }
            else
            {
                LVDS_TRACE(LOG_ID_IO_PRBS, LOG_DEBUG(LOG_ID_IO_PRBS), (unsigned int*)LOG_ID_IO_PRBS_STOP_WQ_ERR_TEXT, LOG_MAX(16), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            }

            break;
        }
        /* GETRESULT */
        case PRBS_GETRESULT:
        {
            LVDS_TRACE(LOG_ID_IO_PRBS, LOG_DEBUG(LOG_ID_IO_PRBS), (unsigned int*)LOG_ID_IO_PRBS_GET_TEXT, LOG_MAX(16), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );

            lvdsMessageTable.lvdsmsg_prbs.prbsOperation.function = PRBS_GETRESULT;
            SMH_ActivatePriorityMessage(MSG_ERL_READ);

            iRet = wait_event_interruptible( lvdsMessageTable.lvdsmsg_prbs.wq_prbs, (PRBS_NOT_ACTIVE == lvdsMessageTable.lvdsmsg_prbs.prbsOperation.function) );

            if( 0 == iRet)
            {
                (void*)memcpy(prbs_data,&lvdsMessageTable.lvdsmsg_prbs.prbsOperation, sizeof(lvdsMessageTable.lvdsmsg_prbs.prbsOperation));
                resultStatus = PRBS_OK;
            }
            else
            {
                LVDS_TRACE(LOG_ID_IO_PRBS, LOG_DEBUG(LOG_ID_IO_PRBS), (unsigned int*)LOG_ID_IO_PRBS_GET_WQ_ERR_TEXT, LOG_MAX(16), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            }

            break;
        }

        default:
        {
            LVDS_TRACE(LOG_ID_IO_PRBS, LOG_DEBUG(LOG_ID_IO_PRBS), (unsigned int*)LOG_ID_IO_PRBS_INVAL_TEXT, LOG_MAX(16), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            break;
        }
        }
    }
    else
    {
        LVDS_TRACE(LOG_ID_IO_PRBS, LOG_DEBUG(LOG_ID_IO_PRBS), (unsigned int*)LOG_ID_IO_PRBS_NULL_PARAM_TEXT, LOG_MAX(16), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
    }

    return resultStatus;
}


/**
 * @brief It will Start / Stop / GetResult of PRBS test
 * @param[in/out] - function - command to execute, result - error count of PRBS test
 * @return 0 in case of success
 */
static int ioctlSetPRBSOptions(PRBS_TEST_OPTIONS* opt )
{
    int retVal = 0;

    PRBS_TEST_OPTIONS localOption = {PRBS_START,0};

    if (SMH_IsPriorityMessageActivated(MSG_ERL_SET))
    {
        retVal = -EAGAIN; /* ERL slot busy. try again.. */
    }
    else if(NULL == opt)
    {
        retVal = -EINVAL;
    }
    else
    {
        if(0 == copy_from_user(&localOption, opt, sizeof(PRBS_TEST_OPTIONS)))
        {
            retVal = SetPRBSOptions(&localOption); /* return with success (0) */
            if(0 == retVal)
            {
                if(0 != copy_to_user(opt,&localOption,sizeof(PRBS_TEST_OPTIONS)))
                {
                    retVal = -EPERM;
                }
            }
        }
        else
        {
            retVal = -EFAULT;
        }
    }

    return retVal;
}

/**
 * @brief       Function which is used to get message scheduler state.
 * @param[out]  iUserAddress   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetMsgSchState(const int* iUserAddress )
{
    if( NULL == iUserAddress )
    {
        return -EINVAL;
    }
    if( 0 != put_user( MH_GetMsgSchMainAction(), iUserAddress ))
    {
        return -EFAULT;
    }
    return 0;
}

/**
 * @brief      Function will set gSkipMessagesCount variable in order to skip a certain number of messages.
 * @param[in]  value   skip messages count
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSuppressReceivedFrames(const unsigned int* value)
{
    int retVal = 0;

    if( NULL == value )
    {
        retVal = -EINVAL;
    }
    else
    {
        if( 0 != get_user(gSkipMessagesCount, value))
        {
            retVal = -EFAULT;
        }
        else
        {
            is_NCS_TimerStarted = false;
        }
    }

    return retVal;
}


/**
 * @brief      Function which is used to configure display.
 * @param[in]  dMsg   diagnosys message
 * @return     0 in case of success, error code otherwise
 */
static int ioctlConfigDisplay(const DiagMessage* dMsg )
{
#define CONFIG_DELAY                                300
#define T_BYTE_MAX_TIME                             115
#define CODING_READ_TIMEOUT                         5000    /* 5ms timeout */
#define  SLOT_TIME_MS                               0x5
#define  SYNC                                       0x79
    /* stop schedule table */
    DiagMessage         local_dMsg;
    unsigned char       local_buf[DISPLAY_MAX_CODING];
    int                 local_length = 0;
    int                 error_flags = 0;
    int                 iRet = 0 ;

    if  (NULL == dMsg)
    {
        return -EINVAL;
    }

    if ( 0 != copy_from_user(&local_dMsg,dMsg,sizeof(DiagMessage)))
    {
        return -EFAULT;
    }

    if ( (local_dMsg.iLength > DISPLAY_MAX_CODING) || (local_dMsg.iLength <= 1 ))
    {
        return -EINVAL;
    }

    if ( 0 != copy_from_user( &local_buf, (char*) local_dMsg.byteBuffer, local_dMsg.iLength) )
    {
        return  -EFAULT;
    }

    mutex_lock(& mutexDiagSync);
    LVDS_NetworkSleep(LVDS_NETWORK_STATE_SLEEP);

    msleep(SLOT_TIME_MS);   /* allow one slot to finish before cleaning the receive buffer */

    CleanGarbageInUartBuffer();

    local_length = mx6_uart4_send(local_buf, local_dMsg.iLength, local_dMsg.iLength * T_BYTE_MAX_TIME );

    if (local_length  != local_dMsg.iLength)
    {
        LVDS_TRACE(LOG_ID_IO_SEND_DISPLAY_CODING_ERR, LOG_DEBUG(LOG_ID_IO_SEND_DISPLAY_CODING_ERR),((unsigned int*)local_buf),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
    }
    else
    {
        LVDS_TRACE(LOG_ID_IO_SEND_DISPLAY_CODING, LOG_DEBUG(LOG_ID_IO_SEND_DISPLAY_CODING),((unsigned int*)local_buf),MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );

        msleep(CONFIG_DELAY);
        memset(local_buf,0,sizeof(local_buf));

        local_length = mx6_uart4_receive(local_buf, DISPLAY_MAX_CODING, CODING_READ_TIMEOUT, &error_flags);

        if (0 == error_flags)
        {
            int print_length = 0;
            if(SYNC == local_buf[0])
            {
                int i;
                for (i=0;i<local_length; i = i + print_length )
                {
                    if ((i % MAX_LT_SIZE) == 0)
                    {
                        print_length = ((local_length - i) < MAX_LT_SIZE ? local_length - i : MAX_LT_SIZE);
                        LVDS_TRACE(LOG_ID_CONFIG_DISPLAY, LOG_DEBUG(LOG_ID_CONFIG_DISPLAY),(unsigned int*)local_buf + i,print_length, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
                    }
                }
            }
            else
            {
                int i;
                LVDS_TRACE(LOG_ID_CONFIG_DISPLAY, LOG_DEBUG(LOG_ID_CONFIG_DISPLAY),((unsigned int*)LOG_ID_CONFIG_DISPLAY_TEXT_ERR_1),LOG_MAX(sizeof(LOG_ID_CONFIG_DISPLAY_TEXT_ERR_1)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );

                for (i=0;i<local_length;i = i + print_length )
                {
                    if ((i % MAX_LT_SIZE) == 0)
                    {
                        print_length = ((local_length - i) < MAX_LT_SIZE ? local_length - i : MAX_LT_SIZE);
                        LVDS_TRACE(LOG_ID_CONFIG_DISPLAY, LOG_DEBUG(LOG_ID_CONFIG_DISPLAY),(unsigned int*)local_buf + i,print_length, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
                    }
                }
            }
        }
        else
        {
            LVDS_TRACE(LOG_ID_CONFIG_DISPLAY, LOG_DEBUG(LOG_ID_CONFIG_DISPLAY),((unsigned int*)LOG_ID_CONFIG_DISPLAY_TEXT_ERR_2),LOG_MAX(sizeof(LOG_ID_CONFIG_DISPLAY_TEXT_ERR_2)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
            iRet = -EAGAIN;
        }
    }

    LVDS_NetworkSleep(LVDS_NETWORK_STATE_WAKEUP);
    mutex_unlock(& mutexDiagSync);

    return iRet;
}


/**
 * @brief       Function which is used to get the status of the manage touchscreen commands function
 * @param[out]  userData   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetManageTouchScreenCommandStatus(const unsigned int* userData )
{
    int retVal = 0;

    if( NULL == userData )
    {
        retVal = -EINVAL;
    }
    else
    {
        if( 0 != put_user(  manageTouchScreenCommands, userData ))
        {
            retVal = -EFAULT;
        }
    }
    return retVal;
}


/**
 * @brief       Function which is used for stopping lflt supervision thread
 * @param       work   pointer to the work structure
 * @return      none
 */
static void lflt_stop_supervision_work(struct work_struct *work)
{
    lvds_lflt_stop_supervision();
    LVDS_TRACE(LOG_ID_IO_WQ, LOG_DEBUG(LOG_ID_IO_WQ),((unsigned int*)LOG_ID_IO_WQ_LF_STOP_TEXT),LOG_MAX(sizeof(LOG_ID_IO_WQ_LF_STOP_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
}


/**
 * @brief       Function which is used to init workqueue for stopping lflt supervision thread
 * @param       none
 * @return      none
 */
static void InitLfltWQ(void)
{
    s_workqueue_lflt = create_workqueue("lvds_glflt");

    if(!s_workqueue_lflt)
    {
        LVDS_TRACE(LOG_ID_IO_WQ, LOG_ERROR(LOG_ID_IO_WQ),((unsigned int*)LOG_ID_IO_WQ_CANNOT_CR_WQ_TEXT),LOG_MAX(sizeof(LOG_ID_IO_WQ_CANNOT_CR_WQ_TEXT)), LOG_SIZEOF_ASCII(16) | LOG_SIZEOF_BIGENDIAN(16) );
    }
}


/**
 * @brief       Function which is used to destroy workqueue for stopping lflt supervision thread
 * @param       none
 * @return      none
 */
static void DestroyLfltWQ(void)
{
    if ( NULL !=  s_workqueue_lflt  )
    {
        flush_workqueue( s_workqueue_lflt );
        destroy_workqueue( s_workqueue_lflt );
        s_workqueue_lflt = NULL;
    }
}


/**
 * @brief       Function which is used to stop lflt supervision thread
 * @param       none
 * @return      none
 */
static void StopSupervisionWQ(void)
{
    if( NULL !=  s_workqueue_lflt)
    {
        INIT_WORK(&s_lflt_init_work, &lflt_stop_supervision_work);
        queue_work(s_workqueue_lflt, &s_lflt_init_work);
        /* Can not print - interrupt context, check print from function lflt_stop_supervision_work */
    }
    else
    {
        /* Can not print - interrupt context, check print from function InitLfltWQ */
    }
}


enum hrtimer_restart disable_disp_timer_expired(struct hrtimer* timer)
{
    atomic_set(&gDisplayPowerOFF, true);
    gpio_set_value(g_lvds1_en_disp, 0);
    if(INVALID_GPIO != g_lvds1_en_disp1b)
    {
        gpio_set_value(g_lvds1_en_disp1b, 0);
    }
    atomic_set(&gPrintDispTimerState, TIMER_EXECUTE_ONCE);
    return HRTIMER_NORESTART;
}


/**
 * @brief      Function which is used to expire sleep timer.
 * @param[in]  timer_id   timer handle
 * @return     none
 */
static void SleepTimerExpired(TimerHandle timer_id)
{
    /* we need to stop the thread if started, because the serializer is queried inside it, use workqueue */
    StopSupervisionWQ();
    gpio_set_value(g_lvds_pwdn, 0);
    LVDS_NetworkSleep(LVDS_NETWORK_STATE_SLEEP);
}


/**
 * @brief   Function which is used to prepare sleep.
 * @param   none
 * @return  none
 */
static void PrepareToSleep(void)
{
    if  (ioctlSetLifecyclePhase(LC_MAIN_GO_TO_SLEEP ) == 0 )
    {
        TimerHandle timer = -1;
        ktime_t     t_to_disable_dsp = ktime_set( DIS_DISP_TIMEOUT, MILI_TO_NS(GT_SLEEP_TIMEOUT));

        hrtimer_start(&gTimerDisableDisp, t_to_disable_dsp, HRTIMER_MODE_REL );

        atomic_set(& gDriverLcsState, LC_MAIN_GO_TO_SLEEP );

        timer = Timer_create_cb(TimerType_OneShotTimer, SleepTimerExpired);
        if (timer >= 0)
        {
            lvdsMessageTable.t_go_to_sleep_master = timer;
            Timer_start(timer, MILI_TO_MICRO(GT_SLEEP_TIMEOUT));
            manageTouchScreenCommands = NOT_ACTIVE;
        }
    }
    else
    {

    }
}


/**
 * @brief   Function which is used to cancel sleep.
 * @param   none
 * @return  none
 */
static void CancelSleep(void)
{
    (void)ioctlSetLifecyclePhase(LC_MAIN_NORMAL_FUNCTIONAL );
    atomic_set(& gDriverLcsState, LC_MAIN_NORMAL_FUNCTIONAL );

    Timer_stop(lvdsMessageTable.t_go_to_sleep_master);
    (void)hrtimer_cancel(&gTimerDisableDisp);

    gpio_set_value(g_lvds_pwdn, 1);
    LVDS_NetworkSleep(LVDS_NETWORK_STATE_WAKEUP);
    manageTouchScreenCommands = ACTIVE;
}


/**
 * @brief      Function which is used to handle network life phases.
 * @param[in]  lifePhase state
 * @return     0
 */
static int ioctlNetLifePhase(eNET_LIFE_PHASE lifePhase)
{
    switch (lifePhase)
    {
    case LIFECYCLE_NET_SHUTDOWN:
        PrepareToSleep();
        break;

    case LIFECYCLE_NET_CANCEL_SHUTDOWN:
        CancelSleep();
        break;

    default:
        break;
    }
    return 0;   /* SUCCESS */
}

/**
 * @brief       Function which is used to get the value of slot index from LVDS_MsgSch thread
 * @param[out]  value   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetSlotIndex(const int* value)
{
    int retVal = 0;

    if( NULL == value )
    {
        retVal = -EINVAL;
    }
    else
    {
        int temp = atomic_read(&gSlotIndex);
        if( 0 != put_user(  temp, value ))
        {
            retVal = -EFAULT;
        }
    }

    return retVal;
}


/**
 * @brief       Function which is used to get the state of the driver
 * @param[out]  userData   pointer to user space variable
 * @return      0 in case of success, error code otherwise
 */
static int ioctlGetIsDriverAlive(const bool* userData )
{
    int retVal = 0;

    if( NULL == userData )
    {
        retVal = -EINVAL;
    }
    else
    {
        bool temp = atomic_read(&gIsDriverAlive);
        if( 0 != put_user(  temp, userData ))
        {
            retVal = -EFAULT;
        }
    }

    return retVal;
}


/**
 * @brief      Function which is used to set the state of the driver
 * @param[in]  userData   pointer to user space variable
 * @return     0 in case of success, error code otherwise
 */
static int ioctlSetIsDriverAlive(const bool* userData )
{
    int retVal = 0;

    if( NULL == userData )
    {
        retVal = -EINVAL;
    }
    else
    {
        bool temp = false;
        if( 0 != get_user(temp,userData))
        {
            retVal = -EFAULT;
        }
        else
        {
            atomic_set(&gIsDriverAlive, temp);
        }
    }
    return retVal;
}


static int ioctlEnableDisplay(const bool* userData )
{
    int retVal = 0;

    if( NULL == userData )
    {
        retVal = -EINVAL;
    }
    else
    {
        bool temp = false;
        if( 0 != get_user(temp,userData))
        {
            retVal = -EFAULT;
        }
        else
        {
            if(temp == true)
            {
                gpio_set_value(g_lvds1_en_disp, 1);
                if(INVALID_GPIO != g_lvds1_en_disp1b)
                {
                    gpio_set_value(g_lvds1_en_disp1b, 1);
                }
            }
            else
            {
                gpio_set_value(g_lvds1_en_disp, 0);
                if(INVALID_GPIO != g_lvds1_en_disp1b)
                {
                    gpio_set_value(g_lvds1_en_disp1b, 0);
                }
            }
        }
    }
    return retVal;
}

/**
 * @brief   Function which return the vlow state to message handler.
 * @param   none
 * @return  0 in case of success, error code otherwise
 */
 static int ioctlSerialLinkPrintRegisters(void)
 {
     int iRet = 0;

     mutex_lock(& mutexDiagSync);
     LVDS_NetworkSleep(LVDS_NETWORK_STATE_SLEEP);

     iRet = serial_link_printregisters();

     LVDS_NetworkSleep(LVDS_NETWORK_STATE_WAKEUP);
     mutex_unlock(& mutexDiagSync);

     return iRet;
 }

 /**
  * @brief   Function which is used to  print uart registers.
  * @param   none
  * @return  0 in case of success, error code otherwise
  */
 static int ioctlUartPrintRegisters(void)
 {
     mutex_lock(& mutexDiagSync);

     uart_printregisters();

     mutex_unlock(& mutexDiagSync);

     return 0;
 }


 /**
  * @brief   Function which return the vlow state to message handler.
  * @param   none
  * @return  ePOWER_DEGRADATION states
  */
 ePOWER_DEGRADATION IO_GetPowerState(void)
 {
     return (ePOWER_DEGRADATION) atomic_read(& lvdsMessageTable.ePower);
 }


 /**
  * @brief       Function which fills in the buffer with data for the CdeDgtMessage.
  * @param[out]  cBuffer   pointer to char which should store the CdeDgtMessage
  * @return      1 in case of success, -1 on error, 0 if it didn't do any action on the cBuffer
  */
 int IO_GetCdeDgt( char* cBuffer)
 {
     int iRet = -1;

     /* no parameter check will be done since the buffer provided is an offset of an static buffer. expected one caller */

     mutex_lock( & lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

     if ( lvdsMessageTable.lvdsmsg_cde_dgt.bChanged)
     {
         memcpy(cBuffer,  lvdsMessageTable.lvdsmsg_cde_dgt.data, lvdsMessageTable.lvdsmsg_cde_dgt.uiLength);
         lvdsMessageTable.lvdsmsg_cde_dgt.bChanged = false; /*data was transferred. same data will not be transferred again */
         iRet = 1;
     }
     else
     {
         iRet = 0;
     }

     mutex_unlock(& lvdsMessageTable.lvdsmsg_cde_dgt.mutex);

     return iRet;
 }

 /**
  * @brief       Function which fills in the buffer with data for the CmdeDgtMessage.
  * @param[out]  cBuffer   pointer to char which should store the CmdeDgtMessage
  * @return      1 in case of sucess, -1 on error, 0 if it didn't do any action on the cBuffer
  */
 int IO_GetCmdeDgt( char* cBuffer)
 {
     int iRet = -1;

     /* no parametter check will be done since the buffer provided is an offset of an static buffer. expected one caller */

     mutex_lock( & lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

     if ( lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged)
     {

         memcpy(cBuffer,  lvdsMessageTable.lvdsmsg_cmde_dgt.data, lvdsMessageTable.lvdsmsg_cmde_dgt.uiLength);
         lvdsMessageTable.lvdsmsg_cmde_dgt.bChanged = false; /*data was transferred. same data will not be transferred again */
         iRet = 1;

     }
     else
     {
         iRet = 0;
     }

     mutex_unlock(& lvdsMessageTable.lvdsmsg_cmde_dgt.mutex);

     return iRet;
 }


 /**
  * @brief      Function which sets the received evt default message data.
  * @param[in]  pBuffer   buffer to received data
  * @return     0 on success, EVT_DEFAUT_MISSING_VUC_DIAG_DEVICE on missing vuc diag device,
  *             EVT_DEFAUT_WRITE_ERROR_VUC_DIAG_DEVICE on error writing to vuc diag device,
  *             EVT_DEFAUT_WRITE_ERROR_VUC_DIAG_ICC on error writing to ICC
  */

 int IO_SetEvtDefault(const char* pBuffer)
 {
     int iRetVal = 0;
     bool bNewMessage = false;
     struct socket* diagSocket = NULL;

     static struct lvds_can_etat_msg    msg={
             ChnId:      CUSTOMER_DIAG_CHANNEL_ID,
             OpCode:     CUSTOMER_DIAG_DGT_DEFECT_EVENT_OP
     };

     mm_segment_t old_fs;
     struct file * PF    = NULL;

     diagSocket = GetIncDiagSocket();

     // TODO:  the new protocol does not use all its reserved bytes before old protocol limit and it's backward compatible. If this will change this function must be updated accordingly.
     mutex_lock( & lvdsMessageTable.lvdsmsg_evt_default.mutex);

     /* check refresh */
     if (0 != memcmp(pBuffer, lvdsMessageTable.lvdsmsg_evt_default.data,LVDS_MSG_EVT_DEFAULT_MAX ))
     {
         memcpy( lvdsMessageTable.lvdsmsg_evt_default.data,pBuffer, LVDS_MSG_EVT_DEFAULT_MAX) ;
         lvdsMessageTable.lvdsmsg_evt_default.bValid = true;
         bNewMessage = true; /* check if we shall set this only of defect is 0xFFFFFF (2.0->4.7) */
     }

     mutex_unlock(& lvdsMessageTable.lvdsmsg_evt_default.mutex);

     LVDS_TRACE(LOG_ID_INCOMING_EVT, LOG_DEBUG_OF(LOG_ID_INCOMING_EVT),(unsigned int*)pBuffer,LVDS_MSG_EVT_DEFAULT_MAX, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );

     /* send message to VUC */
     if (bNewMessage)
     {
         int werr;

         LVDS_TRACE(LOG_ID_INCOMING_EVT, LOG_ERROR(LOG_ID_INCOMING_EVT),(unsigned int*)pBuffer,LVDS_MSG_EVT_DEFAULT_MAX, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );

         /* compose message */
         memcpy(msg.message, pBuffer,LVDS_MSG_EVT_DEFAULT_MAX);

         if (NULL == diagSocket)
         {
             PF = filp_open( VUC_RTP_DIAG_DEV ,O_WRONLY | O_NONBLOCK  ,0);

             if( IS_ERR_OR_NULL(PF)  || (NULL == PF->f_op ) || (NULL == PF->f_op->write) )
             {
                 iRetVal = EVT_DEFAUT_MISSING_VUC_DIAG_DEVICE;
                 goto exit_no_res;
             }

             old_fs = get_fs();
             set_fs(KERNEL_DS);

             werr = PF->f_op->write(PF, (const char*) &msg,  CUSTOMER_DIAG_DGT_DEFECT_EVENT_TOTAL, &PF->f_pos );

             set_fs(old_fs);

             if (CUSTOMER_DIAG_DGT_DEFECT_EVENT_TOTAL != werr )
             {
                 LVDS_TRACE(LOG_ID_INCOMING_EVT_VUC_WRITE_ERROR, LOG_ERROR(LOG_ID_INCOMING_EVT_VUC_WRITE_ERROR),((unsigned int*)&msg),sizeof(msg), LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
                 iRetVal = EVT_DEFAUT_WRITE_ERROR_VUC_DIAG_DEVICE;
                 goto exit_free_res;
             }
             else /* send ok */
             {
                 LVDS_TRACE(LOG_ID_OUTGOING_EVT_VUC, LOG_DEBUG(LOG_ID_OUTGOING_EVT_VUC),((unsigned int*)&msg),sizeof(msg), LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
             }
         }
         else
         {
             struct msghdr   msgSkt;
             struct iovec    iov;

             msgSkt.msg_name = 0;
             msgSkt.msg_namelen = 0;
             msgSkt.msg_iov  = &iov;
             msgSkt.msg_iovlen = 1;
             msgSkt.msg_control = NULL;
             msgSkt.msg_controllen = 0;
             msgSkt.msg_flags = MSG_DONTWAIT;//0/*MSG_DONTWAIT    MSG_WAITALL*/;

             iov.iov_base = (char*) &msg; // as we know that iovec is
             iov.iov_len = (__kernel_size_t) CUSTOMER_DIAG_DGT_DEFECT_EVENT_TOTAL;   // nothing but a base addr and length

             old_fs = get_fs();
             set_fs(KERNEL_DS);

             werr = sock_sendmsg(diagSocket, &msgSkt, CUSTOMER_DIAG_DGT_DEFECT_EVENT_TOTAL);

             set_fs(old_fs);

             if ( CUSTOMER_DIAG_DGT_DEFECT_EVENT_TOTAL  != werr )
             {
                 LVDS_TRACE(LOG_ID_INCOMING_EVT_VUC_WRITE_ERROR, LOG_ERROR(LOG_ID_INCOMING_EVT_VUC_WRITE_ERROR),((unsigned int*)&msg),sizeof(msg), LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
                 iRetVal = EVT_DEFAUT_WRITE_ERROR_VUC_DIAG_ICC;
                 goto exit_no_res;
             }
             else
             {
                 LVDS_TRACE(LOG_ID_OUTGOING_EVT_VUC, LOG_DEBUG(LOG_ID_OUTGOING_EVT_VUC),((unsigned int*)&msg),sizeof(msg), LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(16) );
             }
         }
     }
     else
     {
         goto exit_no_res;
     }

     exit_free_res:

     if (NULL != PF)
     {
         filp_close(PF,NULL);
     }

     exit_no_res:

     return iRetVal;
 }

 /**
  * @brief      Function which sets the received EtatDsgn message data.
  * @param[in]  pBuffer   buffer to received data
  * @return     0 sucess, -1 on NULL pointer
  */
 int IO_SetEtatDsgn(const char* pBuffer)
 {
     unsigned char ucVideo, ucTouch,ucByte1;
     static int LastState = 0xFF;    /* a value bigger than 4 (no of current states) */

     if( NULL == pBuffer )
     {
         return -1;
     }

     mutex_lock( & lvdsMessageTable.lvdsmsg_etat_dsgn.mutex);

     memcpy( lvdsMessageTable.lvdsmsg_etat_dsgn.data,pBuffer, LVDS_MSG_ETAT_DSGN_MAX ) ;
     /* Get Fields required for Notification */
     ucByte1 = lvdsMessageTable.lvdsmsg_etat_dsgn.data[1];

     lvdsMessageTable.lvdsmsg_etat_dsgn.bValid = true;

     mutex_unlock(& lvdsMessageTable.lvdsmsg_etat_dsgn.mutex);

     ucVideo =  (ucByte1 & DEF_TIM_VIDEO_MASK) >> 4 ; /* get bits 2.4->2.7 of second byte */
     ucTouch =  (ucByte1 & DEF_INF_TACTILE)  ; /* get bits  2.0->2.3 of second byte */

     if( (ucVideo < 2) && ( ucTouch < 2))
     {
         atomic_set(&lvdsMessageTable.lvdsmsg_etat_dsgn.iState  , ucTouch + 2*ucVideo); /* [VIDEO][TOUCH]*/
     }
     else
     {
         atomic_set(&lvdsMessageTable.lvdsmsg_etat_dsgn.iState  , DEFECT_ON_VIDEO_OR_TOUCH); /* [VIDEO][TOUCH]*/
     }

     /* In case of default on DG_DEF_VIDEO_TIMING or DG_DEF_TOUCH_INFO, it provides a notification to any subscriber. */
     if(atomic_read( &lvdsMessageTable.lvdsmsg_etat_dsgn.iState)  != LastState )
     {
         wake_up_interruptible( & lvdsMessageTable.lvdsmsg_etat_dsgn.wq_recv); /* release the semaphore for any loking ioctl*/
         LastState =atomic_read( &lvdsMessageTable.lvdsmsg_etat_dsgn.iState);
     }

     return 0;
 }


 /**
  * @brief   Function which notify missing slave.
  * @param   none
  * @return  none
  */
 void IO_NotifyMissingSlave(void)
 {
     wake_up_interruptible( & lvdsMessageTable.wq_net_stat ); /* release the semaphore for any loking ioctl*/
 }

 /**
  * @brief Function which notifies when result it is available
  * @param none
  * @return none
  */
 void IO_NotifyPRBSStatus(void)
 {
     wake_up_interruptible( &lvdsMessageTable.lvdsmsg_prbs.wq_prbs); /* release the semaphore for any loking ioctl */
 }


 /**
  * @brief       Function which sets lifecycle phases.
  * @param[in]   action_id   SPORADIC_ACTION
  * @return      SPORADIC_ACTION
  */
 SPORADIC_ACTION SetLifecyclePhase(SPORADIC_ACTION action_id)
 {
     eLIFECYCLE_PHASE  LC_C_PHASE;

     switch(action_id)
     {
     case SPORADIC_GO_TO_SLEEP:
         LC_C_PHASE = LC_MAIN_NORMAL_FUNCTIONAL;
         break;

     case SPORADIC_SEND:
         LC_C_PHASE = LC_MAIN_NORMAL_REQUEST;
         break;

     case SPORADIC_RECEIVE:
         LC_C_PHASE = LC_MAIN_NORMAL_RESPONSE;
         break;

     default:
         LC_C_PHASE = LC_MAIN_NORMAL_FUNCTIONAL;
         break;
     }

     ioctlSetLifecyclePhase(LC_C_PHASE );
     return action_id;
 }

 /* EMI Setup */

 /**
  * @brief      Function checks if the EMI calibration structure is valid
  * @param[in]  calib   pointer to a lvds emi calibration structure
  * @return     true in case of validity, false otherwise
  */
 inline static bool validateEMI_Params(const struct LVDS_EMI_CALIB* calib)
 {
     bool bRetVal = true;

     if (  (calib->DataValid & EQUALIZER_AVAILABLE) && (calib->Cable_Equalizer > MAX_CABLE_EQUALIZER) )
     {
         bRetVal = false;
         goto on_error;
     }
     if ( ( calib->DataValid & SPREAD_SPECTRUM_AVAILABLE ) && (calib->Spread_Spectrum  > MAX_SPREAD_SPECTRUM) )
     {
         bRetVal = false;
         goto on_error;
     }
     if ( ( calib->DataValid & SPREAD_SPECTRUM_DSRL_AVAILABLE ) && (calib->Spread_Spectrum_Deserializer  > MAX_SPREAD_SPECTRUM_DSRL) )
     {
         bRetVal = false;
         goto on_error;
     }
     if (calib->DataValid & PREEMPHASIS_AVAILABLE)
     {
         switch (calib->Preemphasis)
         {
         case 0b0100:
         case 0b0011:
         case 0b0010:
         case 0b0001:
         case 0b0000:
         case 0b1000:
         case 0b1001:
         case 0b1010:
         case 0b1011:
         case 0b1100:
         case 0b1101:
         case 0b1110:
         case 0b1111:
             bRetVal = true;
             break;
         default:
             bRetVal = false;
             break;
         }
     }
     on_error:
     return bRetVal;
 }


 /**
  * @brief      Function which is used to set gateway filter.
  * @param[in]  calib   pointer to a lvds emi calibration structure
  * @return     0, -EINVAL, -EFAULT
  */
 static int ioctlSetEmiCalibration (const struct LVDS_EMI_CALIB* u_calib )
 {
     struct LVDS_EMI_CALIB local_lvds_calib={0,0,0,0,0};
     unsigned int emiCalib[4], emiCalibValid[1];
     bool bSettingApplied = false;

     if  (NULL == u_calib)
     {
         return -EINVAL;
     }

     if ( 0 != copy_from_user(&local_lvds_calib ,u_calib,sizeof(struct LVDS_EMI_CALIB)))
     {
         return -EFAULT;
     }

     if (SMH_IsPriorityMessageActivated(MSG_ERL_SET))
     {
         if (incomingEMI_calib())
         {
             SMH_DeactivatePriorityMessage(MSG_ERL_SET);
             /* clear previous incoming data */
             lvds_calib.DataValid &= INCOMING_CLR;
         }
         else
         {
             return -EAGAIN; /* ERL slot busy. try again.. */
         }
     }
     emiCalib[0] = local_lvds_calib.Preemphasis;
     emiCalib[1] = local_lvds_calib.Spread_Spectrum;
     emiCalib[2] = local_lvds_calib.Spread_Spectrum_Deserializer;
     emiCalib[3] = local_lvds_calib.Cable_Equalizer;
     emiCalibValid[0] = local_lvds_calib.DataValid;
     LVDS_TRACE(LOG_START_LVDS_IO, LOG_DEBUG(LOG_START_LVDS_IO),emiCalib,MAX_LT_SIZE, LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );
     LVDS_TRACE(LOG_START_LVDS_IO, LOG_DEBUG(LOG_START_LVDS_IO),emiCalibValid, sizeof(unsigned int), LOG_SIZEOF_ASCII(0) | LOG_SIZEOF_BIGENDIAN(0) );

     if (validateEMI_Params(&local_lvds_calib))
     {

         if (local_lvds_calib.DataValid & EQUALIZER_AVAILABLE)
         {
             lvds_calib.Cable_Equalizer = local_lvds_calib.Cable_Equalizer;
             lvds_calib.DataValid |= EQUALIZER_AVAILABLE;
             lvds_calib.DataValid |= INCOMING_CALIB_EQUAL;
             bSettingApplied = true;
         }
         if (local_lvds_calib.DataValid & PREEMPHASIS_AVAILABLE)
         {
             lvds_calib.Preemphasis = local_lvds_calib.Preemphasis;
             lvds_calib.DataValid |= PREEMPHASIS_AVAILABLE;
             lvds_calib.DataValid |= INCOMING_CALIB_PREEMP;
             bSettingApplied = true;

         }
         if (local_lvds_calib.DataValid & SPREAD_SPECTRUM_AVAILABLE)
         {
             lvds_calib.Spread_Spectrum = local_lvds_calib.Spread_Spectrum;
             lvds_calib.DataValid |= SPREAD_SPECTRUM_AVAILABLE;
             lvds_calib.DataValid |= INCOMING_CALIB_SPECTRUM;
             bSettingApplied = true;
         }
         if (local_lvds_calib.DataValid & SPREAD_SPECTRUM_DSRL_AVAILABLE)
         {
             lvds_calib.Spread_Spectrum_Deserializer = local_lvds_calib.Spread_Spectrum_Deserializer;
             lvds_calib.DataValid |= SPREAD_SPECTRUM_DSRL_AVAILABLE;
             lvds_calib.DataValid |= INCOMING_CALIB_SPECTRUM_DSRL;
             bSettingApplied = true;
         }
         if (bSettingApplied)
         {
             SMH_ActivatePriorityMessage(MSG_ERL_SET);
             return 0;
         }

     }
     return -ENODATA; /* received data is invalid */
 }

 /**
  * @brief       Function which is used to get driver state(driver is in sleep or not).
  * @param[out]  userData   pointer to char which should store the driver state
  * @return      0 in case of sucess, -1 on error
  */
 static int ioctlGetDriverLcsState(const unsigned int *userData)
 {
     int retVal = 0;

     if( NULL == userData )
     {
         retVal = -EINVAL;
     }
     else
     {
         unsigned int temp = atomic_read(& gDriverLcsState);
         if( 0 != put_user(  temp, userData ))
         {
             retVal = -EFAULT;
         }
     }

     return retVal;
 }

 /**
  * @brief      Function which is used to set BWS.
  * @param[in]  bws2Value PIN state ( high or low )
  * @return     0
  */
 static int ioctlSetBWS2State(const unsigned int bws2Value)
 {

     SetBWS2State(bws2Value);
     return 0;
 }

 /**
  * @brief      Function which is used to get failed serializer attempts count.
  * @param[out] userData   pointer to int which should store the attempts count
  * @return     0
  */
 static int ioctlGetSerFailCnt(const unsigned int* userData)
 {
     int retVal = 0;
 
     if( NULL == userData )
     {
         retVal = -EINVAL;
     }
     else
     {
         if( 0 != put_user(  gSerializerFailedCnt, userData ))
         {
             retVal = -EFAULT;
         }
     }
     return retVal;
 }

 /**
  * @brief      Function for calling the requested ioctl.
  * @param[in]  file            file
  * @param[in]  request         request
  * @param[in]  ulUserAddress   pointer to user space variable
  * @return     0 in case of success, error code otherwise
  */
 static long DRV_ioctl(  struct file *file, unsigned int request, unsigned long ulUserAddress )
 {
     long retVal = -ENXIO;
     if((request != (unsigned int)LVDS_TRACE_GET_RING_BUFFER_ENTRY) && (request != (unsigned int)LVDS_TRACE_GET_ERROR_ARRAY) && (request != (unsigned int)LVDS_FIO_GET_SLOT_INDEX))
     {
         LVDS_TRACE(LOG_ID_IO_CTRL,  LOG_DEBUG(LOG_ID_IO_CTRL),( makeLog16_8_8(LOG_ID_IO_CTRL_TEXT, request, ulUserAddress) ),LOG_MAX(sizeof(LOG_ID_IO_CTRL_TEXT)), (unsigned int)(LOG_SIZEOF_ASCII(8) | LOG_SIZEOF_BIGENDIAN(8)) );
     }

     retVal = DRV_functional_ioctl( request, ulUserAddress );
     if( E_IOCTL_NOT_FOUND == retVal)
     {
         retVal = DRV_test_ioctl( request, ulUserAddress );
         if( E_IOCTL_NOT_FOUND == retVal )
         {
             if( MH_GetNetworkLinkStatus() == true )
             {
                 /* we are in vlow , network works but the ioctl is not permitted in vlow */
                 retVal = -EPERM;
             }
             else
             {
                 /* we are not in vlow the network does not work and the ioctl is not permitted while the network does not work  */
                 retVal = -ENXIO;
             }
         }
     }
     return retVal;
 }



 /**
  * @brief      Function for calling the requested functional ioctl.
  * @param[in]  request         request
  * @param[in]  ulUserAddress   pointer to user space variable
  * @return     0 in case of success, error code otherwise
  */
 static long DRV_functional_ioctl( unsigned int request, unsigned long ulUserAddress )
 {

     switch ( request )
     {

     case LVDS_FIO_GET_VERSION:
     {
         return ioctlGetDriverVersion((unsigned int*)ulUserAddress);
     }

     case LVDS_FIO_SET_SCREEN_BACKLIGHT:
     {
         return ioctlSetScreenBacklight((unsigned char)ulUserAddress);
     }

     case   LVDS_FIO_SET_BRIGHTNESS_LEVEL:
     {
         return ioctlSetLuminosity((unsigned char)ulUserAddress );
     }

     case   LVDS_FIO_SET_DGT_ENABLE:
     {
         return ioctlSetDGTEnable((bool)ulUserAddress);
     }

     case LVDS_FIO_DIAG_MUX_SUPERVISION:
     {
         return ioctlDiagEnableMUXSupervision((bool) ulUserAddress);
     }

     case   LVDS_FIO_SET_DARK_MODE:
     {
         return ioctlSetDarkMode((eSCREEN_MODE)ulUserAddress );
     }

     case   LVDS_FIO_SET_LIFECYCLE_PHASE:
     {
         return ioctlSetLifecyclePhase( (unsigned char) ulUserAddress);
     }

     case LVDS_FIO_GET_LIFECYCLE_PHASE:
     {
         return ioctlGetLifecyclePhase( (int*) ulUserAddress);
     }
     case   LVDS_FIO_SET_DEFAULT_CLEAN:
     {
         return ioctlSetDefaultClean((bool) ulUserAddress);
     }

     case  LVDS_FIO_SET_INTERD_MEMO_DEF:
     {
         return ioctlSetInterdMemoDef((bool) ulUserAddress);
     }

     case  LVDS_FIO_SET_INFO_COM_OFF:
     {
         return ioctlSetInfoCom((bool) ulUserAddress);
     }

     case LVDS_FIO_ASK_TO_CLEAN_THE_DEFAULT :
     {
         return ioctlSetSecurisationEtatPrincipal((unsigned char)ulUserAddress);
     }

     case LVDS_FIO_SET_HAPTICS_PROFILE:
     {
         return ioctlSetHapticsProfile((unsigned char)ulUserAddress);
     }

     case LVDS_FIO_SET_HAPTICS_LEVEL:
     {
         return ioctlSetHapticsLevel((unsigned char) ulUserAddress);
     }

     case LVDS_FIO_SET_COMM_BAUDRATE:
     {
         return ioctlSetBaudRate((unsigned int)ulUserAddress);
     }

     case LVDS_FIO_GET_ETAT_DSGN_PUSH:
     {
         return ioctlGetEtatDsgnPush((char*) ulUserAddress); /* pchar */
     }

     case LVDS_FIO_GET_ETAT_DSGN_DEFAUT_TIMING_VIDEO:
     {
         return ioctlGetEtatDsgnDefaultTimingVideo((char*) ulUserAddress); /* pchar */
     }


     case LVDS_FIO_GET_DEFAUT_DGT:
     {
         return ioctlGetDefectOfDgt( (unsigned int*) ulUserAddress);
     }

     case LVDS_FIO_GET_ETAT_DSGN_DEFAUT_INFO_TACTILE:
     {
         return ioctlGetEtatDsgnDefaultInfoTactile((char*)ulUserAddress); /* pchar */
     }

     case LVDS_FIO_NOTIFY_DEFAUT_CHANGED:
     {
         return ioctlNotifyDefectOnVideoAndTouch((unsigned int*)ulUserAddress);
     }

     case LVDS_FIO_GET_TYPE_EVT:
     {
         return ioctlEvtDefGetEventType((unsigned int*)ulUserAddress) ;
     }

     case LVDS_FIO_GET_PERT_CTX_BSI:
     {
         return ioctlEvtDefGetBSIContextMatching((unsigned int*)ulUserAddress);
     }
     case LVDS_FIO_GET_DEGRADE:
     {
         return ioctlEvtDefGetDegradedModeNumber((unsigned int*)ulUserAddress);
     }

     case LVDS_FIO_GET_EVT_DEF_INFO_DEFAUT:
     {
         return ioctlEvtDefGetInfoDefault((char*)ulUserAddress);
     }

     case LVDS_FIO_NET_LIFE_PHASE:
     {
         /* WARNING: ulUserAddress is not always an user address */
         return ioctlNetLifePhase((eNET_LIFE_PHASE) ulUserAddress );
     }

     /* supervision commands */

     case LVDS_FIO_START_MESSAGE_SUPERVISION:
     {
         return ioctlStartMessageSupervision( (bool) ulUserAddress );
     }

     case LVDS_FIO_STOP_MESSAGE_SUPERVISION:
     {
         return ioctlStopMessageSupervision( (bool*) ulUserAddress );
     }

     case LVDS_FIO_GET_SLAVE_SUPERVISION:
     {
         return ioctlGetSlaveSupervision( (bool*) ulUserAddress );
     }

     case LVDS_FIO_START_LFLT_SUPERVISION:
     {
         return ioctlStartLFLTSupervision();
     }

     case LVDS_FIO_STOP_LFLT_SUPERVISION:
     {
         return ioctlStopLFLTSupervision( (int*) ulUserAddress );
     }

     case LVDS_FIO_GET_LFLT_COUNTER:
     {
         return ioctlGetLFLTFirstCounter( (int*) ulUserAddress );
     }

     case  LVDS_FIO_SET_LFLT_COUNTER:
     {
         return ioctlSetLFLTFirstCounter((int*) ulUserAddress);
     }

     case  LVDS_FIO_NOTIFY_LFLT_SUPERVISION:
     {
         return ioctlNotifyLFLTChange((int*)ulUserAddress);
     }

     /* line fault supervision for second display */


     case LVDS_FIO_GET_LFLT_SECOND_COUNTER:
     {
         return ioctlGetLFLTSecondCounter( (int*) ulUserAddress );
     }
     case LVDS_FIO_SET_LFLT_SECOND_COUNTER:
     {
         return ioctlSetLFLTSecondCounter((int*) ulUserAddress);
     }


     /* other functionality */

     case LVDS_FIO_WRITE_DISPLAY_CODING:
     {
         return ioctlConfigDisplay((DiagMessage*) ulUserAddress);
     }

     /* gateway commands */
     case LVDS_FIO_GATE_GET_STATE:
     {
         return ioctlGetGatewayState((unsigned int*)ulUserAddress);
     }

     case LVDS_FIO_MSGSCH_GET_STATE:
     {
         return ioctlGetMsgSchState((unsigned int*)ulUserAddress);
     }

     case LVDS_FIO_GATE_SET_MAX_MSG_SIZE:
     {
         return ioctlSetGatewayMaxMsgSize(ulUserAddress);
     }

     case LVDS_FIO_GATE_ACTIVATE:
     {
         return ioctlSetGatewayState( (bool)ulUserAddress );
     }

     case LVDS_FIO_GATE_FILTER:
     {
         return ioctlSetGatewayFilter( (GATEWAY_FILTER*)ulUserAddress );
     }

     case LVDS_FIO_GET_NETWORK_AVAILABILITY_STATUS:
     {
         return ioctlGetNetworkStatus((unsigned int*)ulUserAddress);
     }

     case LVDS_FIO_GET_NETWORK_FIRST_CONN_STATUS:
     {
         return ioctlGetNetworkFirstConStatus((unsigned int*)ulUserAddress);
     }

     case LVDS_FIO_GET_NETWORK_LFLT_STATUS:
     {
         return ioctlGetNetworkLFLTStatus((unsigned int*)ulUserAddress);
     }
     case LVDS_FIO_NOTIFY_NETWORK_STATE_CHANGED:
     {
         return ioctlNotifyNetworkStatusChanged((unsigned int*)ulUserAddress);
     }

     case LVDS_FIO_HANDLE_PW_DEGRADATION:
     {
         return ioctlHandlePowerDegradation((ePOWER_DEGRADATION)ulUserAddress);
     }

     /* log & trace intefrace */

     case LVDS_TRACE_GET_ERROR_ARRAY:
     {
         return ioctlGetErrorArray((void*)ulUserAddress); /* sizeof log entry (24 bytes) */
     }

     case LVDS_TRACE_GET_ERROR_ARRAY_FAILURES:
     {
         return ioctlGetErrorArrayLogFailure((unsigned int*)ulUserAddress);
     }

     case LVDS_TRACE_SET_LOG_MODULE:
     {
         return  ioctlActivateTraceModule((unsigned int*)ulUserAddress);
     }

     case LVDS_TRACE_GET_RING_BUFFER_ENTRY:
     {
         return ioctlGetRingBufferBytes((void *)ulUserAddress);
     }
     case LVDS_TRACE_CLEAR_RING_BUFFER:
     {
         return ioctlClearRingBuffer((unsigned int*)ulUserAddress);
     }
     case LVDS_SUPERVISION_CABSENT_GET:
     {
         return ioctlCAbsentGet((unsigned int*)ulUserAddress);
     }
     case LVDS_SUPERVISION_CABSENT_SET:
     {
         return ioctlCAbsentSet((unsigned int*)ulUserAddress);
     }
     case LVDS_FIO_GET_INFO_TACTILE_STATUS:
     {
         return ioctlGetInfoTactileStatus( (bool*) ulUserAddress );
     }
     case  LVDS_FIO_DEBUG_SUPPRESS_RECV_FR:
     {
         return ioctlSuppressReceivedFrames((unsigned int*)ulUserAddress);
     }
     case LVDS_FIO_GET_SLOT_INDEX:
     {
         return ioctlGetSlotIndex((int*)ulUserAddress);
     }
     case LVDS_FIO_GET_IS_DRIVER_ALIVE:
     {
         return ioctlGetIsDriverAlive( (bool*) ulUserAddress );
     }
     case LVDS_FIO_SET_IS_DRIVER_ALIVE:
     {
         return ioctlSetIsDriverAlive( (bool*) ulUserAddress );
     }
     case LVDS_FIO_ENABLE_DISPLAY:
     {
         return ioctlEnableDisplay( (bool*) ulUserAddress );
     }
     case LVDS_FIO_PRINT_STATISTICS:
     {
         return ioctlPrintStatistics();
     }
     case LVDS_FIO_PRBS_OPTIONS:
     {
         return ioctlSetPRBSOptions( (PRBS_TEST_OPTIONS*)ulUserAddress );
     }
     case LVDS_FIO_GET_MANAGE_TOUCH_COMMAND_STATUS:
     {
         return ioctlGetManageTouchScreenCommandStatus( (unsigned int*) ulUserAddress );
     }

     case LVDS_FIO_SERLNK_PRINTREGISTERS:
     {
         return ioctlSerialLinkPrintRegisters();
     }
     case LVDS_FIO_UART_PRINTREGISTERS:
     {
         return ioctlUartPrintRegisters();
     }
     case LVDS_FIO_SET_EMI_CALIBRATION:
     {
         return ioctlSetEmiCalibration((const struct LVDS_EMI_CALIB*) ulUserAddress);
     }
     case LVDS_FIO_GET_DRIVER_LCS_STATE:
     {
         return ioctlGetDriverLcsState( (unsigned int *) ulUserAddress );
     }
     case LVDS_FIO_SET_BWS2_STATE:
     {
         return ioctlSetBWS2State( (unsigned int) ulUserAddress);
     }
     case LVDS_FIO_GET_SER_ERR_CNT:
     {
         return ioctlGetSerFailCnt( (unsigned int *) ulUserAddress );
     }

     default:
     {
         return E_IOCTL_NOT_FOUND;
     }
     }
 }

 MODULE_AUTHOR("Continental Corporation");
 MODULE_DESCRIPTION("LVDS Touch Screen Driver");
 MODULE_LICENSE("GPL");

